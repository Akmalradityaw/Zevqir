#include "fmt.h"
#include "eval.h"
#include "lexer.h"
#include "parser.h"

#include <stdlib.h>
#include <string.h>

static void print_indent(FILE *out, int level) {
    for (int i = 0; i < level; i++) fputs("  ", out);
}

int fmt_source(const char *src, const char *file, FILE *out, Diagnostic *err) {
    Lexer lx;
    lexer_init(&lx, src ? src : "");
    int indent = 0, at_bol = 1;
    Token prev = {0};
    for (;;) {
        Token t = lexer_next(&lx);
        if (t.type == TOKEN_ERROR) {
            diag_set(err, DIAG_SYNTAX, file, t.line, t.col, "%.*s", (int)t.length, t.start);
            return -1;
        }
        if (t.type == TOKEN_EOF) break;
        if (t.type == TOKEN_RBRACE) {
            if (!at_bol) fputc('\n', out);
            if (indent > 0) indent--;
            print_indent(out, indent);
            fputs("}\n", out);
            at_bol = 1;
            prev = t;
            continue;
        }
        if (at_bol) {
            print_indent(out, indent);
            at_bol = 0;
        } else if (prev.type != TOKEN_LPAREN && prev.type != TOKEN_LBRACKET &&
                   prev.type != TOKEN_DOT && t.type != TOKEN_SEMI &&
                   t.type != TOKEN_COMMA && t.type != TOKEN_RPAREN &&
                   t.type != TOKEN_RBRACKET && t.type != TOKEN_COLON &&
                   t.type != TOKEN_DOT && t.type != TOKEN_LPAREN) {
            fputc(' ', out);
        }
        fprintf(out, "%.*s", (int)t.length, t.start);
        if (t.type == TOKEN_LBRACE) {
            indent++;
            fputc('\n', out);
            at_bol = 1;
        } else if (t.type == TOKEN_SEMI) {
            fputc('\n', out);
            at_bol = 1;
        }
        prev = t;
    }
    if (!at_bol) fputc('\n', out);
    return 0;
}

int test_runner_exec(const char *src, const char *file, FILE *out, Diagnostic *err) {
    AstProgram prog;
    if (parser_parse_program(src, file, &prog, err) != 0) return -1;
    EvalContext ctx;
    eval_ctx_init(&ctx, file);
    if (eval_program(&ctx, &prog, err) != 0) {
        eval_ctx_free(&ctx);
        ast_program_free(&prog);
        return -1;
    }
    int passed = 0, failed = 0, found = 0;
    for (size_t i = 0; i < ctx.funcs.count; i++) {
        const char *name = ctx.funcs.items[i].name;
        if (strncmp(name, "test_", 5) != 0) continue;
        found++;
        ZValue res = value_null();
        Diagnostic terr;
        diag_clear(&terr);
        int rc = eval_call_fn(&ctx, ctx.funcs.items[i].decl, NULL, NULL, 0, &res, &terr, 0, 0);
        value_free(&res);
        ctx.ctrl = CTRL_NONE;
        value_free(&ctx.pending_err);
        if (rc == 0) {
            passed++;
            fprintf(out, "[OK]   %s\n", name);
        } else {
            failed++;
            fprintf(out, "[ERR]  %s: %s\n", name, terr.message);
        }
    }
    eval_ctx_free(&ctx);
    ast_program_free(&prog);
    if (found == 0) {
        fprintf(out, "[WARN] no test_* functions found\n");
        return 0;
    }
    fprintf(out, "Summary: %d passed, %d failed\n", passed, failed);
    return failed > 0 ? 1 : 0;
}
