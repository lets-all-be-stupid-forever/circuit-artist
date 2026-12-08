#include <stdio.h>

#include "cli/cli_args.h"
#include "cli/cli_out.h"
#include "cli/cli_run.h"

int main(int argc, char** argv) {
  setvbuf(stdout, NULL, _IONBF, 0);
  cli_out_init(stdout, stderr);
  CliArgs args;
  char err[256];
  int rc = cli_parse_args(argc, argv, &args, err, sizeof(err));
  if (rc == CLI_ARGS_HELP) {
    cli_out_printf("%s", cli_usage());
    return CLI_EXIT_PASS;
  }
  if (rc == CLI_ARGS_USAGE) {
    cli_err_printf("error: %s\n%s", err, cli_usage());
    return CLI_EXIT_USAGE;
  }
  return cli_run(&args);
}
