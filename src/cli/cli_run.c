#define _CRT_SECURE_NO_WARNINGS
#include "cli/cli_run.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#define CLI_GETCWD _getcwd
#else
#include <unistd.h>
#define CLI_GETCWD getcwd
#endif

#include "cli/cli_out.h"
#include "cli/cli_paths.h"
#include "cam2d.h"
#include "common.h"
#include "game_registry.h"
#include "hsim.h"
#include "img.h"
#include "level_api.h"
#include "lua_level.h"
#include "paths.h"
#include "shaders.h"
#include "sim.h"
#include "stb_ds.h"
#include "tex.h"
#include "wire_graph.h"

#define CLI_SLICE_SEC 0.008         // stepping time per window frame
#define CLI_MAX_DECODED_LAYERS 256  // layer count is one byte in the PNG
#define CLI_PAUSE_FRAME_SEC (1.0 / 60)
#define CLI_MIN_WIN_W 320
#define CLI_MIN_WIN_H 240

static const Color kBg = {41, 31, 13, 255};  // the game's background

// Circuit error kinds, in RESULT order.
static const struct {
  int flag;
  const char* name;
  const char* text;
} kKinds[] = {
    {STATUS_DISCONNECTED, "DISCONNECTED", "a NAND input is not connected"},
    {STATUS_CONFLICT, "CONFLICT", "a wire is driven by more than one NAND"},
    {STATUS_TOOSLOW, "TOOSLOW",
     "a wire is too long (exceeds the maximum delay)"},
};

typedef struct {
  int nl;
  Image img[MAX_LAYERS];
  RenderTexture2D tex[MAX_LAYERS];
} CliLayers;

static void cli_setenv(const char* name, const char* value) {
#ifdef _WIN32
  _putenv_s(name, value);
#else
  setenv(name, value, 1);
#endif
}

// <system temp>/ca_cli, malloc'd; NULL if there is no temp dir to use.
static char* default_data_dir(void) {
#ifdef _WIN32
  const char* t = getenv("TEMP");
  if (!t || !*t) t = getenv("TMP");
  if (!t || !*t) return NULL;
#else
  const char* t = getenv("TMPDIR");
  if (!t || !*t) t = "/tmp";
#endif
  size_t n = strlen(t) + 8;
  char* d = malloc(n);
  if (d) snprintf(d, n, "%s/ca_cli", t);
  return d;
}

// Draws the circuit alone, zoomed to fit the window, the way the game's
// simulation view renders it (win_main_update, MODE_SIMU/MODE_ERROR).
static void draw_circuit(Sim* sim, int frame_steps) {
  int tw = GetScreenWidth();
  int th = GetScreenHeight();
  BeginDrawing();
  ClearBackground(kBg);
  if (tw > 0 && th > 0) {
    RecI vp = {0, 0, tw, th};
    v2i sz = {sim->w, sim->h};
    Cam2D cam = {0};
    cam.sp = CAM2D_ZOOM_LUT[cam2d_find_zoom_to_fit(sz, vp)];
    cam2d_center(&cam, vp, sz);
    Tex* rendered =
        sim_render_v2(sim, tw, th, cam, frame_steps, 0, 0, false, kBg);
    draw_rt_on_screen(rendered->rt, (Vector2){0, 0});
    texdel(rendered);
  }
  EndDrawing();
  texcleanup();
}

// One window frame. raylib is built with SUPPORT_CUSTOM_FRAME_CONTROL, so the
// buffer swap and the event poll are ours. A hidden window is only polled.
static void cli_frame(Sim* sim, int frame_steps, bool visible) {
  if (visible) {
    draw_circuit(sim, frame_steps);
    SwapScreenBuffer();
  }
  PollInputEvents();
}

