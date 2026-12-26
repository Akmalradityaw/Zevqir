#include "bc_internal.h"

#include <stdlib.h>
#include <string.h>

static BcFunc *cur_fn(BcCompiler *c) { return &c->chunk->funcs[c->func_idx]; }

static char *dup_l(const char *s) {
    size_t n = strlen(s); char *p = malloc(n + 1); if (p) memcpy(p, s, n + 1); return p;
}

static int add_local(BcCompiler *c, const char *name) {
    if (c->local_count >= 255) { diag_set(c->err, DIAG_RUNTIME, c->file, 0, 0, "too many local variables"); return -1; }
    c->locals[c->local_count].name = dup_l(name);
    c->locals[c->local_count].depth = c->scope_depth;
    c->locals[c->local_count].is_captured = 0;
    return c->local_count++;
}

static void begin_scope(BcCompiler *c) { c->scope_depth++; }

static void end_scope(BcCompiler *c, int ln) {
    c->scope_depth--;
    while (c->local_count > 0 && c->locals[c->local_count - 1].depth > c->scope_depth) {
        c->local_count--;
        bc_emit_u8(cur_fn(c), c->locals[c->local_count].is_captured ? OP_CLOSE_UPVAL : OP_POP, ln, c->file_idx);
        free(c->locals[c->local_count].name);
    }
}

static int alloc_func(BcChunk *ch, const char *name, uint8_t arity, size_t *out_idx) {
    if (ch->func_len >= ch->func_cap) {
        size_t nc = ch->func_cap ? ch->func_cap * 2 : 8;
        BcFunc *tmp = realloc(ch->funcs, nc * sizeof(*tmp));
        if (!tmp) return -1;
        ch->funcs = tmp; ch->func_cap = nc;
    }
    size_t idx = ch->func_len++;
    memset(&ch->funcs[idx], 0, sizeof(BcFunc));
    ch->funcs[idx].name = dup_l(name ? name : "<anon>");
    ch->funcs[idx].arity = arity;
    *out_idx = idx;
    return 0;
}

static void free_compiler_locals(BcCompiler *c) {
    for (int i = 0; i < c->local_count; i++) free(c->locals[i].name);
}

int bc_comp_func(BcCompiler *enc, const AstNode *decl, int is_expr, size_t *out_func_idx) {
    (void)is_expr;
    size_t fidx = 0;
    if (alloc_func(enc->chunk, decl->as.fn_decl.name, (uint8_t)decl->as.fn_decl.pcount, &fidx) != 0) return -1;
    BcCompiler sub;
    memset(&sub, 0, sizeof(sub));
    sub.enclosing = enc;
    sub.chunk = enc->chunk;
    sub.func_idx = fidx;
    sub.file_idx = enc->file_idx;
    sub.err = enc->err;
    sub.file = enc->file;
    begin_scope(&sub);
    for (size_t i = 0; i < decl->as.fn_decl.pcount; i++) add_local(&sub, decl->as.fn_decl.params[i].name);
    if (decl->as.fn_decl.body) {
        const AstList *bl = &decl->as.fn_decl.body->as.block;
        for (size_t i = 0; i < bl->count; i++) {
            if (bc_comp_stmt(&sub, bl->items[i]) != 0) { free_compiler_locals(&sub); return -1; }
        }
    }
    bc_emit_u8(&enc->chunk->funcs[fidx], OP_NULL, decl->line, enc->file_idx);
    bc_emit_u8(&enc->chunk->funcs[fidx], OP_RETURN, decl->line, enc->file_idx);
    if (sub.upval_count > 0) {
        BcFunc *nf = &enc->chunk->funcs[fidx];
        nf->upval_count = (uint8_t)sub.upval_count;
        nf->upvals = malloc((size_t)sub.upval_count * sizeof(BcUpvalDesc));
        memcpy(nf->upvals, sub.upvals, (size_t)sub.upval_count * sizeof(BcUpvalDesc));
    }
    free_compiler_locals(&sub);
    *out_func_idx = fidx;
    return 0;
}

