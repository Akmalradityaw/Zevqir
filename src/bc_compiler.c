#include "bc_internal.h"

#include <stdlib.h>
#include <string.h>

static BcFunc *cur_fn(BcCompiler *c) { return &c->chunk->funcs[c->func_idx]; }

static int resolve_local(BcCompiler *c, const char *name) {
    for (int i = c->local_count - 1; i >= 0; i--) {
        if (strcmp(c->locals[i].name, name) == 0) return i;
    }
    return -1;
}

static int add_upvalue(BcCompiler *c, uint8_t idx, uint8_t is_local) {
    for (int i = 0; i < c->upval_count; i++) {
        if (c->upvals[i].index == idx && c->upvals[i].is_local == is_local) return i;
    }
    if (c->upval_count >= 255) {
        diag_set(c->err, DIAG_RUNTIME, c->file, 0, 0, "too many closure upvalues"); return -1;
    }
    c->upvals[c->upval_count].is_local = is_local;
    c->upvals[c->upval_count].index = idx;
    return c->upval_count++;
}

static int resolve_upvalue(BcCompiler *c, const char *name) {
    if (!c->enclosing) return -1;
    int loc = resolve_local(c->enclosing, name);
    if (loc >= 0) {
        c->enclosing->locals[loc].is_captured = 1;
        return add_upvalue(c, (uint8_t)loc, 1);
    }
    int up = resolve_upvalue(c->enclosing, name);
    if (up >= 0) return add_upvalue(c, (uint8_t)up, 0);
    return -1;
}

static int emit_const_op(BcCompiler *c, ZValue v, int line) {
    int idx = bc_add_const(c->chunk, v);
    if (idx < 0 || idx > 65535) return -1;
    BcFunc *f = cur_fn(c);
    return (bc_emit_u8(f, OP_CONST, line, c->file_idx) || bc_emit_u16(f, (uint16_t)idx, line, c->file_idx)) ? -1 : 0;
}

static int emit_name_op(BcCompiler *c, uint8_t op, const char *name, int line) {
    int idx = bc_add_const(c->chunk, value_string_cstr(name));
    if (idx < 0 || idx > 65535) return -1;
    BcFunc *f = cur_fn(c);
    return (bc_emit_u8(f, op, line, c->file_idx) || bc_emit_u16(f, (uint16_t)idx, line, c->file_idx)) ? -1 : 0;
}

static int comp_var_get(BcCompiler *c, const char *name, int line) {
    BcFunc *f = cur_fn(c);
    int loc = resolve_local(c, name);
    if (loc >= 0) return (bc_emit_u8(f, OP_GET_LOCAL, line, c->file_idx) || bc_emit_u8(f, (uint8_t)loc, line, c->file_idx)) ? -1 : 0;
    int up = resolve_upvalue(c, name);
    if (up >= 0) return (bc_emit_u8(f, OP_GET_UPVAL, line, c->file_idx) || bc_emit_u8(f, (uint8_t)up, line, c->file_idx)) ? -1 : 0;
    return emit_name_op(c, OP_GET_GLOBAL, name, line);
}

static int comp_var_set(BcCompiler *c, const char *name, int line) {
    BcFunc *f = cur_fn(c);
    int loc = resolve_local(c, name);
    if (loc >= 0) return (bc_emit_u8(f, OP_SET_LOCAL, line, c->file_idx) || bc_emit_u8(f, (uint8_t)loc, line, c->file_idx)) ? -1 : 0;
    int up = resolve_upvalue(c, name);
    if (up >= 0) return (bc_emit_u8(f, OP_SET_UPVAL, line, c->file_idx) || bc_emit_u8(f, (uint8_t)up, line, c->file_idx)) ? -1 : 0;
    return emit_name_op(c, OP_SET_GLOBAL, name, line);
}

