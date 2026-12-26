#include "cli.h"
#include "diag.h"
#include "dotenv.h"
#include "eval.h"
#include "file_loader.h"
#include "fmt.h"
#include "lexer.h"
#include "lsp.h"
#include "parser.h"
#include "repl.h"
#include "vm.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fmt_from_stdin(void) {
    size_t cap = 4096, len = 0;
    char *buf = malloc(cap);
    if (!buf) return EXIT_IO;
    for (;;) {
        if (len + 1 >= cap) {
            cap *= 2;
            char *tmp = realloc(buf, cap);
            if (!tmp) { free(buf); return EXIT_IO; }
            buf = tmp;
        }
        size_t n = fread(buf + len, 1, cap - len - 1, stdin);
        len += n;
        if (n == 0) break;
    }
    buf[len] = '\0';
    Diagnostic err;
    diag_clear(&err);
    int rc = EXIT_OK;
    if (fmt_source(buf, "<stdin>", stdout, &err) != 0) {
        diag_print(stderr, &err, buf);
        rc = diag_exit_code(err.kind);
    }
    free(buf);
    return rc;
}

static int run_file(const CliOptions *opts) {
    if (opts->cmd == CLI_CMD_FMT && strcmp(opts->input_path, "-") == 0) {
        return fmt_from_stdin();
    }
    SourceBuffer buf;
    Diagnostic err;
    diag_clear(&err);
    if (file_load(opts->input_path, &buf, &err) != 0) {
        diag_print(stderr, &err, NULL);
        return diag_exit_code(err.kind);
    }

    int rc = EXIT_OK;
    if (opts->cmd == CLI_CMD_DUMP_TOKENS) {
        if (token_dump_stream(&buf, stdout, &err) != 0) {
            diag_print(stderr, &err, buf.data);
            rc = diag_exit_code(err.kind);
        }
    } else if (opts->cmd == CLI_CMD_DUMP_AST || opts->cmd == CLI_CMD_CHECK) {
        AstProgram prog;
        if (parser_parse_program(buf.data, buf.path, &prog, &err) != 0) {
            diag_print(stderr, &err, buf.data);
            rc = diag_exit_code(err.kind);
        } else {
            if (opts->cmd == CLI_CMD_DUMP_AST) ast_dump(stdout, &prog);
            else printf("[OK] %s: syntax valid (%zu top-level statements)\n", buf.path, prog.stmts.count);
            ast_program_free(&prog);
        }
    } else if (opts->cmd == CLI_CMD_FMT) {
        if (fmt_source(buf.data, buf.path, stdout, &err) != 0) {
            diag_print(stderr, &err, buf.data);
            rc = diag_exit_code(err.kind);
        }
    } else if (opts->cmd == CLI_CMD_TEST) {
        int tr = test_runner_exec(buf.data, buf.path, stdout, &err);
        if (tr < 0) {
            diag_print(stderr, &err, buf.data);
            rc = diag_exit_code(err.kind);
        } else {
            rc = (tr == 0) ? EXIT_OK : 1;
        }
    } else if (opts->cmd == CLI_CMD_RUN) {
        AstProgram prog;
        if (parser_parse_program(buf.data, buf.path, &prog, &err) != 0) {
            diag_print(stderr, &err, buf.data);
            rc = diag_exit_code(err.kind);
        } else if (opts->use_vm) {
            BcChunk chunk;
            if (bc_compile_program(&prog, &chunk, &err) != 0 || vm_exec(&chunk, &err) != 0) {
                diag_print(stderr, &err, buf.data);
                rc = diag_exit_code(err.kind);
            }
            bc_chunk_free(&chunk);
            ast_program_free(&prog);
        } else {
            EvalContext ctx;
            eval_ctx_init(&ctx, buf.path);
            ctx.http_debug = opts->http_debug;
            ctx.max_steps = opts->max_steps;
            if (eval_program(&ctx, &prog, &err) != 0) {
                diag_print(stderr, &err, buf.data);
                eval_print_stacktrace(stderr, &ctx);
                rc = diag_exit_code(err.kind);
            }
            eval_ctx_free(&ctx);
            ast_program_free(&prog);
        }
    }

    dotenv_clear();
    file_free(&buf);
    return rc;
}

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
        case CLI_CMD_REPL:
            return repl_run();
        case CLI_CMD_LSP:
            return lsp_run();
        case CLI_CMD_RUN:
        case CLI_CMD_CHECK:
        case CLI_CMD_TEST:
        case CLI_CMD_FMT:
        case CLI_CMD_DUMP_TOKENS:
        case CLI_CMD_DUMP_AST:
            return run_file(&opts);
        default:
            cli_print_help(stderr, prog);
            return EXIT_USAGE;
    }
}
