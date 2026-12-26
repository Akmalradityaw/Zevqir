#include "lint.h"
#include "json.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char *name;
    int line;
    int col;
    int used;
    int is_fn;
} SymTrack;

typedef struct {
    SymTrack *syms;
    size_t count;
    size_t cap;
    LintList *out;
    const char *file;
} LintCtx;

static void add_lint(LintCtx *ctx, const char *code, int line, int col, const char *fmt, ...) {
    LintList *l = ctx->out;
    if (l->count >= l->cap) {
        size_t nc = l->cap ? l->cap * 2 : 16;
        LintItem *tmp = realloc(l->items, nc * sizeof(*tmp));
        if (!tmp) return;
        l->items = tmp; l->cap = nc;
    }
    LintItem *it = &l->items[l->count++];
    it->code = code; it->file = ctx->file ? ctx->file : "<input>";
    it->line = line; it->col = col;
    va_list ap; va_start(ap, fmt);
    vsnprintf(it->message, sizeof(it->message), fmt, ap);
    va_end(ap);
}

static void track_sym(LintCtx *ctx, const char *name, int line, int col, int is_fn) {
    if (!name || name[0] == '_') return;
    if (ctx->count >= ctx->cap) {
        size_t nc = ctx->cap ? ctx->cap * 2 : 16;
        SymTrack *tmp = realloc(ctx->syms, nc * sizeof(*tmp));
        if (!tmp) return;
        ctx->syms = tmp; ctx->cap = nc;
    }
    size_t n = strlen(name);
    char *copy = malloc(n + 1);
    if (!copy) return;
    memcpy(copy, name, n + 1);
    ctx->syms[ctx->count].name = copy;
    ctx->syms[ctx->count].line = line;
    ctx->syms[ctx->count].col = col;
    ctx->syms[ctx->count].used = 0;
    ctx->syms[ctx->count].is_fn = is_fn;
    ctx->count++;
}

static void mark_used(LintCtx *ctx, const char *name) {
    if (!name) return;
    for (size_t i = ctx->count; i > 0; i--) {
        if (strcmp(ctx->syms[i - 1].name, name) == 0) {
            ctx->syms[i - 1].used = 1;
            return;
        }
    }
}