static int emit_bin_op(BcCompiler *c, TokenType op, int line) {
    BcFunc *f = cur_fn(c);
    switch (op) {
        case TOKEN_PLUS: return bc_emit_u8(f, OP_ADD, line, c->file_idx);
        case TOKEN_MINUS: return bc_emit_u8(f, OP_SUB, line, c->file_idx);
        case TOKEN_STAR: return bc_emit_u8(f, OP_MUL, line, c->file_idx);
        case TOKEN_SLASH: return bc_emit_u8(f, OP_DIV, line, c->file_idx);
        case TOKEN_PERCENT: return bc_emit_u8(f, OP_MOD, line, c->file_idx);
        case TOKEN_EQ: return bc_emit_u8(f, OP_EQ, line, c->file_idx);
        case TOKEN_NEQ: return bc_emit_u8(f, OP_NE, line, c->file_idx);
        case TOKEN_LT: return bc_emit_u8(f, OP_LT, line, c->file_idx);
        case TOKEN_LTE: return bc_emit_u8(f, OP_LE, line, c->file_idx);
        case TOKEN_GT: return bc_emit_u8(f, OP_GT, line, c->file_idx);
        case TOKEN_GTE: return bc_emit_u8(f, OP_GE, line, c->file_idx);
        default: return -1;
    }
}

