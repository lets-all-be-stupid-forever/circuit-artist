// Unit tests for the cli_out channel and Lua print. Plain main; non-zero on first failure.
#define _CRT_SECURE_NO_WARNINGS
#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cli/cli_out.h"

#define CHECK(cond)                                                  \
  do {                                                               \
    if (!(cond)) {                                                   \
      fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__,         \
              __LINE__, #cond);                                      \
      return 1;                                                      \
    }                                                                \
  } while (0)

static FILE* g_out;
static FILE* g_err;

static void fresh(void) {
  if (g_out) fclose(g_out);
  if (g_err) fclose(g_err);
  g_out = tmpfile();
  g_err = tmpfile();
  cli_out_init(g_out, g_err);
}

// Reads the whole file into a static buffer.
static const char* slurp(FILE* f) {
  static char buf[512];
  fflush(f);
  rewind(f);
  size_t n = fread(buf, 1, sizeof(buf) - 1, f);
  buf[n] = 0;
  return buf;
}

int main(void) {
  fresh();
  cli_out_write("abc", 3);
  cli_out_result("PASS ticks=%d", 5);
  CHECK(!strcmp(slurp(g_out), "abc\nRESULT: PASS ticks=5\n"));

  fresh();
  cli_out_write("x\n", 2);
  cli_out_result("FAIL ticks=%d", 1);
  CHECK(!strcmp(slurp(g_out), "x\nRESULT: FAIL ticks=1\n"));

  fresh();
  cli_out_result("LUA_ERROR");
  CHECK(!strcmp(slurp(g_out), "RESULT: LUA_ERROR\n"));

  fresh();
  cli_out_printf("n=%d", 7);
  cli_err_printf("warn %s\n", "me");
  CHECK(!strcmp(slurp(g_out), "n=7"));
  CHECK(!strcmp(slurp(g_err), "warn me\n"));

  fresh();
  lua_State* L = luaL_newstate();
  luaL_openlibs(L);
  lua_pushcfunction(L, cli_lua_print);
  lua_setglobal(L, "print");
  CHECK(luaL_dostring(L, "print('a', 1, nil, true)") == 0);
  CHECK(!strcmp(slurp(g_out), "a\t1\tnil\ttrue\n"));
  cli_out_result("PASS ticks=0");
  CHECK(!strcmp(slurp(g_out), "a\t1\tnil\ttrue\nRESULT: PASS ticks=0\n"));

  fresh();
  CHECK(luaL_dostring(L, "print()") == 0);
  CHECK(!strcmp(slurp(g_out), "\n"));

  // After cli_out_end nothing more reaches out; cli_out_init restarts it.
  fresh();
  cli_out_result("PASS ticks=1");
  cli_out_end();
  CHECK(luaL_dostring(L, "print('late')") == 0);
  cli_out_printf("x");
  cli_out_result("FAIL ticks=2");
  CHECK(!strcmp(slurp(g_out), "RESULT: PASS ticks=1\n"));
  fresh();
  cli_out_printf("y");
  CHECK(!strcmp(slurp(g_out), "y"));

  lua_close(L);
  printf("ok\n");
  return 0;
}
