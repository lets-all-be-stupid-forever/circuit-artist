#include "cli/cli_out.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <io.h>
#define CLI_DUP _dup
#define CLI_FDOPEN _fdopen
#define CLI_FILENO _fileno
#define CLI_NULL_DEV "NUL"
#else
#include <unistd.h>
#define CLI_DUP dup
#define CLI_FDOPEN fdopen
#define CLI_FILENO fileno
#define CLI_NULL_DEV "/dev/null"
#endif

#include <lauxlib.h>

static FILE* g_out = NULL;
static FILE* g_err = NULL;
static int g_last = -1;  // last byte written to out, -1 if none
static bool g_ended = false;

void cli_out_init(FILE* out, FILE* err) {
  g_out = out;
  g_err = err;
  g_last = -1;
  g_ended = false;
}

FILE* cli_out_take_stdout(bool quiet) {
  fflush(stdout);
  int fd = CLI_DUP(CLI_FILENO(stdout));
  if (fd < 0) return NULL;
  FILE* f = CLI_FDOPEN(fd, "w");
  if (!f) return NULL;
  setvbuf(f, NULL, _IONBF, 0);
  if (quiet) {
    if (!freopen(CLI_NULL_DEV, "w", stdout)) return NULL;
  }
  return f;
}

void cli_out_write(const char* s, size_t n) {
  if (n == 0 || g_ended) return;
  fflush(stdout);  // engine output may share fd 1; keep order
  fwrite(s, 1, n, g_out);
  g_last = (unsigned char)s[n - 1];
}

static void out_vprintf(const char* fmt, va_list ap) {
  va_list ap2;
  va_copy(ap2, ap);
  int n = vsnprintf(NULL, 0, fmt, ap2);
  va_end(ap2);
  if (n <= 0) return;
  char* buf = malloc((size_t)n + 1);
  if (!buf) return;
  vsnprintf(buf, (size_t)n + 1, fmt, ap);
  cli_out_write(buf, (size_t)n);
  free(buf);
}

void cli_out_printf(const char* fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  out_vprintf(fmt, ap);
  va_end(ap);
}

void cli_out_result(const char* fmt, ...) {
  if (g_last != -1 && g_last != '\n') cli_out_write("\n", 1);
  cli_out_write("RESULT: ", 8);
  va_list ap;
  va_start(ap, fmt);
  out_vprintf(fmt, ap);
  va_end(ap);
  cli_out_write("\n", 1);
  fflush(g_out);
}

void cli_out_end(void) {
  fflush(g_out);
  g_ended = true;
}

void cli_err_printf(const char* fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  vfprintf(g_err, fmt, ap);
  va_end(ap);
  fflush(g_err);
}

int cli_lua_print(lua_State* L) {
  int n = lua_gettop(L);
  for (int i = 1; i <= n; i++) {
    size_t len;
    const char* s = luaL_tolstring(L, i, &len);
    if (i > 1) cli_out_write("\t", 1);
    cli_out_write(s, len);
    lua_pop(L, 1);
  }
  cli_out_write("\n", 1);
  fflush(g_out);
  return 0;
}
