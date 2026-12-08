// Unit tests for cli_parse_args. Plain main; returns non-zero on first failure.
#include <stdio.h>
#include <string.h>

#include "cli/cli_args.h"

#define CHECK(cond)                                                  \
  do {                                                               \
    if (!(cond)) {                                                   \
      fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__,         \
              __LINE__, #cond);                                      \
      return 1;                                                      \
    }                                                                \
  } while (0)

#define N(a) ((int)(sizeof(a) / sizeof((a)[0])))

static int parse(char** argv, int argc, CliArgs* a, char* err, size_t n) {
  return cli_parse_args(argc, argv, a, err, n);
}

static int test_defaults(void) {
  char* argv[] = {"ca_cli", "a.lua", "b.png"};
  CliArgs a;
  char err[128];
  CHECK(parse(argv, N(argv), &a, err, sizeof(err)) == CLI_ARGS_OK);
  CHECK(!strcmp(a.script, "a.lua"));
  CHECK(!strcmp(a.png, "b.png"));
  CHECK(a.assets == NULL && a.root == NULL);
  CHECK(!a.hidden && !a.pause && !a.quiet);
  CHECK(a.timeout_ticks == 10000000LL);
  CHECK(a.timeout_sec == 60.0);
  return 0;
}

static int test_all_options(void) {
  char* argv[] = {"ca_cli", "--assets", "A", "--root", "R", "--hidden",
                  "--pause", "-q", "--timeout-ticks", "5", "--timeout-sec",
                  "2.5", "s.lua", "p.png"};
  CliArgs a;
  char err[128];
  CHECK(parse(argv, N(argv), &a, err, sizeof(err)) == CLI_ARGS_OK);
  CHECK(!strcmp(a.assets, "A") && !strcmp(a.root, "R"));
  CHECK(a.hidden && a.pause && a.quiet);
  CHECK(a.timeout_ticks == 5 && a.timeout_sec == 2.5);
  CHECK(!strcmp(a.script, "s.lua") && !strcmp(a.png, "p.png"));

  char* argv2[] = {"ca_cli", "--quiet", "s.lua", "p.png"};
  CHECK(parse(argv2, N(argv2), &a, err, sizeof(err)) == CLI_ARGS_OK);
  CHECK(a.quiet);

  // Options may follow the positionals.
  char* argv3[] = {"ca_cli", "s.lua", "p.png", "--hidden", "--assets", "X"};
  CHECK(parse(argv3, N(argv3), &a, err, sizeof(err)) == CLI_ARGS_OK);
  CHECK(a.hidden && !strcmp(a.assets, "X"));
  CHECK(!strcmp(a.script, "s.lua") && !strcmp(a.png, "p.png"));
  return 0;
}

static int test_help(void) {
  CliArgs a;
  char err[128];
  char* h1[] = {"ca_cli", "-h"};
  char* h2[] = {"ca_cli", "--help"};
  CHECK(parse(h1, N(h1), &a, err, sizeof(err)) == CLI_ARGS_HELP);
  CHECK(parse(h2, N(h2), &a, err, sizeof(err)) == CLI_ARGS_HELP);
  CHECK(strstr(cli_usage(), "--timeout-ticks") != NULL);
  return 0;
}

static int expect_usage(char** argv, int argc) {
  CliArgs a;
  char err[128] = "";
  CHECK(parse(argv, argc, &a, err, sizeof(err)) == CLI_ARGS_USAGE);
  CHECK(err[0] != '\0');
  return 0;
}

static int test_usage_errors(void) {
  char* none[] = {"ca_cli"};
  char* one[] = {"ca_cli", "a.lua"};
  char* three[] = {"ca_cli", "a.lua", "b.png", "c"};
  char* bogus[] = {"ca_cli", "--bogus", "a.lua", "b.png"};
  char* noval[] = {"ca_cli", "a.lua", "b.png", "--assets"};
  char* t0[] = {"ca_cli", "--timeout-ticks", "0", "a", "b"};
  char* tneg[] = {"ca_cli", "--timeout-ticks", "-3", "a", "b"};
  char* tabc[] = {"ca_cli", "--timeout-ticks", "abc", "a", "b"};
  char* s0[] = {"ca_cli", "--timeout-sec", "0", "a", "b"};
  char* sx[] = {"ca_cli", "--timeout-sec", "x", "a", "b"};
  char* tlast[] = {"ca_cli", "a", "b", "--timeout-ticks"};
  char* slast[] = {"ca_cli", "a", "b", "--timeout-sec"};
  CHECK(expect_usage(tlast, N(tlast)) == 0);
  CHECK(expect_usage(slast, N(slast)) == 0);
  CHECK(expect_usage(none, N(none)) == 0);
  CHECK(expect_usage(one, N(one)) == 0);
  CHECK(expect_usage(three, N(three)) == 0);
  CHECK(expect_usage(bogus, N(bogus)) == 0);
  CHECK(expect_usage(noval, N(noval)) == 0);
  CHECK(expect_usage(t0, N(t0)) == 0);
  CHECK(expect_usage(tneg, N(tneg)) == 0);
  CHECK(expect_usage(tabc, N(tabc)) == 0);
  CHECK(expect_usage(s0, N(s0)) == 0);
  CHECK(expect_usage(sx, N(sx)) == 0);
  return 0;
}

int main(void) {
  if (test_defaults()) return 1;
  if (test_all_options()) return 1;
  if (test_help()) return 1;
  if (test_usage_errors()) return 1;
  printf("cli_args: all tests passed\n");
  return 0;
}
