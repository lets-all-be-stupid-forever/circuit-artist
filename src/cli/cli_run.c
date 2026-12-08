#include "cli/cli_run.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define CLI_GETCWD _getcwd
#else
#include <unistd.h>
#define CLI_GETCWD getcwd
#endif

#include "cli/cli_out.h"
#include "cli/cli_paths.h"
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
#include "wire_graph.h"

#define CLI_SLICE_SEC 0.008         // stepping time per window frame
#define CLI_MAX_DECODED_LAYERS 256  // layer count is one byte in the PNG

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

// <system temp>/ca_cli, malloc'd.
static char* default_data_dir(void) {
#ifdef _WIN32
  const char* t = getenv("TEMP");
  if (!t || !*t) t = getenv("TMP");
  if (!t || !*t) t = ".";
#else
  const char* t = getenv("TMPDIR");
  if (!t || !*t) t = "/tmp";
#endif
  size_t n = strlen(t) + 8;
  char* d = malloc(n);
  if (d) snprintf(d, n, "%s/ca_cli", t);
  return d;
}

// Window, frame and render of the circuit: filled in by the window task.
static void cli_draw_frame(Sim* sim, int frame_steps) {
  (void)sim;
  (void)frame_steps;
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
    cli_draw_frame(sim, steps);
    SwapScreenBuffer();
    PollInputEvents();
    if (WindowShouldClose()) {
      snprintf(res, len, "ABORTED");
      return CLI_EXIT_ABORTED;
    }
  }
}

static bool readable(const char* path) {
  FILE* f = fopen(path, "rb");
  if (!f) return false;
  fclose(f);
  return true;
}

// Window, level and simulation; prints the RESULT line. script and root are
// kept by the level until it is destroyed.
static int run_level(const CliArgs* a, char* script, const char* png,
                     char* root) {
  SetConfigFlags(FLAG_WINDOW_RESIZABLE | (a->hidden ? FLAG_WINDOW_HIDDEN : 0));
  InitWindow(800, 600, TextFormat("ca_cli - %s - %s", a->script, a->png));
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
  if (sim_has_errors(&sim)) {
    char kinds[64];
    report_circuit_errors(&sim, kinds, sizeof(kinds));
    snprintf(res, sizeof(res), "CIRCUIT_ERROR %s", kinds);
    code = CLI_EXIT_CIRCUIT_ERROR;
    goto destroy;
  }
  code = step_to_verdict(&sim, &hsim, a, t0, res, sizeof(res));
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
  return code;
}

int cli_run(const CliArgs* a) {
  FILE* out = cli_out_take_stdout(a->quiet);
  if (!out) {
    cli_err_printf("error: cannot set up stdout\n");
    return CLI_EXIT_USAGE;
  }
  cli_out_init(out, stderr);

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
  } else {
    root = cli_level_root(root_flag, assets, script);
    cli_setenv("CA_ASSET_DIR", assets);
    const char* data_env = getenv("CA_DATA_DIR");
    if (!data_env || !*data_env) {
      char* data = default_data_dir();
      if (data) cli_setenv("CA_DATA_DIR", data);
      free(data);
    }
    SetTraceLogLevel(LOG_WARNING);
    paths_init();
    code = run_level(a, script, png, root);
  }
  free(script);
  free(png);
  free(root_flag);
  free(assets);
  free(root);
  return code;
}
