#include "vm.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int emit_u8(BcChunk *c, uint8_t b) {
    if (c->code_len >= c->code_cap) {
        size_t ncap = (c->code_cap == 0) ? 64 : c->code_cap * 2;
        uint8_t *tmp = realloc(c->code, ncap);
        if (!tmp) return -1;
        c->code = tmp;
        c->code_cap = ncap;
    }
    c->code[c->code_len++] = b;
    return 0;
}

static int add_const(BcChunk *c, ZValue v) {
    if (c->const_len >= c->const_cap) {
        size_t ncap = (c->const_cap == 0) ? 16 : c->const_cap * 2;
        ZValue *tmp = realloc(c->consts, ncap * sizeof(*tmp));
        if (!tmp) { value_free(&v); return -1; }
        c->consts = tmp;
        c->const_cap = ncap;
    }
    int idx = (int)c->const_len;
    c->consts[c->const_len++] = v;
    return idx;
}

void bc_chunk_free(BcChunk *c) {
    if (!c) return;
    free(c->code);
    for (size_t i = 0; i < c->const_len; i++) value_free(&c->consts[i]);
    free(c->consts);
    memset(c, 0, sizeof(*c));
}

static int compile_expr(BcChunk *c, const AstNode *n, Diagnostic *err) {
    switch (n->kind) {
        case AST_INT: {
            int idx = add_const(c, value_int(n->as.int_val));
            if (idx < 0 || idx > 255) return -1;
            return (emit_u8(c, OP_CONST) || emit_u8(c, (uint8_t)idx)) ? -1 : 0;
        }
        case AST_FLOAT: {
            int idx = add_const(c, value_float(n->as.float_val));
            if (idx < 0 || idx > 255) return -1;
            return (emit_u8(c, OP_CONST) || emit_u8(c, (uint8_t)idx)) ? -1 : 0;
        }
        case AST_BOOL: {
            int idx = add_const(c, value_bool(n->as.bool_val));
            if (idx < 0 || idx > 255) return -1;
            return (emit_u8(c, OP_CONST) || emit_u8(c, (uint8_t)idx)) ? -1 : 0;
        }
        case AST_STRING: {
            int idx = add_const(c, value_string_cstr(n->as.str_val));
            if (idx < 0 || idx > 255) return -1;
            return (emit_u8(c, OP_CONST) || emit_u8(c, (uint8_t)idx)) ? -1 : 0;
        }
        case AST_UNARY:
            if (compile_expr(c, n->as.unary.right, err) != 0) return -1;
            if (n->as.unary.op == TOKEN_MINUS) return emit_u8(c, OP_NEG);
            if (n->as.unary.op == TOKEN_BANG) return emit_u8(c, OP_NOT);
            break;
        case AST_BINARY:
            if (compile_expr(c, n->as.binary.left, err) != 0 ||
                compile_expr(c, n->as.binary.right, err) != 0) return -1;
            switch (n->as.binary.op) {
                case TOKEN_PLUS: return emit_u8(c, OP_ADD);
                case TOKEN_MINUS: return emit_u8(c, OP_SUB);
                case TOKEN_STAR: return emit_u8(c, OP_MUL);
                case TOKEN_SLASH: return emit_u8(c, OP_DIV);
                case TOKEN_PERCENT: return emit_u8(c, OP_MOD);
                case TOKEN_EQ: return emit_u8(c, OP_EQ);
                case TOKEN_LT: return emit_u8(c, OP_LT);
                case TOKEN_GT: return emit_u8(c, OP_GT);
                default: break;
            }
            break;
        case AST_CALL:
            if (n->as.call.callee->kind == AST_IDENT &&
                (strcmp(n->as.call.callee->as.str_val, "println") == 0 ||
                 strcmp(n->as.call.callee->as.str_val, "print") == 0)) {
                uint8_t op = (n->as.call.callee->as.str_val[5] == 'l') ? OP_PRINTLN : OP_PRINT;
                for (size_t i = 0; i < n->as.call.args.count; i++) {
                    if (compile_expr(c, n->as.call.args.items[i], err) != 0) return -1;
                }
                return (emit_u8(c, op) || emit_u8(c, (uint8_t)n->as.call.args.count)) ? -1 : 0;
            }
            break;
        default:
            break;
    }
    diag_set(err, DIAG_RUNTIME, "<vm>", n->line, n->col, "AST node not supported by bytecode VM subset; omit --vm");
    return -1;
}

