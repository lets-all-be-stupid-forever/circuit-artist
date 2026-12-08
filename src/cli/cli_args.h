#ifndef CLI_ARGS_H
#define CLI_ARGS_H

#include <stdbool.h>
#include <stddef.h>

// Command line of ca_cli (see the usage text for the meaning of each field).
typedef struct {
  const char* script;      // positional 1
  const char* png;         // positional 2
  const char* assets;      // --assets DIR or NULL
  const char* root;        // --root DIR or NULL
  bool hidden, pause, quiet;
  long long timeout_ticks; // default 10000000
  double timeout_sec;      // default 60.0
} CliArgs;

enum { CLI_ARGS_OK = 0, CLI_ARGS_HELP = 1, CLI_ARGS_USAGE = 64 };

// Parses argv into out. Returns CLI_ARGS_OK, CLI_ARGS_HELP, or CLI_ARGS_USAGE
// (then err holds a one-line message). Strings in out point into argv.
int cli_parse_args(int argc, char** argv, CliArgs* out, char* err,
                   size_t errlen);

// The usage text, ending in a newline.
const char* cli_usage(void);

#endif