static void scan_node(LintCtx *ctx, const AstNode *n) {
    if (!n) return;
    switch (n->kind) {
        case AST_IDENT: mark_used(ctx, n->as.str_val); break;
        case AST_UNARY: scan_node(ctx, n->as.unary.right); break;
        case AST_BINARY: scan_node(ctx, n->as.binary.left); scan_node(ctx, n->as.binary.right); break;
        case AST_TERNARY: scan_node(ctx, n->as.ternary.cond); scan_node(ctx, n->as.ternary.then_e); scan_node(ctx, n->as.ternary.else_e); break;
        case AST_CAST: scan_node(ctx, n->as.cast.expr); break;
        case AST_ASSIGN: scan_node(ctx, n->as.assign.target); scan_node(ctx, n->as.assign.value); break;
        case AST_CALL:
            scan_node(ctx, n->as.call.callee);
            for (size_t i = 0; i < n->as.call.args.count; i++) scan_node(ctx, n->as.call.args.items[i]);
            break;
        case AST_ARRAY:
            for (size_t i = 0; i < n->as.array_items.count; i++) scan_node(ctx, n->as.array_items.items[i]);
            break;
        case AST_MAP:
            for (size_t i = 0; i < n->as.map_items.count; i++) scan_node(ctx, n->as.map_items.items[i].val);
            break;
        case AST_INDEX: scan_node(ctx, n->as.index.object); scan_node(ctx, n->as.index.index); break;
        case AST_MEMBER: scan_node(ctx, n->as.member.object); break;
        case AST_STRUCT_LIT:
            for (size_t i = 0; i < n->as.struct_lit.count; i++) scan_node(ctx, n->as.struct_lit.fields[i].val);
            break;
        case AST_VAR_DECL:
            scan_node(ctx, n->as.var_decl.init);
            track_sym(ctx, n->as.var_decl.name, n->line, n->col, 0);
            break;
        case AST_EXPR_STMT: scan_node(ctx, n->as.expr_stmt); break;
        case AST_BLOCK: {
            int term = 0;
            for (size_t i = 0; i < n->as.block.count; i++) {
                const AstNode *s = n->as.block.items[i];
                if (term) { add_lint(ctx, "LINT_UNREACHABLE", s->line, s->col, "unreachable code"); break; }
                scan_node(ctx, s);
                if (s->kind == AST_RETURN || s->kind == AST_BREAK || s->kind == AST_CONTINUE || s->kind == AST_THROW) term = 1;
            }
            break;
        }
        case AST_IF:
            scan_node(ctx, n->as.if_s.cond); scan_node(ctx, n->as.if_s.then_b); scan_node(ctx, n->as.if_s.else_b);
            break;
        case AST_SWITCH:
            scan_node(ctx, n->as.switch_s.expr);
            for (size_t i = 0; i < n->as.switch_s.case_count; i++) {
                scan_node(ctx, n->as.switch_s.cases[i].value);
                for (size_t j = 0; j < n->as.switch_s.cases[i].body.count; j++) scan_node(ctx, n->as.switch_s.cases[i].body.items[j]);
            }
            for (size_t j = 0; j < n->as.switch_s.def_body.count; j++) scan_node(ctx, n->as.switch_s.def_body.items[j]);
            break;
        case AST_WHILE: case AST_DO_WHILE:
            scan_node(ctx, n->as.loop.cond); scan_node(ctx, n->as.loop.body);
            break;
        case AST_FOR:
            scan_node(ctx, n->as.for_s.init); scan_node(ctx, n->as.for_s.cond);
            scan_node(ctx, n->as.for_s.update); scan_node(ctx, n->as.for_s.body);
            break;
        case AST_RETURN: scan_node(ctx, n->as.ret_expr); break;
        case AST_THROW: scan_node(ctx, n->as.throw_expr); break;
        case AST_TRY:
            scan_node(ctx, n->as.try_s.try_b); scan_node(ctx, n->as.try_s.catch_b); scan_node(ctx, n->as.try_s.finally_b);
            break;
        case AST_FN_DECL:
            if (n->as.fn_decl.name && strcmp(n->as.fn_decl.name, "main") != 0 &&
                strncmp(n->as.fn_decl.name, "test_", 5) != 0) {
                track_sym(ctx, n->as.fn_decl.name, n->line, n->col, 1);
            }
            scan_node(ctx, n->as.fn_decl.body);
            break;
        case AST_FN_EXPR:
            scan_node(ctx, n->as.fn_decl.body);
            break;
        default: break;
    }
}

void lint_list_free(LintList *list) {
    if (!list) return;
    free(list->items);
    memset(list, 0, sizeof(*list));
}

void lint_program(const AstProgram *prog, const char *file, LintList *out) {
    memset(out, 0, sizeof(*out));
    if (!prog) return;
    LintCtx ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.out = out; ctx.file = file ? file : "<input>";
    for (size_t i = 0; i < prog->stmts.count; i++) scan_node(&ctx, prog->stmts.items[i]);
    for (size_t i = 0; i < ctx.count; i++) {
        if (!ctx.syms[i].used && !ctx.syms[i].is_fn) {
            add_lint(&ctx, "LINT_UNUSED_VAR", ctx.syms[i].line, ctx.syms[i].col,
                     "unused variable '%s'", ctx.syms[i].name);
        }
        free(ctx.syms[i].name);
    }
    free(ctx.syms);
}

void lint_print_text(FILE *stream, const LintList *list) {
    if (!stream || !list) return;
    for (size_t i = 0; i < list->count; i++) {
        const LintItem *it = &list->items[i];
        fprintf(stream, "[WARN] %s:%d:%d: [%s] %s\n", it->file, it->line, it->col, it->code, it->message);
    }
}

void lint_print_json(FILE *stream, const LintList *list) {
    if (!stream || !list) return;
    fputc('[', stream);
    for (size_t i = 0; i < list->count; i++) {
        const LintItem *it = &list->items[i];
        char *fesc = NULL, *mesc = NULL;
        json_escape_str(it->file, strlen(it->file), &fesc, NULL);
        json_escape_str(it->message, strlen(it->message), &mesc, NULL);
        if (i > 0) fputc(',', stream);
        fprintf(stream, "{\"severity\":\"warning\",\"code\":\"%s\",\"file\":%s,\"line\":%d,\"col\":%d,\"message\":%s}",
                it->code, fesc ? fesc : "\"\"", it->line, it->col, mesc ? mesc : "\"\"");
        free(fesc); free(mesc);
    }
    fputs("]\n", stream);
}