// Sizes the window to the largest zoom at which the w x h circuit fits in 80%
// of the monitor (at least CLI_MIN_WIN_W x CLI_MIN_WIN_H), centres and shows
// it.
static void show_window(int w, int h) {
  int m = GetCurrentMonitor();
  int mw = GetMonitorWidth(m);
  int mh = GetMonitorHeight(m);
  RecI fit = {0, 0, mw * 8 / 10, mh * 8 / 10};
  float zoom = CAM2D_ZOOM_LUT[cam2d_find_zoom_to_fit((v2i){w, h}, fit)];
  int ww = (int)(zoom * w);
  int wh = (int)(zoom * h);
  if (ww > fit.width) ww = fit.width;
  if (wh > fit.height) wh = fit.height;
  if (ww < CLI_MIN_WIN_W) ww = CLI_MIN_WIN_W;
  if (wh < CLI_MIN_WIN_H) wh = CLI_MIN_WIN_H;
  SetWindowSize(ww, wh);
  Vector2 mp = GetMonitorPosition(m);
  SetWindowPosition((int)mp.x + (mw - ww) / 2, (int)mp.y + (mh - wh) / 2);
  ClearWindowState(FLAG_WINDOW_HIDDEN);
}

// --pause: prints the result and ends stdout (so it stays the last line), then
// keeps drawing the final state until the window is closed (X or Esc).
static void pause_until_closed(Sim* sim, const char* res) {
  cli_out_result("%s", res);
  cli_out_end();
  fflush(stdout);
  (void)!freopen(CLI_NULL_DEV, "w", stdout);  // engine printfs and raylib logs
  while (!WindowShouldClose()) {
    cli_frame(sim, 0, true);
    WaitTime(CLI_PAUSE_FRAME_SEC);
  }
}

static void print_lua_error(Status s) {
  cli_out_printf("LUA ERROR: %s\n", s.err_msg ? s.err_msg : "(no message)");
  free(s.err_msg);
}

