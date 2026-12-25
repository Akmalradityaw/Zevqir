#include <stdio.h>
#include "cli.h"

int main(int argc, char **argv) {
    const char *prog = (argc > 0 && argv != NULL && argv[0] != NULL && argv[0][0] != '\0')
        ? argv[0]
        : "zevqir";
    CliOptions opts;
    int status = cli_parse_args(argc, argv, &opts);

    if (status != EXIT_OK) {
        fprintf(stderr, "[ERR] %s\n", opts.error);
        fprintf(stderr, "Usage: %s <command> [options]\n", prog);
        return status;
    }

    switch (opts.cmd) {
        case CLI_CMD_VERSION:
            cli_print_version(stdout);
            return EXIT_OK;
        case CLI_CMD_HELP:
            cli_print_help(stdout, prog);
            return EXIT_OK;
        case CLI_CMD_RUN:
            fprintf(stderr, "[ERR] command 'run' is not implemented yet (planned for v0.4.0): %s\n",
                    opts.input_path);
            return EXIT_USAGE;
        case CLI_CMD_REPL:
            fprintf(stderr, "[ERR] command 'repl' is not implemented yet (planned for v0.4.2)\n");
            return EXIT_USAGE;
        case CLI_CMD_NONE:
        default:
            cli_print_help(stderr, prog);
            return EXIT_USAGE;
    }
}
