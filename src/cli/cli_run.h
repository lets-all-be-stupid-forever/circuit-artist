#ifndef CA_CLI_RUN_H
#define CA_CLI_RUN_H

#include "cli/cli_args.h"

// Exit codes of ca_cli.
enum {
  CLI_EXIT_PASS = 0,
  CLI_EXIT_FAIL = 1,           // level paused without completing
  CLI_EXIT_CIRCUIT_ERROR = 2,  // disconnected / conflict / too slow
  CLI_EXIT_LUA_ERROR = 3,      // load, _Setup, _Start or _Update raised
  CLI_EXIT_TIMEOUT = 4,
  CLI_EXIT_ABORTED = 5,  // window closed before a verdict
  CLI_EXIT_USAGE = 64,
};

// Loads the level script and the PNG, runs the simulation to a verdict and
// prints the RESULT line. Returns one of the CLI_EXIT_* codes.
int cli_run(const CliArgs* a);

#endif
