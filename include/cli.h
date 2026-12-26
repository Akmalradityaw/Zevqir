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
    CLI_CMD_COMPILE,
    CLI_CMD_LSP,
    CLI_CMD_INIT,
    CLI_CMD_ADD,
    CLI_CMD_INSTALL,
    CLI_CMD_PKG_LIST,
    CLI_CMD_DOC,
    CLI_CMD_DUMP_TOKENS,
    CLI_CMD_DUMP_AST
} CliCommand;

typedef struct {
    CliCommand cmd;
    const char *input_path;
    const char *output_path;
    const char *pkg_name;
    const char *pkg_path;
    int dump_tokens;
    int dump_ast;
    int http_debug;
    int use_vm;
    int json_output;
    int deny_warnings;
    uint64_t max_steps;
    char error[128];
} CliOptions;

int cli_parse_args(int argc, char **argv, CliOptions *out);
int cli_dispatch_subcmd(int argc, char **argv, CliOptions *out, int *handled);
void cli_print_help(FILE *stream, const char *prog);
void cli_print_version(FILE *stream);

#endif /* ZEVQIR_CLI_H */
