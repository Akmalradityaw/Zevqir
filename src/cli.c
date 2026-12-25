#include "cli.h"
#include "version.h"

#include <string.h>

static void set_error(CliOptions *out, const char *fmt, const char *arg) {
    if (arg != NULL) {
        int n = snprintf(out->error, sizeof(out->error), fmt, arg);
        if (n < 0) {
            out->error[0] = '\0';
        }
    } else {
        int n = snprintf(out->error, sizeof(out->error), "%s", fmt);
        if (n < 0) {
            out->error[0] = '\0';
        }
    }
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
        "  run <file%s>      Execute a Zevqir source file\n"
        "  repl               Start the interactive REPL\n"
        "\n"
        "Options:\n"
        "  --version, -v      Print version and exit\n"
        "  --help, -h         Print this help message and exit\n",
        name, ZEVQIR_EXT);
}

int cli_parse_args(int argc, char **argv, CliOptions *out) {
    if (out == NULL) {
        return EXIT_USAGE;
    }

    memset(out, 0, sizeof(*out));
    out->cmd = CLI_CMD_NONE;

    if (argc <= 1 || argv == NULL) {
        out->cmd = CLI_CMD_REPL;
        return EXIT_OK;
    }

    const char *arg1 = argv[1];
    if (arg1 == NULL) {
        set_error(out, "null command argument", NULL);
        return EXIT_USAGE;
    }

    if (strcmp(arg1, "--version") == 0 || strcmp(arg1, "-v") == 0) {
        out->cmd = CLI_CMD_VERSION;
        return EXIT_OK;
    }

    if (strcmp(arg1, "--help") == 0 || strcmp(arg1, "-h") == 0) {
        out->cmd = CLI_CMD_HELP;
        return EXIT_OK;
    }

    if (strcmp(arg1, "repl") == 0) {
        if (argc > 2) {
            set_error(out, "unexpected argument for 'repl': %s", argv[2]);
            return EXIT_USAGE;
        }
        out->cmd = CLI_CMD_REPL;
        return EXIT_OK;
    }

    if (strcmp(arg1, "run") == 0) {
        if (argc < 3 || argv[2] == NULL || argv[2][0] == '\0') {
            set_error(out, "missing source file path for 'run'", NULL);
            return EXIT_USAGE;
        }
        if (argc > 3) {
            set_error(out, "unexpected argument for 'run': %s", argv[3]);
            return EXIT_USAGE;
        }
        out->cmd = CLI_CMD_RUN;
        out->input_path = argv[2];
        return EXIT_OK;
    }

    set_error(out, "Unknown option: %s", arg1);
    return EXIT_USAGE;
}