int bc_compile_program(const AstProgram *prog, BcChunk *out, Diagnostic *err) {
    memset(out, 0, sizeof(*out));
    for (size_t i = 0; i < prog->stmts.count; i++) {
        const AstNode *s = prog->stmts.items[i];
        if (s->kind != AST_EXPR_STMT) {
            diag_set(err, DIAG_RUNTIME, "<vm>", s->line, s->col, "statement not supported by bytecode VM subset; omit --vm");
            bc_chunk_free(out);
            return -1;
        }
        if (compile_expr(out, s->as.expr_stmt, err) != 0 || emit_u8(out, OP_POP) != 0) {
            bc_chunk_free(out);
            return -1;
        }
    }
    if (emit_u8(out, OP_HALT) != 0) { bc_chunk_free(out); return -1; }
    return 0;
}

int vm_exec(const BcChunk *c, Diagnostic *err) {
    ZValue stack[256];
    int sp = 0;
    size_t ip = 0;
    while (ip < c->code_len) {
        uint8_t op = c->code[ip++];
        switch (op) {
            case OP_CONST:
                if (ip >= c->code_len || c->code[ip] >= c->const_len || sp >= 256) goto fail;
                stack[sp++] = value_clone(&c->consts[c->code[ip++]]);
                break;
            case OP_POP:
                if (sp > 0) value_free(&stack[--sp]);
                break;
            case OP_ADD: case OP_SUB: case OP_MUL: case OP_DIV: case OP_MOD:
            case OP_EQ: case OP_LT: case OP_GT: {
                if (sp < 2) goto fail;
                ZValue r = stack[--sp], l = stack[--sp];
                ZValue out = value_null();
                if (op == OP_EQ) out = value_bool(value_equals(&l, &r));
                else if (op == OP_ADD && l.kind == TYPE_STRING && r.kind == TYPE_STRING) {
                    size_t n = l.as.str->len + r.as.str->len;
                    char *b = malloc(n + 1);
                    memcpy(b, l.as.str->data, l.as.str->len);
                    memcpy(b + l.as.str->len, r.as.str->data, r.as.str->len);
                    b[n] = '\0';
                    out = value_string(b, n);
                    free(b);
                } else if (l.kind == TYPE_INT && r.kind == TYPE_INT) {
                    int64_t a = l.as.int_val, b = r.as.int_val;
                    if (op == OP_ADD) out = value_int(a + b);
                    else if (op == OP_SUB) out = value_int(a - b);
                    else if (op == OP_MUL) out = value_int(a * b);
                    else if (op == OP_DIV) { if (b == 0) { value_free(&l); value_free(&r); diag_set(err, DIAG_RUNTIME, "<vm>", 0, 0, "division by zero"); goto cleanup; } out = value_int(a / b); }
                    else if (op == OP_MOD) { if (b == 0) { value_free(&l); value_free(&r); diag_set(err, DIAG_RUNTIME, "<vm>", 0, 0, "division by zero"); goto cleanup; } out = value_int(a % b); }
                    else if (op == OP_LT) out = value_bool(a < b);
                    else if (op == OP_GT) out = value_bool(a > b);
                } else { value_free(&l); value_free(&r); goto fail; }
                value_free(&l); value_free(&r);
                stack[sp++] = out;
                break;
            }
            case OP_NEG:
                if (sp < 1 || stack[sp - 1].kind != TYPE_INT) goto fail;
                stack[sp - 1].as.int_val = -stack[sp - 1].as.int_val;
                break;
            case OP_NOT:
                if (sp < 1 || stack[sp - 1].kind != TYPE_BOOL) goto fail;
                stack[sp - 1].as.bool_val = !stack[sp - 1].as.bool_val;
                break;
            case OP_PRINT:
            case OP_PRINTLN: {
                if (ip >= c->code_len) goto fail;
                int argc = c->code[ip++];
                if (sp < argc) goto fail;
                for (int i = 0; i < argc; i++) {
                    if (i > 0) fputc(' ', stdout);
                    char *s = value_to_cstr(&stack[sp - argc + i]);
                    if (s) { fputs(s, stdout); free(s); }
                }
                for (int i = 0; i < argc; i++) value_free(&stack[--sp]);
                if (op == OP_PRINTLN) fputc('\n', stdout);
                fflush(stdout);
                stack[sp++] = value_void();
                break;
            }
            case OP_HALT:
                while (sp > 0) value_free(&stack[--sp]);
                return 0;
            default:
                goto fail;
        }
    }
    while (sp > 0) value_free(&stack[--sp]);
    return 0;
fail:
    diag_set(err, DIAG_RUNTIME, "<vm>", 0, 0, "bytecode VM stack/opcode error");
cleanup:
    while (sp > 0) value_free(&stack[--sp]);
    return -1;
}