// Loads png the way the game does (paint_load_image), converted to RGBA first.
// Returns false (with a message on stderr) if it can't.
static bool load_layers(const char* png, CliLayers* out) {
  Image src = LoadImage(png);
  if (!src.data) {
    cli_err_printf("error: cannot load PNG %s\n", png);
    return false;
  }
  if (src.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
    cli_err_printf(
        "WARNING: PNG is not 8-bit RGBA; the desktop game misreads it\n");
    ImageFormat(&src, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  }
  static Image tmp[CLI_MAX_DECODED_LAYERS];
  int nl = -1;
  image_decode_layers(src, &nl, tmp);
  UnloadImage(src);
  if (nl < 1 || nl > MAX_LAYERS) {
    cli_err_printf("error: %s has %d layers (max %d)\n", png, nl, MAX_LAYERS);
    for (int i = 0; i < nl; i++) UnloadImage(tmp[i]);
    return false;
  }
  if (nl == 1) tmp[0] = ensure_size_multiple_of(tmp[0], 8);
  out->nl = nl;
  for (int i = 0; i < nl; i++) {
    out->img[i] = tmp[i];
    out->tex[i] = clone_texture_from_image(tmp[i]);
  }
  return true;
}

static void unload_layers(CliLayers* l) {
  for (int i = 0; i < l->nl; i++) {
    UnloadRenderTexture(l->tex[i]);
    UnloadImage(l->img[i]);
  }
  l->nl = 0;
}

// One "<KIND> at x,y" line per driver/socket pixel flagged with kind, as
// collect_bugged_pixels (sim.c) marks them.
static void print_error_pixels(Sim* sim, int flag, const char* name) {
  struct {
    int key;
    bool value;
  }* seen = NULL;
  int w = sim->w;
  int ndrv = (int)arrlen(sim->pg.drv);
  int nskt = (int)arrlen(sim->pg.skt);
  for (int i = 0; i < ndrv + nskt; i++) {
    bool is_drv = i < ndrv;
    int st = is_drv ? sim->wg.drv_status[i] : sim->wg.skt_status[i - ndrv];
    int idx = is_drv ? sim->pg.drv[i] : sim->pg.skt[i - ndrv];
    if (!(st & flag) || idx < 0 || hmgeti(seen, idx) >= 0) continue;
    hmput(seen, idx, true);
    cli_out_printf("%s at %d,%d\n", name, idx % w, idx / w);
  }
  hmfree(seen);
}

// Prints the error lines; writes the kinds ("A,B") to kinds.
static void report_circuit_errors(Sim* sim, char* kinds, size_t len) {
  int flags = sim->wg.global_error_flags;
  kinds[0] = 0;
  for (size_t k = 0; k < sizeof(kKinds) / sizeof(kKinds[0]); k++) {
    if (!(flags & kKinds[k].flag)) continue;
    cli_out_printf("ERROR: %s: %s\n", kKinds[k].name, kKinds[k].text);
    print_error_pixels(sim, kKinds[k].flag, kKinds[k].name);
    size_t used = strlen(kinds);
    snprintf(kinds + used, len - used, "%s%s", used ? "," : "", kKinds[k].name);
  }
}

// Steps until a verdict; writes the RESULT text to res and returns the code.
static int step_to_verdict(Sim* sim, HSim* hsim, const CliArgs* a, double t0,
                           char* res, size_t len) {
  for (;;) {
    double slice_start = GetTime();
    int steps = 0;
    do {
      Status s = hsim_nxt(hsim);
      steps++;
      if (!s.ok) {
        print_lua_error(s);
        snprintf(res, len, "LUA_ERROR");
        return CLI_EXIT_LUA_ERROR;
      }
      if (sim->complete) {
        snprintf(res, len, "PASS ticks=%d", sim->state.cur_tick);
        return CLI_EXIT_PASS;
      }
      if (sim->pause_requested) {
        snprintf(res, len, "FAIL ticks=%d", sim->state.cur_tick);
        return CLI_EXIT_FAIL;
      }
      if (sim->state.cur_tick >= a->timeout_ticks) {
        snprintf(res, len, "TIMEOUT ticks=%d sec=%.1f", sim->state.cur_tick,
                 GetTime() - t0);
        return CLI_EXIT_TIMEOUT;
      }
    } while (GetTime() - slice_start < CLI_SLICE_SEC);
    if (GetTime() - t0 >= a->timeout_sec) {
      snprintf(res, len, "TIMEOUT ticks=%d sec=%.1f", sim->state.cur_tick,
               GetTime() - t0);
      return CLI_EXIT_TIMEOUT;
    }
    cli_frame(sim, steps, !a->hidden);
    if (WindowShouldClose()) {
      snprintf(res, len, "ABORTED");
      return CLI_EXIT_ABORTED;
    }
  }
}

// A regular file that can be opened for reading.
static bool readable(const char* path) {
  struct stat st;
  if (stat(path, &st) != 0 || (st.st_mode & S_IFMT) != S_IFREG) return false;
  FILE* f = fopen(path, "rb");
  if (!f) return false;
  fclose(f);
  return true;
}

// Makes sure the game's data dir ($CA_DATA_DIR, default <temp>/ca_cli) exists,
// as paths_init() would otherwise exit(1), which means FAIL. Prints the error
// and returns false if it can't.
static bool ensure_data_dir(void) {
  const char* env = getenv("CA_DATA_DIR");
  char* made = NULL;
  if (!env || !*env) {
    made = default_data_dir();
    if (!made) {
      cli_err_printf(
          "error: no temp directory (TEMP/TMP) for the data directory; set "
          "CA_DATA_DIR\n");
      return false;
    }
    cli_setenv("CA_DATA_DIR", made);
    env = made;
  }
  // MakeDirectory can report success without creating anything: check again.
  bool ok = DirectoryExists(env) ||
            (MakeDirectory(env) == 0 && DirectoryExists(env));
  if (!ok) cli_err_printf("error: cannot create data directory %s\n", env);
  free(made);
  return ok;
}

// Window, level and simulation; prints the RESULT line. script and root are
// kept by the level until it is destroyed.
static int run_level(const CliArgs* a, char* script, const char* png,
                     char* root) {
  // Created hidden; shown, sized to the circuit, once the simulation is ready.
  SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_HIDDEN);
  InitWindow(800, 600,
             TextFormat("ca_cli \xE2\x80\x94 %s \xE2\x80\x94 %s",  // em dashes
                        GetFileName(a->script), GetFileName(a->png)));
  SetExitKey(KEY_ESCAPE);
  init_common_globals();
  shaders_init();
  double t0 = GetTime();

  int code = CLI_EXIT_USAGE;
  char res[128] = "";
  CliLayers layers = {0};
  LevelAPI api = {0};
  LevelDef* ldef = calloc(1, sizeof(LevelDef));
  Sim sim = {0};
  HSim hsim = {0};
  bool sim_started = false, hsim_started = false;
  bool visible = false;  // window shown (the sim is drawable)
  Status s;

  if (!load_layers(png, &layers)) goto destroy;

  lua_level_set_print_hook(cli_lua_print);
  ldef->kernel = script;
  ldef->folder = root;
  ldef->is_campaign = false;
  s = lua_level_create(&api, ldef);
  if (!s.ok) goto lua_error;

  // warmup_cycles is read after _Setup, as win_main_start_simu does.
  SimParams p = {
      .nl = layers.nl,
      .img = &layers.img[0],
      .api = &api,
      .layers = &layers.tex[0],
      .warmup_cycles = api.warmup_cycles,
  };
  sim_init(&sim, p);
  sim_started = true;
  sim_compile(&sim);
  s = sim_post_compile(&sim);
  if (!s.ok) goto lua_error;
  hsim = wrap_sim(&sim);
  hsim_started = true;
  if (!a->hidden) {
    show_window(sim.w, sim.h);
    visible = true;
  }
  if (sim_has_errors(&sim)) {
    char kinds[64];
    report_circuit_errors(&sim, kinds, sizeof(kinds));
    snprintf(res, sizeof(res), "CIRCUIT_ERROR %s", kinds);
    code = CLI_EXIT_CIRCUIT_ERROR;
    cli_frame(&sim, 0, visible);  // the error view
  } else {
    code = step_to_verdict(&sim, &hsim, a, t0, res, sizeof(res));
  }
  if (visible && a->pause && code != CLI_EXIT_ABORTED) {
    pause_until_closed(&sim, res);
    res[0] = 0;  // already printed
  }
  goto destroy;

lua_error:
  print_lua_error(s);
  snprintf(res, sizeof(res), "LUA_ERROR");
  code = CLI_EXIT_LUA_ERROR;
destroy:
  if (hsim_started) hsim_destroy(&hsim);
  if (sim_started) sim_destroy(&sim);
  level_api_destroy(&api);
  free(ldef);
  unload_layers(&layers);
  CloseWindow();
  if (res[0]) cli_out_result("%s", res);
  if (a->pause && !a->hidden && !visible) {
    cli_err_printf("note: --pause ignored (no window was shown)\n");
  }
  return code;
}

