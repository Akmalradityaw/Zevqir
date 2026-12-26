#include "cli.h"
#include "version.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

static void set_error(CliOptions *out, const char *fmt, const char *arg) {
    if (arg != NULL) snprintf(out->error, sizeof(out->error), fmt, arg);
    else snprintf(out->error, sizeof(out->error), "%s", fmt);
}

void cli_print_version(FILE *stream) {
    fprintf(stream, "%s v%s\n", ZEVQIR_NAME, ZEVQIR_VERSION);
}

void cli_print_help(FILE *stream, const char *prog) {
    const char *name = (prog != NULL && prog[0] != '\0') ? prog : "zevqir";
    fprintf(stream,
        "Usage: %s <command> [options]\n"
        "\n"
        "Commands:\n"
        "  run <file%s>       Execute a Zevqir source file\n"
        "  repl                Start the interactive REPL\n"
        "  check <file%s>     Parse and validate without executing\n"
        "  test <file%s>      Run all test_* functions in a file\n"
        "  fmt <file%s|->   Format source file or stdin to stdout\n"
        "  lsp                 Start JSON-RPC stdio language server\n"
        "\n"
        "Options:\n"
        "  --dump-tokens <f>   Dump lexer tokens with line:col\n"
        "  --dump-ast <f>      Dump parsed AST tree\n"
        "  --debug             Enable /_debug HTTP endpoint\n"
        "  --vm                Run via bytecode VM\n"
        "  --max-steps <N>     Limit execution steps (0 = unlimited)\n"
        "  --version, -v       Print version and exit\n"
        "  --help, -h          Print this help message and exit\n",
        name, ZEVQIR_EXT, ZEVQIR_EXT, ZEVQIR_EXT, ZEVQIR_EXT);
}

int cli_parse_args(int argc, char **argv, CliOptions *out) {
    if (out == NULL) return EXIT_USAGE;
    memset(out, 0, sizeof(*out));
    if (argc <= 1 || argv == NULL) {
        out->cmd = CLI_CMD_REPL;
        return EXIT_OK;
    }
    const char *a1 = argv[1];
    if (strcmp(a1, "--version") == 0 || strcmp(a1, "-v") == 0) {
        out->cmd = CLI_CMD_VERSION;
        return EXIT_OK;
    }
    if (strcmp(a1, "--help") == 0 || strcmp(a1, "-h") == 0) {
        out->cmd = CLI_CMD_HELP;
        return EXIT_OK;
    }
    if (strcmp(a1, "repl") == 0) {
        if (argc > 2) { set_error(out, "unexpected argument for 'repl': %s", argv[2]); return EXIT_USAGE; }
        out->cmd = CLI_CMD_REPL;
        return EXIT_OK;
    }
    if (strcmp(a1, "lsp") == 0) {
        out->cmd = CLI_CMD_LSP;
        return EXIT_OK;
    }
    if (strcmp(a1, "--dump-tokens") == 0 || strcmp(a1, "--dump-ast") == 0) {
        if (argc < 3 || argv[2][0] == '\0') { set_error(out, "missing file path for %s", a1); return EXIT_USAGE; }
        out->cmd = (strcmp(a1, "--dump-tokens") == 0) ? CLI_CMD_DUMP_TOKENS : CLI_CMD_DUMP_AST;
        out->dump_tokens = (out->cmd == CLI_CMD_DUMP_TOKENS);
        out->dump_ast = (out->cmd == CLI_CMD_DUMP_AST);
        out->input_path = argv[2];
        return EXIT_OK;
    }
    if (strcmp(a1, "run") == 0 || strcmp(a1, "check") == 0 ||
        strcmp(a1, "test") == 0 || strcmp(a1, "fmt") == 0) {
        if (argc < 3 || argv[2][0] == '\0') { set_error(out, "missing source file path for '%s'", a1); return EXIT_USAGE; }
        if (strcmp(a1, "run") == 0) out->cmd = CLI_CMD_RUN;
        else if (strcmp(a1, "check") == 0) out->cmd = CLI_CMD_CHECK;
        else if (strcmp(a1, "test") == 0) out->cmd = CLI_CMD_TEST;
        else out->cmd = CLI_CMD_FMT;
        out->input_path = argv[2];
        for (int i = 3; i < argc; i++) {
            if (strcmp(argv[i], "--debug") == 0) out->http_debug = 1;
            else if (strcmp(argv[i], "--vm") == 0) out->use_vm = 1;
            else if (strcmp(argv[i], "--max-steps") == 0 && i + 1 < argc) {
                errno = 0;
                char *end = NULL;
                unsigned long long v = strtoull(argv[++i], &end, 10);
                if (errno == ERANGE || !end || *end != '\0') {
                    set_error(out, "invalid --max-steps value: %s", argv[i]);
                    return EXIT_USAGE;
                }
                out->max_steps = (uint64_t)v;
            } else {
                set_error(out, "Unknown option: %s", argv[i]);
                return EXIT_USAGE;
            }
        }
        return EXIT_OK;
    }
    set_error(out, "Unknown option: %s", a1);
    return EXIT_USAGE;
}
