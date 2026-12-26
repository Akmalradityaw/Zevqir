#include "repl.h"
#include "closure.h"
#include "eval.h"
#include "parser.h"
#include "version.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *read_line_dyn(void) {
    size_t cap = 128, len = 0;
    char *buf = malloc(cap);
    if (!buf) return NULL;
    for (;;) {
        int ch = fgetc(stdin);
        if (ch == EOF) {
            if (len == 0) { free(buf); return NULL; }
            break;
        }
        if (ch == '\n') break;
        if (len + 2 > cap) {
            cap *= 2;
            char *tmp = realloc(buf, cap);
            if (!tmp) { free(buf); return NULL; }
            buf = tmp;
        }
        buf[len++] = (char)ch;
    }
    if (len > 0 && buf[len - 1] == '\r') len--;
    buf[len] = '\0';
    return buf;
}

static int brace_delta(const char *s) {
    int depth = 0, in_str = 0;
    for (size_t i = 0; s[i] != '\0'; i++) {
        if (s[i] == '\\' && in_str && s[i + 1] != '\0') { i++; continue; }
        if (s[i] == '"') { in_str = !in_str; continue; }
        if (!in_str) {
            if (s[i] == '{') depth++;
            else if (s[i] == '}') depth--;
        }
    }
    return depth;
}

static int handle_cmd(EvalContext *ctx, const char *cmd, int *quit) {
    if (strcmp(cmd, ".help") == 0) {
        puts("REPL commands:");
        puts("  .help         Show this help message");
        puts("  .vars         List defined variables");
        puts("  .type <name>  Show variable type");
        puts("  .clear        Clear session variables");
        puts("  .exit         Exit the REPL");
        return 1;
    }
    if (strcmp(cmd, ".exit") == 0) { *quit = 1; return 1; }
    if (strcmp(cmd, ".clear") == 0) {
        env_clear(&ctx->root_env);
        puts("[OK] session cleared");
        return 1;
    }
    if (strcmp(cmd, ".vars") == 0) {
        if (ctx->root_env.count == 0) {
            puts("(no variables)");
            return 1;
        }
        for (size_t i = 0; i < ctx->root_env.count; i++) {
            const EnvEntry *e = &ctx->root_env.items[i];
            char *vs = value_to_cstr(e->cell ? &e->cell->val : &e->val);
            printf("%s : %s = %s\n", e->name, type_name(e->declared_type), vs ? vs : "");
            free(vs);
        }
        return 1;
    }
    if (strncmp(cmd, ".type ", 6) == 0) {
        const char *name = cmd + 6;
        while (*name && isspace((unsigned char)*name)) name++;
        EnvEntry *e = env_lookup(&ctx->root_env, name);
        if (!e) printf("[ERR] undefined variable '%s'\n", name);
        else printf("%s : %s\n", e->name, type_name(e->declared_type));
        return 1;
    }
    return 0;
}

static void eval_repl_input(EvalContext *ctx, const char *src) {
    size_t len = strlen(src);
    while (len > 0 && isspace((unsigned char)src[len - 1])) len--;
    if (len == 0) return;

    char *wrapped = malloc(len + 2);
    if (!wrapped) return;
    memcpy(wrapped, src, len);
    if (wrapped[len - 1] != ';' && wrapped[len - 1] != '}') {
        wrapped[len++] = ';';
    }
    wrapped[len] = '\0';

    AstProgram prog;
    Diagnostic err;
    diag_clear(&err);
    if (parser_parse_program(wrapped, "<repl>", &prog, &err) != 0) {
        diag_print(stderr, &err, wrapped);
        free(wrapped);
        return;
    }
    if (prog.stmts.count == 1 && prog.stmts.items[0]->kind == AST_EXPR_STMT) {
        ZValue val = value_null();
        if (eval_expr(ctx, prog.stmts.items[0]->as.expr_stmt, &val, &err) != 0) {
            diag_print(stderr, &err, wrapped);
            eval_print_stacktrace(stderr, ctx);
        } else if (val.kind != TYPE_VOID) {
            char *s = value_to_cstr(&val);
            if (s) { puts(s); free(s); }
        }
        value_free(&val);
    } else {
        if (eval_program(ctx, &prog, &err) != 0) {
            diag_print(stderr, &err, wrapped);
            eval_print_stacktrace(stderr, ctx);
        }
    }
    ctx->ctrl = CTRL_NONE;
    value_free(&ctx->pending_err);
    ast_program_free(&prog);
    free(wrapped);
}

int repl_run(void) {
    EvalContext ctx;
    eval_ctx_init(&ctx, "<repl>");
    printf("%s v%s REPL (type .help for commands, .exit to quit)\n", ZEVQIR_NAME, ZEVQIR_VERSION);
    fflush(stdout);

    char *accum = NULL;
    size_t acc_len = 0;
    int depth = 0;
    int quit = 0;

    while (!quit) {
        fputs(depth > 0 ? "...> " : "zvk> ", stdout);
        fflush(stdout);
        char *line = read_line_dyn();
        if (!line) break;

        if (depth == 0) {
            const char *t = line;
            while (*t && isspace((unsigned char)*t)) t++;
            if (*t == '\0') { free(line); continue; }
            if (*t == '.' && handle_cmd(&ctx, t, &quit)) { free(line); continue; }
        }

        size_t ln = strlen(line);
        char *tmp = realloc(accum, acc_len + ln + 2);
        if (!tmp) { free(line); break; }
        accum = tmp;
        memcpy(accum + acc_len, line, ln);
        acc_len += ln;
        accum[acc_len++] = '\n';
        accum[acc_len] = '\0';
        depth += brace_delta(line);
        free(line);

        if (depth <= 0) {
            depth = 0;
            eval_repl_input(&ctx, accum);
            free(accum);
            accum = NULL;
            acc_len = 0;
        }
    }
    free(accum);
    eval_ctx_free(&ctx);
    return 0;
}
