#include "eval.h"

#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

static int add_overflow(int64_t a, int64_t b, int64_t *out) {
    if ((b > 0 && a > INT64_MAX - b) || (b < 0 && a < INT64_MIN - b)) return 1;
    *out = a + b;
    return 0;
}

static int sub_overflow(int64_t a, int64_t b, int64_t *out) {
    if ((b < 0 && a > INT64_MAX + b) || (b > 0 && a < INT64_MIN + b)) return 1;
    *out = a - b;
    return 0;
}

static int mul_overflow(int64_t a, int64_t b, int64_t *out) {
    if (a == 0 || b == 0) { *out = 0; return 0; }
    if (a == -1 && b == INT64_MIN) return 1;
    if (b == -1 && a == INT64_MIN) return 1;
    int64_t r = (int64_t)((uint64_t)a * (uint64_t)b);
    if (r / b != a) return 1;
    *out = r;
    return 0;
}

int eval_unary(const AstNode *node, TokenType op, const ZValue *r,
               ZValue *out, Diagnostic *err, const char *file) {
    if (op == TOKEN_BANG) {
        if (r->kind != TYPE_BOOL) {
            diag_set(err, DIAG_TYPE, file, node->line, node->col,
                     "operator '!' requires bool, got %s", type_name(r->kind));
            return -1;
        }
        *out = value_bool(!r->as.bool_val);
        return 0;
    }
    if (op == TOKEN_MINUS) {
        if (r->kind == TYPE_INT) {
            if (r->as.int_val == INT64_MIN) {
                diag_set(err, DIAG_RUNTIME, file, node->line, node->col, "integer overflow in unary '-'");
                return -1;
            }
            *out = value_int(-r->as.int_val);
            return 0;
        }
        if (r->kind == TYPE_FLOAT) {
            *out = value_float(-r->as.float_val);
            return 0;
        }
        diag_set(err, DIAG_TYPE, file, node->line, node->col,
                 "unary '-' requires int or float, got %s", type_name(r->kind));
        return -1;
    }
    diag_set(err, DIAG_RUNTIME, file, node->line, node->col, "unsupported unary operator");
    return -1;
}

