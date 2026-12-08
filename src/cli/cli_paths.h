#ifndef CLI_PATHS_H
#define CLI_PATHS_H

#include <stdbool.h>

// Path helpers for ca_cli. Every function that returns char* returns a
// malloc'd string with forward slashes and no trailing slash (except a bare
// root such as "C:/" or "/"), or NULL; the caller frees it.

// path joined onto cwd when relative, with '.' and '..' resolved.
char* cli_abspath(const char* path, const char* cwd);

// Asset root: flag, else env, else <exe_dir>/../assets, else <cwd>/../assets.
// The first candidate that is given (non-empty) and, for the fallbacks, exists
// wins; a given flag or env that names a missing dir yields NULL.
char* cli_resolve_assets(const char* flag, const char* env, const char* exe_dir,
                         const char* cwd, bool (*dir_exists)(const char*));

// Import root for the script: root_flag (absolute) if given; else
// <assets_abs>/default_mod if script_abs is inside it (case-insensitive on
// Windows); else the script's directory.
char* cli_level_root(const char* root_flag, const char* assets_abs,
                     const char* script_abs);

// True if path is an existing directory.
bool cli_dir_exists(const char* path);

#endif
