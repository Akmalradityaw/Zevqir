#include <stdio.h>
#include <string.h>
#include "cli.h"

static int g_passed = 0;
static int g_failed = 0;

static void check(int cond, const char *name) {
    if (cond) {
        g_passed += 1;
    } else {
        fprintf(stderr, "[ERR] test_cli failed: %s\n", name);
        g_failed += 1;
    }
}

int main(void) {
    CliOptions opts;

    /* --version and -v */
    char *v1[] = {"zevqir", "--version"};
    check(cli_parse_args(2, v1, &opts) == EXIT_OK && opts.cmd == CLI_CMD_VERSION, "--version");

    char *v2[] = {"zevqir", "-v"};
    check(cli_parse_args(2, v2, &opts) == EXIT_OK && opts.cmd == CLI_CMD_VERSION, "-v");

    /* --help and -h */
    char *h1[] = {"zevqir", "--help"};
    check(cli_parse_args(2, h1, &opts) == EXIT_OK && opts.cmd == CLI_CMD_HELP, "--help");

    char *h2[] = {"zevqir", "-h"};
    check(cli_parse_args(2, h2, &opts) == EXIT_OK && opts.cmd == CLI_CMD_HELP, "-h");

    /* no args / repl */
    char *r0[] = {"zevqir"};
    check(cli_parse_args(1, r0, &opts) == EXIT_OK && opts.cmd == CLI_CMD_REPL, "default repl");

    char *r1[] = {"zevqir", "repl"};
    check(cli_parse_args(2, r1, &opts) == EXIT_OK && opts.cmd == CLI_CMD_REPL, "explicit repl");

    /* run valid */
    char *run_ok[] = {"zevqir", "run", "examples/hello.zvk"};
    check(cli_parse_args(3, run_ok, &opts) == EXIT_OK &&
          opts.cmd == CLI_CMD_RUN &&
          opts.input_path != NULL &&
          strcmp(opts.input_path, "examples/hello.zvk") == 0,
          "run with path");

    /* error cases */
    char *run_missing[] = {"zevqir", "run"};
    check(cli_parse_args(2, run_missing, &opts) == EXIT_USAGE, "run missing path");

    char *run_extra[] = {"zevqir", "run", "a.zvk", "b.zvk"};
    check(cli_parse_args(4, run_extra, &opts) == EXIT_USAGE, "run extra arg");

    char *repl_extra[] = {"zevqir", "repl", "--bad"};
    check(cli_parse_args(3, repl_extra, &opts) == EXIT_USAGE, "repl extra arg");

    char *bogus[] = {"zevqir", "--bogus"};
    check(cli_parse_args(2, bogus, &opts) == EXIT_USAGE &&
          strstr(opts.error, "--bogus") != NULL,
          "unknown option --bogus");

    check(cli_parse_args(1, r0, NULL) == EXIT_USAGE, "null out pointer");

    if (g_failed > 0) {
        fprintf(stderr, "[ERR] test_cli: %d failed, %d passed\n", g_failed, g_passed);
        return 1;
    }

    printf("[OK] test_cli: %d cases passed\n", g_passed);
    return 0;
}
