#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "cli.h"

int main(void) {
    CliOptions o;

    char *v1[] = {"zevqir", "--version"};
    assert(cli_parse_args(2, v1, &o) == EXIT_OK && o.cmd == CLI_CMD_VERSION);

    char *v2[] = {"zevqir", "-v"};
    assert(cli_parse_args(2, v2, &o) == EXIT_OK && o.cmd == CLI_CMD_VERSION);

    char *h1[] = {"zevqir", "--help"};
    assert(cli_parse_args(2, h1, &o) == EXIT_OK && o.cmd == CLI_CMD_HELP);

    char *r0[] = {"zevqir"};
    assert(cli_parse_args(1, r0, &o) == EXIT_OK && o.cmd == CLI_CMD_REPL);

    char *r1[] = {"zevqir", "repl"};
    assert(cli_parse_args(2, r1, &o) == EXIT_OK && o.cmd == CLI_CMD_REPL);

    char *run1[] = {"zevqir", "run", "examples/hello.zvk"};
    assert(cli_parse_args(3, run1, &o) == EXIT_OK && o.cmd == CLI_CMD_RUN);
    assert(strcmp(o.input_path, "examples/hello.zvk") == 0);

    char *run2[] = {"zevqir", "run", "a.zvk", "--debug", "--vm", "--max-steps", "500"};
    assert(cli_parse_args(7, run2, &o) == EXIT_OK && o.http_debug == 1 && o.use_vm == 1 && o.max_steps == 500);

    char *chk[] = {"zevqir", "check", "a.zvk"};
    assert(cli_parse_args(3, chk, &o) == EXIT_OK && o.cmd == CLI_CMD_CHECK);

    char *tst[] = {"zevqir", "test", "a.zvk"};
    assert(cli_parse_args(3, tst, &o) == EXIT_OK && o.cmd == CLI_CMD_TEST);

    char *fmt[] = {"zevqir", "fmt", "a.zvk"};
    assert(cli_parse_args(3, fmt, &o) == EXIT_OK && o.cmd == CLI_CMD_FMT);

    char *dt[] = {"zevqir", "--dump-tokens", "a.zvk"};
    assert(cli_parse_args(3, dt, &o) == EXIT_OK && o.cmd == CLI_CMD_DUMP_TOKENS);

    char *da[] = {"zevqir", "--dump-ast", "a.zvk"};
    assert(cli_parse_args(3, da, &o) == EXIT_OK && o.cmd == CLI_CMD_DUMP_AST);

    char *bad1[] = {"zevqir", "run"};
    assert(cli_parse_args(2, bad1, &o) == EXIT_USAGE);

    char *bad2[] = {"zevqir", "--bogus"};
    assert(cli_parse_args(2, bad2, &o) == EXIT_USAGE);

    printf("[OK] test_cli: 14 cases passed\n");
    return 0;
}
