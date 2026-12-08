// Unit tests for the cli_paths functions. Plain main; returns non-zero on first failure.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cli/cli_paths.h"

#define CHECK(cond)                                                  \
  do {                                                               \
    if (!(cond)) {                                                   \
      fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__,         \
              __LINE__, #cond);                                      \
      return 1;                                                      \
    }                                                                \
  } while (0)

// Frees s and returns whether it equals want (both NULL counts as equal).
static int eq_free(char* s, const char* want) {
  int ok = (s == NULL && want == NULL) ||
           (s != NULL && want != NULL && !strcmp(s, want));
  if (!ok) fprintf(stderr, "  got '%s', want '%s'\n", s ? s : "(null)",
                   want ? want : "(null)");
  free(s);
  return ok;
}

static const char* g_dirs[8];
static bool fake_exists(const char* p) {
  for (int i = 0; g_dirs[i]; i++)
    if (!strcmp(g_dirs[i], p)) return true;
  return false;
}

static int test_abspath(void) {
  CHECK(eq_free(cli_abspath("a/../b/c.lua", "C:/x/y"), "C:/x/y/b/c.lua"));
  CHECK(eq_free(cli_abspath("a\\b\\c.lua", "C:\\x\\y\\"), "C:/x/y/a/b/c.lua"));
  CHECK(eq_free(cli_abspath("C:\\p q\\r.png", "D:/ignored"), "C:/p q/r.png"));
  CHECK(eq_free(cli_abspath("/u/v", "C:/x"), "/u/v"));
  CHECK(eq_free(cli_abspath("my dir/f g.png", "/w/s p"), "/w/s p/my dir/f g.png"));
  CHECK(eq_free(cli_abspath("../../z", "C:/x/y"), "C:/z"));
  CHECK(eq_free(cli_abspath("./a//b/", "/r"), "/r/a/b"));
  CHECK(eq_free(cli_abspath("..", "C:/"), "C:/"));
  return 0;
}

static int test_assets(void) {
  const char* exe = "C:/b/build";
  const char* cwd = "C:/w/dir";
  // flag wins over env, env over exe dir, exe dir over cwd
  g_dirs[0] = "C:/f"; g_dirs[1] = "C:/e"; g_dirs[2] = "C:/b/assets";
  g_dirs[3] = "C:/w/assets"; g_dirs[4] = NULL;
  CHECK(eq_free(cli_resolve_assets("C:/f", "C:/e", exe, cwd, fake_exists), "C:/f"));
  CHECK(eq_free(cli_resolve_assets(NULL, "C:/e", exe, cwd, fake_exists), "C:/e"));
  CHECK(eq_free(cli_resolve_assets(NULL, NULL, exe, cwd, fake_exists), "C:/b/assets"));
  g_dirs[2] = NULL;
  g_dirs[2] = "C:/w/assets"; g_dirs[3] = NULL;
  CHECK(eq_free(cli_resolve_assets(NULL, NULL, exe, cwd, fake_exists),
                "C:/w/assets"));
  // relative flag resolves against cwd
  g_dirs[0] = "C:/w/dir/rel"; g_dirs[1] = NULL;
  CHECK(eq_free(cli_resolve_assets("rel", NULL, exe, cwd, fake_exists),
                "C:/w/dir/rel"));
  // all missing -> NULL; flag naming a missing dir -> NULL (no fallthrough)
  g_dirs[0] = "C:/b/assets"; g_dirs[1] = NULL;
  CHECK(eq_free(cli_resolve_assets("C:/missing", NULL, exe, cwd, fake_exists), NULL));
  CHECK(eq_free(cli_resolve_assets(NULL, "C:/missing", exe, cwd, fake_exists), NULL));
  g_dirs[0] = NULL;
  CHECK(eq_free(cli_resolve_assets(NULL, NULL, exe, cwd, fake_exists), NULL));
  CHECK(eq_free(cli_resolve_assets("", "", exe, cwd, fake_exists), NULL));
  return 0;
}

static int test_level_root(void) {
  CHECK(eq_free(cli_level_root("D:/r", "C:/A", "C:/A/default_mod/x.lua"), "D:/r"));
  CHECK(eq_free(cli_level_root(NULL, "C:/A", "C:/A/default_mod/levels/kernels/and.lua"),
                "C:/A/default_mod"));
  CHECK(eq_free(cli_level_root(NULL, "C:/A", "D:/tests/my test/t.lua"),
                "D:/tests/my test"));
  CHECK(eq_free(cli_level_root(NULL, "C:/A", "C:/A/default_mod_extra/x.lua"),
                "C:/A/default_mod_extra"));
#ifdef _WIN32
  CHECK(eq_free(cli_level_root(NULL, "C:/A", "c:/a/DEFAULT_MOD/l/x.lua"),
                "C:/A/default_mod"));
#endif
  return 0;
}

int main(void) {
  if (test_abspath()) return 1;
  if (test_assets()) return 1;
  if (test_level_root()) return 1;
  puts("cli_paths: all passed");
  return 0;
}
