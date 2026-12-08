#include "cli/cli_paths.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <ctype.h>
#define PATH_CHAR_EQ(a, b) (tolower((unsigned char)(a)) == tolower((unsigned char)(b)))
#else
#define PATH_CHAR_EQ(a, b) ((a) == (b))
#endif

static bool is_sep(char c) { return c == '/' || c == '\\'; }

// Length of the root prefix of p: 2 for "X:", 0 otherwise.
static size_t drive_len(const char* p) {
  return ((p[0] >= 'A' && p[0] <= 'Z') || (p[0] >= 'a' && p[0] <= 'z')) &&
                 p[1] == ':'
             ? 2
             : 0;
}

static bool is_absolute(const char* p) {
  size_t d = drive_len(p);
  return is_sep(p[d]) || (d == 2 && is_sep(p[2]));
}

char* cli_abspath(const char* path, const char* cwd) {
  if (!path || !*path) return NULL;
  size_t n = strlen(path) + (cwd ? strlen(cwd) : 0) + 2;
  char* joined = malloc(n);
  if (!joined) return NULL;
  if (is_absolute(path) || !cwd || !*cwd) {
    snprintf(joined, n, "%s", path);
  } else {
    snprintf(joined, n, "%s/%s", cwd, path);
  }
  for (char* c = joined; *c; c++)
    if (*c == '\\') *c = '/';

  char* out = malloc(strlen(joined) + 2);
  if (!out) {
    free(joined);
    return NULL;
  }
  size_t d = drive_len(joined);
  memcpy(out, joined, d);
  size_t len = d;
  const char* p = joined + d;
  bool rooted = *p == '/';
  size_t base = len;  // length of the root prefix kept in out
  if (rooted) {
    out[len++] = '/';
    base = len;
  }
  while (*p) {
    while (*p == '/') p++;
    if (!*p) break;
    const char* seg = p;
    while (*p && *p != '/') p++;
    size_t sl = (size_t)(p - seg);
    if (sl == 1 && seg[0] == '.') continue;
    if (sl == 2 && seg[0] == '.' && seg[1] == '.') {
      // Drop the last segment; ".." above the root is ignored.
      size_t k = len;
      while (k > base && out[k - 1] == '/') k--;
      while (k > base && out[k - 1] != '/') k--;
      len = k;
      continue;
    }
    if (len > base && out[len - 1] != '/') out[len++] = '/';
    memcpy(out + len, seg, sl);
    len += sl;
  }
  while (len > base && out[len - 1] == '/') len--;
  out[len] = 0;
  free(joined);
  return out;
}

bool cli_dir_exists(const char* path) {
  struct stat st;
  return path && *path && stat(path, &st) == 0 && (st.st_mode & S_IFMT) == S_IFDIR;
}

static char* join_abs(const char* dir, const char* rel, const char* cwd) {
  size_t n = strlen(dir) + strlen(rel) + 2;
  char* t = malloc(n);
  if (!t) return NULL;
  snprintf(t, n, "%s/%s", dir, rel);
  char* r = cli_abspath(t, cwd);
  free(t);
  return r;
}

char* cli_resolve_assets(const char* flag, const char* env, const char* exe_dir,
                         const char* cwd, bool (*dir_exists)(const char*)) {
  const char* given = (flag && *flag) ? flag : (env && *env) ? env : NULL;
  if (given) {
    char* a = cli_abspath(given, cwd);
    if (a && !dir_exists(a)) {
      free(a);
      a = NULL;
    }
    return a;
  }
  const char* bases[2] = {exe_dir, cwd};
  for (int i = 0; i < 2; i++) {
    if (!bases[i] || !*bases[i]) continue;
    char* a = join_abs(bases[i], "../assets", cwd);
    if (a && dir_exists(a)) return a;
    free(a);
  }
  return NULL;
}

char* cli_level_root(const char* root_flag, const char* assets_abs,
                     const char* script_abs) {
  if (root_flag && *root_flag) return cli_abspath(root_flag, NULL);
  if (!script_abs) return NULL;
  if (assets_abs && *assets_abs) {
    char* mod = join_abs(assets_abs, "default_mod", NULL);
    if (mod) {
      size_t ml = strlen(mod);
      size_t i = 0;
      while (i < ml && script_abs[i] && PATH_CHAR_EQ(mod[i], script_abs[i])) i++;
      if (i == ml && script_abs[ml] == '/') return mod;
      free(mod);
    }
  }
  char* dir = cli_abspath(script_abs, NULL);
  if (!dir) return NULL;
  char* slash = strrchr(dir, '/');
  if (slash && slash > dir && !(slash == dir + 2 && dir[1] == ':'))
    *slash = 0;
  else if (slash)
    slash[1] = 0;  // keep "/" or "C:/"
  return dir;
}