int eval_binary(const AstNode *node, TokenType op, const ZValue *l, const ZValue *r,
                ZValue *out, Diagnostic *err, const char *file) {
    if (op == TOKEN_EQ) { *out = value_bool(value_equals(l, r)); return 0; }
    if (op == TOKEN_NEQ) { *out = value_bool(!value_equals(l, r)); return 0; }

    if (op == TOKEN_PLUS && l->kind == TYPE_STRING && r->kind == TYPE_STRING) {
        size_t n1 = l->as.str->len, n2 = r->as.str->len;
        char *buf = malloc(n1 + n2 + 1);
        if (!buf) { diag_set(err, DIAG_RUNTIME, file, node->line, node->col, "out of memory"); return -1; }
        memcpy(buf, l->as.str->data, n1);
        memcpy(buf + n1, r->as.str->data, n2);
        buf[n1 + n2] = '\0';
        *out = value_string(buf, n1 + n2);
        free(buf);
        return 0;
    }

    if (op == TOKEN_PERCENT) {
        if (l->kind != TYPE_INT || r->kind != TYPE_INT) {
            diag_set(err, DIAG_TYPE, file, node->line, node->col, "operator '%%' requires int operands");
            return -1;
        }
        if (r->as.int_val == 0) {
            diag_set(err, DIAG_RUNTIME, file, node->line, node->col, "division by zero");
            return -1;
        }
        if (l->as.int_val == INT64_MIN && r->as.int_val == -1) {
            *out = value_int(0);
            return 0;
        }
        *out = value_int(l->as.int_val % r->as.int_val);
        return 0;
    }

    if (l->kind == TYPE_INT && r->kind == TYPE_INT) {
        int64_t a = l->as.int_val, b = r->as.int_val, res = 0;
        switch (op) {
            case TOKEN_PLUS:
                if (add_overflow(a, b, &res)) { diag_set(err, DIAG_RUNTIME, file, node->line, node->col, "integer overflow in '+'"); return -1; }
                *out = value_int(res); return 0;
            case TOKEN_MINUS:
                if (sub_overflow(a, b, &res)) { diag_set(err, DIAG_RUNTIME, file, node->line, node->col, "integer overflow in '-'"); return -1; }
                *out = value_int(res); return 0;
            case TOKEN_STAR:
                if (mul_overflow(a, b, &res)) { diag_set(err, DIAG_RUNTIME, file, node->line, node->col, "integer overflow in '*'"); return -1; }
                *out = value_int(res); return 0;
            case TOKEN_SLASH:
                if (b == 0) { diag_set(err, DIAG_RUNTIME, file, node->line, node->col, "division by zero"); return -1; }
                if (a == INT64_MIN && b == -1) { diag_set(err, DIAG_RUNTIME, file, node->line, node->col, "integer overflow in '/'"); return -1; }
                *out = value_int(a / b); return 0;
            case TOKEN_LT: *out = value_bool(a < b); return 0;
            case TOKEN_LTE: *out = value_bool(a <= b); return 0;
            case TOKEN_GT: *out = value_bool(a > b); return 0;
            case TOKEN_GTE: *out = value_bool(a >= b); return 0;
            default: break;
        }
    }

    if ((l->kind == TYPE_INT || l->kind == TYPE_FLOAT) && (r->kind == TYPE_INT || r->kind == TYPE_FLOAT)) {
        double a = (l->kind == TYPE_INT) ? (double)l->as.int_val : l->as.float_val;
        double b = (r->kind == TYPE_INT) ? (double)r->as.int_val : r->as.float_val;
        switch (op) {
            case TOKEN_PLUS: *out = value_float(a + b); return 0;
            case TOKEN_MINUS: *out = value_float(a - b); return 0;
            case TOKEN_STAR: *out = value_float(a * b); return 0;
            case TOKEN_SLASH:
                if (b == 0.0) { diag_set(err, DIAG_RUNTIME, file, node->line, node->col, "division by zero"); return -1; }
                *out = value_float(a / b); return 0;
            case TOKEN_LT: *out = value_bool(a < b); return 0;
            case TOKEN_LTE: *out = value_bool(a <= b); return 0;
            case TOKEN_GT: *out = value_bool(a > b); return 0;
            case TOKEN_GTE: *out = value_bool(a >= b); return 0;
            default: break;
        }
    }

    if (l->kind == TYPE_CHAR && r->kind == TYPE_CHAR) {
        int a = (unsigned char)l->as.char_val, b = (unsigned char)r->as.char_val;
        switch (op) {
            case TOKEN_LT: *out = value_bool(a < b); return 0;
            case TOKEN_LTE: *out = value_bool(a <= b); return 0;
            case TOKEN_GT: *out = value_bool(a > b); return 0;
            case TOKEN_GTE: *out = value_bool(a >= b); return 0;
            default: break;
        }
    }

    if (l->kind == TYPE_STRING && r->kind == TYPE_STRING) {
        int cmp = strcmp(l->as.str->data, r->as.str->data);
        switch (op) {
            case TOKEN_LT: *out = value_bool(cmp < 0); return 0;
            case TOKEN_LTE: *out = value_bool(cmp <= 0); return 0;
            case TOKEN_GT: *out = value_bool(cmp > 0); return 0;
            case TOKEN_GTE: *out = value_bool(cmp >= 0); return 0;
            default: break;
        }
    }

    diag_set(err, DIAG_TYPE, file, node->line, node->col,
             "incompatible operand types (%s, %s) for operator %s",
             type_name(l->kind), type_name(r->kind), token_type_name(op));
    return -1;
}