static size_t emit_jump(BcCompiler *c, uint8_t op, int ln) {
    bc_emit_u8(cur_fn(c), op, ln, c->file_idx);
    size_t pos = cur_fn(c)->code_len;
    bc_emit_u16(cur_fn(c), 0, ln, c->file_idx);
    return pos;
}

static void emit_loop(BcCompiler *c, size_t start, int ln) {
    bc_emit_u8(cur_fn(c), OP_LOOP, ln, c->file_idx);
    size_t off = cur_fn(c)->code_len - start + 2;
    bc_emit_u16(cur_fn(c), (uint16_t)off, ln, c->file_idx);
}

static int comp_block_list(BcCompiler *c, const AstList *l, int ln) {
    begin_scope(c);
    for (size_t i = 0; i < l->count; i++) {
        if (bc_comp_stmt(c, l->items[i]) != 0) return -1;
    }
    end_scope(c, ln);
    return 0;
}

static void patch_loop_exits(BcCompiler *c, BcLoopCtx *lp, size_t end_ip) {
    for (int i = 0; i < lp->break_cnt; i++) {
        bc_patch_u16(cur_fn(c), lp->breaks[i], (uint16_t)(end_ip - lp->breaks[i] - 2));
    }
}

int bc_comp_stmt(BcCompiler *c, const AstNode *n) {
    if (!n) return 0;
    int ln = n->line;
    switch (n->kind) {
        case AST_VAR_DECL: {
            if (bc_comp_expr(c, n->as.var_decl.init) != 0) return -1;
            if (c->scope_depth > 0) {
                return add_local(c, n->as.var_decl.name) < 0 ? -1 : 0;
            }
            int idx = bc_add_const(c->chunk, value_string_cstr(n->as.var_decl.name));
            bc_emit_u8(cur_fn(c), OP_DEF_GLOBAL, ln, c->file_idx);
            return bc_emit_u16(cur_fn(c), (uint16_t)idx, ln, c->file_idx);
        }
        case AST_EXPR_STMT:
            if (bc_comp_expr(c, n->as.expr_stmt) != 0) return -1;
            return bc_emit_u8(cur_fn(c), OP_POP, ln, c->file_idx);
        case AST_BLOCK:
            return comp_block_list(c, &n->as.block, ln);
        case AST_IF: {
            if (bc_comp_expr(c, n->as.if_s.cond) != 0) return -1;
            size_t pe = emit_jump(c, OP_JUMP_IF_FALSE, ln);
            bc_emit_u8(cur_fn(c), OP_POP, ln, c->file_idx);
            if (bc_comp_stmt(c, n->as.if_s.then_b) != 0) return -1;
            size_t px = emit_jump(c, OP_JUMP, ln);
            bc_patch_u16(cur_fn(c), pe, (uint16_t)(cur_fn(c)->code_len - pe - 2));
            bc_emit_u8(cur_fn(c), OP_POP, ln, c->file_idx);
            if (n->as.if_s.else_b && bc_comp_stmt(c, n->as.if_s.else_b) != 0) return -1;
            bc_patch_u16(cur_fn(c), px, (uint16_t)(cur_fn(c)->code_len - px - 2));
            return 0;
        }
        case AST_WHILE: {
            BcLoopCtx *lp = &c->loops[c->loop_depth++];
            memset(lp, 0, sizeof(*lp));
            lp->loop_start = cur_fn(c)->code_len;
            lp->scope_depth = c->scope_depth;
            if (bc_comp_expr(c, n->as.loop.cond) != 0) return -1;
            size_t exit_j = emit_jump(c, OP_JUMP_IF_FALSE, ln);
            bc_emit_u8(cur_fn(c), OP_POP, ln, c->file_idx);
            if (bc_comp_stmt(c, n->as.loop.body) != 0) return -1;
            for (int i = 0; i < lp->cont_cnt; i++) {
                size_t p = lp->conts[i];
                cur_fn(c)->code[p - 1] = OP_LOOP;
                bc_patch_u16(cur_fn(c), p, (uint16_t)(p - lp->loop_start + 2));
            }
            emit_loop(c, lp->loop_start, ln);
            bc_patch_u16(cur_fn(c), exit_j, (uint16_t)(cur_fn(c)->code_len - exit_j - 2));
            bc_emit_u8(cur_fn(c), OP_POP, ln, c->file_idx);
            patch_loop_exits(c, lp, cur_fn(c)->code_len);
            c->loop_depth--;
            return 0;
        }
        case AST_DO_WHILE: {
            BcLoopCtx *lp = &c->loops[c->loop_depth++];
            memset(lp, 0, sizeof(*lp));
            lp->loop_start = cur_fn(c)->code_len;
            lp->scope_depth = c->scope_depth;
            if (bc_comp_stmt(c, n->as.loop.body) != 0) return -1;
            size_t cond_ip = cur_fn(c)->code_len;
            for (int i = 0; i < lp->cont_cnt; i++) {
                size_t p = lp->conts[i];
                bc_patch_u16(cur_fn(c), p, (uint16_t)(cond_ip - p - 2));
            }
            if (bc_comp_expr(c, n->as.loop.cond) != 0) return -1;
            size_t exit_j = emit_jump(c, OP_JUMP_IF_FALSE, ln);
            bc_emit_u8(cur_fn(c), OP_POP, ln, c->file_idx);
            emit_loop(c, lp->loop_start, ln);
            bc_patch_u16(cur_fn(c), exit_j, (uint16_t)(cur_fn(c)->code_len - exit_j - 2));
            bc_emit_u8(cur_fn(c), OP_POP, ln, c->file_idx);
            patch_loop_exits(c, lp, cur_fn(c)->code_len);
            c->loop_depth--;
            return 0;
        }
        case AST_FOR: {
            begin_scope(c);
            if (n->as.for_s.init && bc_comp_stmt(c, n->as.for_s.init) != 0) return -1;
            BcLoopCtx *lp = &c->loops[c->loop_depth++];
            memset(lp, 0, sizeof(*lp));
            lp->loop_start = cur_fn(c)->code_len;
            lp->scope_depth = c->scope_depth;
            size_t exit_j = 0; int has_cond = (n->as.for_s.cond != NULL);
            if (has_cond) {
                if (bc_comp_expr(c, n->as.for_s.cond) != 0) return -1;
                exit_j = emit_jump(c, OP_JUMP_IF_FALSE, ln);
                bc_emit_u8(cur_fn(c), OP_POP, ln, c->file_idx);
            }
            if (bc_comp_stmt(c, n->as.for_s.body) != 0) return -1;
            size_t upd_ip = cur_fn(c)->code_len;
            for (int i = 0; i < lp->cont_cnt; i++) {
                size_t p = lp->conts[i];
                bc_patch_u16(cur_fn(c), p, (uint16_t)(upd_ip - p - 2));
            }
            if (n->as.for_s.update) {
                if (bc_comp_expr(c, n->as.for_s.update) != 0) return -1;
                bc_emit_u8(cur_fn(c), OP_POP, ln, c->file_idx);
            }
            emit_loop(c, lp->loop_start, ln);
            if (has_cond) {
                bc_patch_u16(cur_fn(c), exit_j, (uint16_t)(cur_fn(c)->code_len - exit_j - 2));
                bc_emit_u8(cur_fn(c), OP_POP, ln, c->file_idx);
            }
            patch_loop_exits(c, lp, cur_fn(c)->code_len);
            c->loop_depth--;
            end_scope(c, ln);
            return 0;
        }
        case AST_SWITCH: {
            begin_scope(c);
            if (bc_comp_expr(c, n->as.switch_s.expr) != 0) return -1;
            int tmp_loc = add_local(c, "__sw");
            size_t exits[64]; int ec = 0;
            for (size_t i = 0; i < n->as.switch_s.case_count; i++) {
                bc_emit_u8(cur_fn(c), OP_GET_LOCAL, ln, c->file_idx);
                bc_emit_u8(cur_fn(c), (uint8_t)tmp_loc, ln, c->file_idx);
                if (bc_comp_expr(c, n->as.switch_s.cases[i].value) != 0) return -1;
                bc_emit_u8(cur_fn(c), OP_EQ, ln, c->file_idx);
                size_t skip = emit_jump(c, OP_JUMP_IF_FALSE, ln);
                bc_emit_u8(cur_fn(c), OP_POP, ln, c->file_idx);
                const AstList *cb = &n->as.switch_s.cases[i].body;
                for (size_t j = 0; j < cb->count; j++) {
                    if (cb->items[j]->kind == AST_BREAK) break;
                    if (bc_comp_stmt(c, cb->items[j]) != 0) return -1;
                }
                if (ec < 64) exits[ec++] = emit_jump(c, OP_JUMP, ln);
                bc_patch_u16(cur_fn(c), skip, (uint16_t)(cur_fn(c)->code_len - skip - 2));
                bc_emit_u8(cur_fn(c), OP_POP, ln, c->file_idx);
            }
            if (n->as.switch_s.has_def) {
                for (size_t j = 0; j < n->as.switch_s.def_body.count; j++) {
                    if (n->as.switch_s.def_body.items[j]->kind == AST_BREAK) break;
                    if (bc_comp_stmt(c, n->as.switch_s.def_body.items[j]) != 0) return -1;
                }
            }
            for (int i = 0; i < ec; i++) bc_patch_u16(cur_fn(c), exits[i], (uint16_t)(cur_fn(c)->code_len - exits[i] - 2));
            end_scope(c, ln);
            return 0;
        }
        case AST_BREAK: {
            if (c->loop_depth <= 0) return 0;
            BcLoopCtx *lp = &c->loops[c->loop_depth - 1];
            lp->breaks[lp->break_cnt++] = emit_jump(c, OP_JUMP, ln);
            return 0;
        }
        case AST_CONTINUE: {
            if (c->loop_depth <= 0) return 0;
            BcLoopCtx *lp = &c->loops[c->loop_depth - 1];
            lp->conts[lp->cont_cnt++] = emit_jump(c, OP_JUMP, ln);
            return 0;
        }
        case AST_RETURN:
            if (n->as.ret_expr) { if (bc_comp_expr(c, n->as.ret_expr) != 0) return -1; }
            else bc_emit_u8(cur_fn(c), OP_NULL, ln, c->file_idx);
            if (!c->in_finally && c->finally_depth > 0) {
                int saved = c->in_finally;
                c->in_finally = 1;
                for (int fi = c->finally_depth - 1; fi >= 0; fi--) {
                    if (bc_comp_stmt(c, c->finally_stack[fi]) != 0) { c->in_finally = saved; return -1; }
                }
                c->in_finally = saved;
            }
            return bc_emit_u8(cur_fn(c), OP_RETURN, ln, c->file_idx);
        case AST_THROW:
            if (bc_comp_expr(c, n->as.throw_expr) != 0) return -1;
            return bc_emit_u8(cur_fn(c), OP_THROW, ln, c->file_idx);
        case AST_TRY: {
            const AstNode *fin = n->as.try_s.finally_b;
            int pushed_fin = 0;
            if (fin && c->finally_depth < 16) {
                c->finally_stack[c->finally_depth++] = fin;
                pushed_fin = 1;
            }
            size_t catch_j = emit_jump(c, OP_TRY_PUSH, ln);
            if (bc_comp_stmt(c, n->as.try_s.try_b) != 0) { if (pushed_fin) c->finally_depth--; return -1; }
            bc_emit_u8(cur_fn(c), OP_TRY_POP, ln, c->file_idx);
            size_t done_j = emit_jump(c, OP_JUMP, ln);
            bc_patch_u16(cur_fn(c), catch_j, (uint16_t)(cur_fn(c)->code_len - catch_j - 2));
            if (n->as.try_s.catch_b) {
                size_t rethrow_j = 0;
                if (fin) rethrow_j = emit_jump(c, OP_TRY_PUSH, ln);
                begin_scope(c);
                if (n->as.try_s.catch_var) add_local(c, n->as.try_s.catch_var);
                else bc_emit_u8(cur_fn(c), OP_POP, ln, c->file_idx);
                const AstList *bl = &n->as.try_s.catch_b->as.block;
                for (size_t i = 0; i < bl->count; i++) {
                    if (bc_comp_stmt(c, bl->items[i]) != 0) { if (pushed_fin) c->finally_depth--; return -1; }
                }
                end_scope(c, ln);
                if (fin) {
                    bc_emit_u8(cur_fn(c), OP_TRY_POP, ln, c->file_idx);
                    size_t catch_ok = emit_jump(c, OP_JUMP, ln);
                    bc_patch_u16(cur_fn(c), rethrow_j, (uint16_t)(cur_fn(c)->code_len - rethrow_j - 2));
                    if (pushed_fin) { c->finally_depth--; pushed_fin = 0; }
                    if (bc_comp_stmt(c, fin) != 0) return -1;
                    bc_emit_u8(cur_fn(c), OP_THROW, ln, c->file_idx);
                    bc_patch_u16(cur_fn(c), catch_ok, (uint16_t)(cur_fn(c)->code_len - catch_ok - 2));
                    if (c->finally_depth < 16) { c->finally_stack[c->finally_depth++] = fin; pushed_fin = 1; }
                }
                bc_patch_u16(cur_fn(c), done_j, (uint16_t)(cur_fn(c)->code_len - done_j - 2));
                if (pushed_fin) c->finally_depth--;
                if (fin && bc_comp_stmt(c, fin) != 0) return -1;
            } else {
                /* No catch block: run finally then rethrow exception */
                if (pushed_fin) { c->finally_depth--; pushed_fin = 0; }
                if (fin && bc_comp_stmt(c, fin) != 0) return -1;
                bc_emit_u8(cur_fn(c), OP_THROW, ln, c->file_idx);
                bc_patch_u16(cur_fn(c), done_j, (uint16_t)(cur_fn(c)->code_len - done_j - 2));
                if (fin && bc_comp_stmt(c, fin) != 0) return -1;
            }
            return 0;
        }
        case AST_FN_DECL: {
            size_t fidx = 0;
            if (bc_comp_func(c, n, 0, &fidx) != 0) return -1;
            bc_emit_u8(cur_fn(c), OP_CLOSURE, ln, c->file_idx);
            bc_emit_u16(cur_fn(c), (uint16_t)fidx, ln, c->file_idx);
            int nidx = bc_add_const(c->chunk, value_string_cstr(n->as.fn_decl.name));
            bc_emit_u8(cur_fn(c), OP_DEF_GLOBAL, ln, c->file_idx);
            return bc_emit_u16(cur_fn(c), (uint16_t)nidx, ln, c->file_idx);
        }
        default:
            diag_set(c->err, DIAG_RUNTIME, c->file, ln, n->col, "statement not supported in .zbc VM");
            return -1;
    }
}

int bc_compile_program_file(const AstProgram *prog, const char *file, BcChunk *out, Diagnostic *err) {
    memset(out, 0, sizeof(*out));
    int fidx = bc_add_file(out, file ? file : "<input>");
    size_t main_idx = 0;
    if (alloc_func(out, "<main>", 0, &main_idx) != 0) return -1;
    BcCompiler c;
    memset(&c, 0, sizeof(c));
    c.chunk = out; c.func_idx = main_idx; c.file_idx = (uint16_t)fidx; c.err = err; c.file = file ? file : "<input>";
    for (size_t i = 0; i < prog->stmts.count; i++) {
        if (bc_comp_stmt(&c, prog->stmts.items[i]) != 0) { free_compiler_locals(&c); bc_chunk_free(out); return -1; }
    }
    bc_emit_u8(&out->funcs[0], OP_HALT, 0, (uint16_t)fidx);
    out->code = out->funcs[0].code; out->code_len = out->funcs[0].code_len;
    free_compiler_locals(&c);
    return 0;
}

int bc_compile_program(const AstProgram *prog, BcChunk *out, Diagnostic *err) {
    return bc_compile_program_file(prog, "<input>", out, err);
}
