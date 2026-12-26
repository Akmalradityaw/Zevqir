#ifndef ZEVQIR_CLI_H
#define ZEVQIR_CLI_H

#include <stdint.h>
#include <stdio.h>

typedef enum {
    EXIT_OK = 0,
    EXIT_USAGE = 2,
    EXIT_IO = 3,
    EXIT_SYNTAX = 4,
    EXIT_TYPE = 5,
    EXIT_RUNTIME = 6
} ZevqirExitCode;

typedef enum {
    CLI_CMD_NONE = 0,
    CLI_CMD_VERSION,
    CLI_CMD_HELP,
    CLI_CMD_RUN,
    CLI_CMD_REPL,
    CLI_CMD_CHECK,
    CLI_CMD_TEST,
    CLI_CMD_FMT,
    CLI_CMD_LSP,
    CLI_CMD_DUMP_TOKENS,
    CLI_CMD_DUMP_AST
} CliCommand;

typedef struct {
    CliCommand cmd;
    const char *input_path;
    int dump_tokens;
    int dump_ast;
    int http_debug;
    int use_vm;
    uint64_t max_steps;
    char error[128];
} CliOptions;

int cli_parse_args(int argc, char **argv, CliOptions *out);
void cli_print_help(FILE *stream, const char *prog);
void cli_print_version(FILE *stream);

#endif /* ZEVQIR_CLI_H */
