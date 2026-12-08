#include <stdio.h>

#include "cli/cli_args.h"

static bool readable(const char* path) {
  FILE* f = fopen(path, "rb");
  if (!f) return false;
  fclose(f);
  return true;
}

int main(int argc, char** argv) {
  setvbuf(stdout, NULL, _IONBF, 0);
  CliArgs args;
  char err[256];
  int rc = cli_parse_args(argc, argv, &args, err, sizeof(err));
  if (rc == CLI_ARGS_HELP) {
    fputs(cli_usage(), stdout);
    return 0;
  }
  if (rc == CLI_ARGS_USAGE) {
    fprintf(stderr, "error: %s\n%s", err, cli_usage());
    return 64;
  }
  const char* files[2] = {args.script, args.png};
  for (int i = 0; i < 2; i++) {
    if (!readable(files[i])) {
      fprintf(stderr, "error: cannot read %s\n", files[i]);
      return 64;
    }
  }
  fprintf(stderr, "not implemented\n");
  return 3;
}