int bc_comp_expr(BcCompiler *c, const AstNode *n) {
    if (!n) return bc_emit_u8(cur_fn(c), OP_NULL, 0, c->file_idx);
    BcFunc *f = cur_fn(c);
    int ln = n->line;
    switch (n->kind) {
        case AST_INT: return emit_const_op(c, value_int(n->as.int_val), ln);
        case AST_FLOAT: return emit_const_op(c, value_float(n->as.float_val), ln);
        case AST_CHAR: return emit_const_op(c, value_char(n->as.char_val), ln);
        case AST_STRING: return emit_const_op(c, value_string_cstr(n->as.str_val), ln);
        case AST_BOOL: return bc_emit_u8(f, n->as.bool_val ? OP_TRUE : OP_FALSE, ln, c->file_idx);
        case AST_NULL: return bc_emit_u8(f, OP_NULL, ln, c->file_idx);
        case AST_IDENT: return comp_var_get(c, n->as.str_val, ln);
        case AST_UNARY:
            if (bc_comp_expr(c, n->as.unary.right) != 0) return -1;
            return bc_emit_u8(cur_fn(c), n->as.unary.op == TOKEN_MINUS ? OP_NEG : OP_NOT, ln, c->file_idx);
        case AST_BINARY:
            if (n->as.binary.op == TOKEN_AND) {
                if (bc_comp_expr(c, n->as.binary.left) != 0) return -1;
                bc_emit_u8(cur_fn(c), OP_JUMP_IF_FALSE, ln, c->file_idx);
                size_t pj = cur_fn(c)->code_len; bc_emit_u16(cur_fn(c), 0, ln, c->file_idx);
                bc_emit_u8(cur_fn(c), OP_POP, ln, c->file_idx);
                if (bc_comp_expr(c, n->as.binary.right) != 0) return -1;
                bc_patch_u16(cur_fn(c), pj, (uint16_t)(cur_fn(c)->code_len - pj - 2));
                return 0;
            }
            if (n->as.binary.op == TOKEN_OR) {
                if (bc_comp_expr(c, n->as.binary.left) != 0) return -1;
                bc_emit_u8(cur_fn(c), OP_JUMP_IF_FALSE, ln, c->file_idx);
                size_t p1 = cur_fn(c)->code_len; bc_emit_u16(cur_fn(c), 0, ln, c->file_idx);
                bc_emit_u8(cur_fn(c), OP_JUMP, ln, c->file_idx);
                size_t p2 = cur_fn(c)->code_len; bc_emit_u16(cur_fn(c), 0, ln, c->file_idx);
                bc_patch_u16(cur_fn(c), p1, (uint16_t)(cur_fn(c)->code_len - p1 - 2));
                bc_emit_u8(cur_fn(c), OP_POP, ln, c->file_idx);
                if (bc_comp_expr(c, n->as.binary.right) != 0) return -1;
                bc_patch_u16(cur_fn(c), p2, (uint16_t)(cur_fn(c)->code_len - p2 - 2));
                return 0;
            }
            if (bc_comp_expr(c, n->as.binary.left) != 0 || bc_comp_expr(c, n->as.binary.right) != 0) return -1;
            return emit_bin_op(c, n->as.binary.op, ln);
        case AST_TERNARY: {
            if (bc_comp_expr(c, n->as.ternary.cond) != 0) return -1;
            bc_emit_u8(cur_fn(c), OP_JUMP_IF_FALSE, ln, c->file_idx);
            size_t pe = cur_fn(c)->code_len; bc_emit_u16(cur_fn(c), 0, ln, c->file_idx);
            bc_emit_u8(cur_fn(c), OP_POP, ln, c->file_idx);
            if (bc_comp_expr(c, n->as.ternary.then_e) != 0) return -1;
            bc_emit_u8(cur_fn(c), OP_JUMP, ln, c->file_idx);
            size_t px = cur_fn(c)->code_len; bc_emit_u16(cur_fn(c), 0, ln, c->file_idx);
            bc_patch_u16(cur_fn(c), pe, (uint16_t)(cur_fn(c)->code_len - pe - 2));
            bc_emit_u8(cur_fn(c), OP_POP, ln, c->file_idx);
            if (bc_comp_expr(c, n->as.ternary.else_e) != 0) return -1;
            bc_patch_u16(cur_fn(c), px, (uint16_t)(cur_fn(c)->code_len - px - 2));
            return 0;
        }
        case AST_CAST: {
            if (bc_comp_expr(c, n->as.cast.expr) != 0) return -1;
            const char *fn = (strcmp(n->as.cast.type_name, "string") == 0) ? "to_string"
                           : (strcmp(n->as.cast.type_name, "int") == 0) ? "to_int" : "to_float";
            int nidx = bc_add_const(c->chunk, value_string_cstr(fn));
            bc_emit_u8(cur_fn(c), OP_CALL_NAME, ln, c->file_idx);
            bc_emit_u16(cur_fn(c), (uint16_t)nidx, ln, c->file_idx);
            bc_emit_u8(cur_fn(c), 1, ln, c->file_idx);
            return 0;
        }
        case AST_ASSIGN: {
            const AstNode *tgt = n->as.assign.target;
            TokenType op = n->as.assign.op;
            TokenType bin = (op == TOKEN_PLUS_EQ) ? TOKEN_PLUS : (op == TOKEN_MINUS_EQ) ? TOKEN_MINUS
                          : (op == TOKEN_STAR_EQ) ? TOKEN_STAR : (op == TOKEN_SLASH_EQ) ? TOKEN_SLASH
                          : (op == TOKEN_PERCENT_EQ) ? TOKEN_PERCENT : TOKEN_EOF;
            if (tgt->kind == AST_IDENT) {
                if (bin != TOKEN_EOF) {
                    if (comp_var_get(c, tgt->as.str_val, ln) != 0 || bc_comp_expr(c, n->as.assign.value) != 0) return -1;
                    emit_bin_op(c, bin, ln);
                } else if (bc_comp_expr(c, n->as.assign.value) != 0) return -1;
                return comp_var_set(c, tgt->as.str_val, ln);
            }
            if (tgt->kind == AST_INDEX) {
                if (bc_comp_expr(c, tgt->as.index.object) != 0 ||
                    bc_comp_expr(c, tgt->as.index.index) != 0 ||
                    bc_comp_expr(c, n->as.assign.value) != 0) return -1;
                if (bc_emit_u8(cur_fn(c), OP_INDEX_SET, ln, c->file_idx) != 0) return -1;
                if (tgt->as.index.object->kind == AST_IDENT) {
                    return comp_var_set(c, tgt->as.index.object->as.str_val, ln);
                }
                return 0;
            }
            diag_set(c->err, DIAG_RUNTIME, c->file, ln, n->col, "unsupported assignment target in .zbc VM");
            return -1;
        }
        case AST_ARRAY:
            for (size_t i = 0; i < n->as.array_items.count; i++) {
                if (bc_comp_expr(c, n->as.array_items.items[i]) != 0) return -1;
            }
            bc_emit_u8(cur_fn(c), OP_ARRAY, ln, c->file_idx);
            return bc_emit_u16(cur_fn(c), (uint16_t)n->as.array_items.count, ln, c->file_idx);
        case AST_MAP:
            for (size_t i = 0; i < n->as.map_items.count; i++) {
                emit_const_op(c, value_string_cstr(n->as.map_items.items[i].key), ln);
                if (bc_comp_expr(c, n->as.map_items.items[i].val) != 0) return -1;
            }
            bc_emit_u8(cur_fn(c), OP_MAP, ln, c->file_idx);
            return bc_emit_u16(cur_fn(c), (uint16_t)n->as.map_items.count, ln, c->file_idx);
        case AST_INDEX:
            if (bc_comp_expr(c, n->as.index.object) != 0 || bc_comp_expr(c, n->as.index.index) != 0) return -1;
            return bc_emit_u8(cur_fn(c), OP_INDEX_GET, ln, c->file_idx);
        case AST_FN_EXPR: {
            size_t fidx = 0;
            if (bc_comp_func(c, n, 1, &fidx) != 0) return -1;
            bc_emit_u8(cur_fn(c), OP_CLOSURE, ln, c->file_idx);
            return bc_emit_u16(cur_fn(c), (uint16_t)fidx, ln, c->file_idx);
        }
        case AST_CALL: {
            const AstNode *cal = n->as.call.callee;
            size_t argc = n->as.call.args.count;
            if (cal->kind == AST_IDENT && (strcmp(cal->as.str_val, "print") == 0 || strcmp(cal->as.str_val, "println") == 0)) {
                for (size_t i = 0; i < argc; i++) if (bc_comp_expr(c, n->as.call.args.items[i]) != 0) return -1;
                bc_emit_u8(cur_fn(c), cal->as.str_val[5] == 'l' ? OP_PRINTLN : OP_PRINT, ln, c->file_idx);
                return bc_emit_u8(cur_fn(c), (uint8_t)argc, ln, c->file_idx);
            }
            if (cal->kind == AST_IDENT && resolve_local(c, cal->as.str_val) < 0 && resolve_upvalue(c, cal->as.str_val) < 0) {
                for (size_t i = 0; i < argc; i++) if (bc_comp_expr(c, n->as.call.args.items[i]) != 0) return -1;
                int nidx = bc_add_const(c->chunk, value_string_cstr(cal->as.str_val));
                bc_emit_u8(cur_fn(c), OP_CALL_NAME, ln, c->file_idx);
                bc_emit_u16(cur_fn(c), (uint16_t)nidx, ln, c->file_idx);
                return bc_emit_u8(cur_fn(c), (uint8_t)argc, ln, c->file_idx);
            }
            if (bc_comp_expr(c, cal) != 0) return -1;
            for (size_t i = 0; i < argc; i++) if (bc_comp_expr(c, n->as.call.args.items[i]) != 0) return -1;
            bc_emit_u8(cur_fn(c), OP_CALL, ln, c->file_idx);
            return bc_emit_u8(cur_fn(c), (uint8_t)argc, ln, c->file_idx);
        }
        default:
            diag_set(c->err, DIAG_RUNTIME, c->file, ln, n->col, "expression not supported in .zbc VM");
            return -1;
    }
}