int cli_run(const CliArgs* a) {
  FILE* out = cli_out_take_stdout(a->quiet);
  if (!out) {
    cli_err_printf("error: cannot set up stdout\n");
    return CLI_EXIT_USAGE;
  }
  cli_out_init(out, stderr);
  if (a->pause && a->hidden) {
    cli_err_printf("note: --pause ignored with --hidden\n");
  }

  char cwd[4096];
  if (!CLI_GETCWD(cwd, sizeof(cwd))) cwd[0] = 0;
  char* script = cli_abspath(a->script, cwd);
  char* png = cli_abspath(a->png, cwd);
  char* root_flag = a->root ? cli_abspath(a->root, cwd) : NULL;
  char* assets = NULL;
  char* root = NULL;
  int code = CLI_EXIT_USAGE;
  if (!script || !readable(script)) {
    cli_err_printf("error: cannot read %s\n", a->script);
  } else if (!png || !readable(png)) {
    cli_err_printf("error: cannot read %s\n", a->png);
  } else if (!(assets = cli_resolve_assets(a->assets, getenv("CA_ASSET_DIR"),
                                           GetApplicationDirectory(), cwd,
                                           cli_dir_exists))) {
    cli_err_printf("error: Circuit Artist assets not found; use --assets\n");
  } else if (root_flag && !cli_dir_exists(root_flag)) {
    cli_err_printf("error: --root directory not found: %s\n", a->root);
  } else {
    root = cli_level_root(root_flag, assets, script);
    cli_setenv("CA_ASSET_DIR", assets);
    if (ensure_data_dir()) {
      SetTraceLogLevel(LOG_WARNING);
      paths_init();
      code = run_level(a, script, png, root);
    }
  }
  free(script);
  free(png);
  free(root_flag);
  free(assets);
  free(root);
  return code;
}
