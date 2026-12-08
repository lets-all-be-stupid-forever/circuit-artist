#include "cli/cli_args.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char* USAGE =
    "ca_cli [options] <script.lua> <design.png>\n"
    "  --assets DIR     CA asset root (default: $CA_ASSET_DIR, else "
    "<exe dir>/../assets, else ../assets from cwd)\n"
    "  --root DIR       Import/LoadTexture root for the script (default: "
    "<assets>/default_mod for built-in levels, else the script's folder)\n"
    "  --hidden         don't show the window (still created; GL is "
    "required)\n"
    "  --pause          after the result, keep the window open until closed "
    "(X or Esc)\n"
    "  --timeout-ticks N   fail with TIMEOUT after N sim ticks without a "
    "verdict (default 10,000,000)\n"
    "  --timeout-sec S     fail with TIMEOUT after S wall-clock seconds "
    "(default 60)\n"
    "  -q, --quiet      suppress the engine's own progress printfs (Lua print "
    "output is never suppressed)\n"
    "  -h, --help\n";

const char* cli_usage(void) { return USAGE; }

static int fail(char* err, size_t errlen, const char* fmt, const char* a) {
  if (err && errlen) snprintf(err, errlen, fmt, a);
  return CLI_ARGS_USAGE;
}

static int fail_msg(char* err, size_t errlen, const char* msg) {
  if (err && errlen) snprintf(err, errlen, "%s", msg);
  return CLI_ARGS_USAGE;
}

// Parses a strictly positive integer; false on junk, overflow or <= 0.
static bool parse_positive_ll(const char* s, long long* out) {
  char* end = NULL;
  errno = 0;
  long long v = strtoll(s, &end, 10);
  if (errno || end == s || *end != '\0' || v <= 0) return false;
  *out = v;
  return true;
}

static bool parse_positive_double(const char* s, double* out) {
  char* end = NULL;
  errno = 0;
  double v = strtod(s, &end);
  if (errno || end == s || *end != '\0' || !(v > 0.0)) return false;
  *out = v;
  return true;
}

int cli_parse_args(int argc, char** argv, CliArgs* out, char* err,
                   size_t errlen) {
  memset(out, 0, sizeof(*out));
  out->timeout_ticks = 10000000;
  out->timeout_sec = 60.0;
  if (err && errlen) err[0] = '\0';

  int npos = 0;
  for (int i = 1; i < argc; i++) {
    const char* a = argv[i];
    if (!strcmp(a, "-h") || !strcmp(a, "--help")) return CLI_ARGS_HELP;
    if (!strcmp(a, "--hidden")) {
      out->hidden = true;
    } else if (!strcmp(a, "--pause")) {
      out->pause = true;
    } else if (!strcmp(a, "-q") || !strcmp(a, "--quiet")) {
      out->quiet = true;
    } else if (!strcmp(a, "--assets") || !strcmp(a, "--root") ||
               !strcmp(a, "--timeout-ticks") || !strcmp(a, "--timeout-sec")) {
      if (i + 1 >= argc) return fail(err, errlen, "%s needs a value", a);
      const char* v = argv[++i];
      if (!strcmp(a, "--assets")) {
        out->assets = v;
      } else if (!strcmp(a, "--root")) {
        out->root = v;
      } else if (!strcmp(a, "--timeout-ticks")) {
        if (!parse_positive_ll(v, &out->timeout_ticks))
          return fail(err, errlen,
                      "--timeout-ticks needs a positive integer, got '%s'", v);
      } else {
        if (!parse_positive_double(v, &out->timeout_sec))
          return fail(err, errlen,
                      "--timeout-sec needs a positive number, got '%s'", v);
      }
    } else if (a[0] == '-' && a[1] != '\0') {
      return fail(err, errlen, "unknown option '%s'", a);
    } else {
      if (npos == 0) out->script = a;
      else if (npos == 1) out->png = a;
      else return fail(err, errlen, "unexpected extra argument '%s'", a);
      npos++;
    }
  }
  if (npos < 2)
    return fail_msg(err, errlen, "expected <script.lua> <design.png>");
  return CLI_ARGS_OK;
}
