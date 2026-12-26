#include "parser.h"

#include <errno.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

void p_error(Parser *p, DiagKind kind, int line, int col, const char *fmt, ...) {
    if (p->had_error) {
        return;
    }
    p->had_error = 1;
    if (p->err == NULL) {
        return;
    }
    char msg[256];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);
    if (n < 0) msg[0] = '\0';
    diag_set(p->err, kind, p->file, line, col, "%s", msg);
}

void p_advance(Parser *p) {
    p->prev = p->curr;
    p->curr = lexer_next(&p->lexer);
    if (p->curr.type == TOKEN_ERROR) {
        p_error(p, DIAG_SYNTAX, p->curr.line, p->curr.col, "%.*s",
                (int)p->curr.length, p->curr.start);
    }
}

int p_check(const Parser *p, TokenType t) { return p->curr.type == t; }

int p_match(Parser *p, TokenType t) {
    if (!p_check(p, t)) return 0;
    p_advance(p);
    return 1;
}

int p_expect(Parser *p, TokenType t, const char *msg) {
    if (p_check(p, t)) {
        p_advance(p);
        return 1;
    }
    int line = p->curr.line;
    int col = p->curr.col;
    if (t == TOKEN_SEMI && p->prev.line > 0) {
        line = p->prev.line;
        col = p->prev.col + (int)p->prev.length;
    }
    p_error(p, DIAG_SYNTAX, line, col, "%s", msg);
    return 0;
}

static char decode_esc(char c) {
    switch (c) {
        case 'n': return '\n';
        case 'r': return '\r';
        case 't': return '\t';
        case '\\': return '\\';
        case '"': return '"';
        case '\'': return '\'';
        case '0': return '\0';
        default: return c;
    }
}

int p_unescape_string(const char *src, size_t len, char **out, size_t *out_len) {
    if (len < 2) return -1;
    const char *s = src + 1;
    size_t n = len - 2;
    char *buf = malloc(n + 1);
    if (buf == NULL) return -1;
    size_t j = 0;
    for (size_t i = 0; i < n; i++) {
        if (s[i] == '\\' && i + 1 < n) {
            i++;
            buf[j++] = decode_esc(s[i]);
        } else {
            buf[j++] = s[i];
        }
    }
    buf[j] = '\0';
    *out = buf;
    if (out_len) *out_len = j;
    return 0;
}

int p_unescape_char(const char *src, size_t len, char *out) {
    if (len < 3) return -1;
    if (src[1] == '\\' && len == 4) {
        *out = decode_esc(src[2]);
        return 0;
    }
    if (len == 3) {
        *out = src[1];
        return 0;
    }
    return -1;
}

static AstNode *parse_map_lit(Parser *p) {
    AstNode *n = ast_new(AST_MAP, p->prev.line, p->prev.col);
    if (!n) return NULL;
    if (!p_check(p, TOKEN_RBRACE)) {
        do {
            if (!p_expect(p, TOKEN_STRING, "expected string key in map literal")) {
                ast_free(n);
                return NULL;
            }
            char *key = NULL;
            if (p_unescape_string(p->prev.start, p->prev.length, &key, NULL) != 0) {
                ast_free(n);
                return NULL;
            }
            if (!p_expect(p, TOKEN_COLON, "expected ':' after map key")) {
                free(key);
                ast_free(n);
                return NULL;
            }
            AstNode *val = p_parse_expr(p);
            if (!val) {
                free(key);
                ast_free(n);
                return NULL;
            }
            if (n->as.map_items.count >= n->as.map_items.cap) {
                size_t ncap = n->as.map_items.cap == 0 ? 4 : n->as.map_items.cap * 2;
                AstKv *tmp = realloc(n->as.map_items.items, ncap * sizeof(*tmp));
                if (!tmp) { free(key); ast_free(val); ast_free(n); return NULL; }
                n->as.map_items.items = tmp;
                n->as.map_items.cap = ncap;
            }
            n->as.map_items.items[n->as.map_items.count].key = key;
            n->as.map_items.items[n->as.map_items.count].val = val;
            n->as.map_items.count++;
        } while (p_match(p, TOKEN_COMMA));
    }
    if (!p_expect(p, TOKEN_RBRACE, "expected '}' to close map literal")) {
        ast_free(n);
        return NULL;
    }
    return n;
}

static AstNode *parse_struct_lit(Parser *p, char *name, int line, int col) {
    AstNode *n = ast_new(AST_STRUCT_LIT, line, col);
    if (!n) { free(name); return NULL; }
    n->as.struct_lit.name = name;
    if (!p_check(p, TOKEN_RBRACE)) {
        do {
            if (!p_expect(p, TOKEN_IDENT, "expected field name in struct literal")) { ast_free(n); return NULL; }
            char *k = ast_strdup(p->prev.start, p->prev.length);
            if (!p_expect(p, TOKEN_COLON, "expected ':' after struct field name")) { free(k); ast_free(n); return NULL; }
            AstNode *v = p_parse_expr(p);
            if (!v) { free(k); ast_free(n); return NULL; }
            if (n->as.struct_lit.count >= n->as.struct_lit.cap) {
                size_t ncap = n->as.struct_lit.cap == 0 ? 4 : n->as.struct_lit.cap * 2;
                AstKv *tmp = realloc(n->as.struct_lit.fields, ncap * sizeof(*tmp));
                if (!tmp) { free(k); ast_free(v); ast_free(n); return NULL; }
                n->as.struct_lit.fields = tmp;
                n->as.struct_lit.cap = ncap;
            }
            n->as.struct_lit.fields[n->as.struct_lit.count].key = k;
            n->as.struct_lit.fields[n->as.struct_lit.count].val = v;
            n->as.struct_lit.count++;
        } while (p_match(p, TOKEN_COMMA));
    }
    if (!p_expect(p, TOKEN_RBRACE, "expected '}' to close struct literal")) { ast_free(n); return NULL; }
    return n;
}

static AstNode *parse_primary(Parser *p) {
    if (p->depth >= ZEVQIR_MAX_PARSE_DEPTH) {
        p_error(p, DIAG_SYNTAX, p->curr.line, p->curr.col, "exceeded max nesting depth (%d)", ZEVQIR_MAX_PARSE_DEPTH);
        return NULL;
    }
    if (p_match(p, TOKEN_INT)) {
        char *buf = ast_strdup(p->prev.start, p->prev.length);
        errno = 0;
        char *end = NULL;
        long long v = strtoll(buf, &end, 10);
        int bad = (errno == ERANGE || end == NULL || *end != '\0');
        free(buf);
        if (bad) { p_error(p, DIAG_SYNTAX, p->prev.line, p->prev.col, "integer literal out of range"); return NULL; }
        AstNode *n = ast_new(AST_INT, p->prev.line, p->prev.col);
        if (n) n->as.int_val = (int64_t)v;
        return n;
    }
    if (p_match(p, TOKEN_FLOAT)) {
        char *buf = ast_strdup(p->prev.start, p->prev.length);
        double v = strtod(buf, NULL);
        free(buf);
        AstNode *n = ast_new(AST_FLOAT, p->prev.line, p->prev.col);
        if (n) n->as.float_val = v;
        return n;
    }
    if (p_match(p, TOKEN_STRING)) {
        char *s = NULL;
        if (p_unescape_string(p->prev.start, p->prev.length, &s, NULL) != 0) return NULL;
        AstNode *n = ast_new(AST_STRING, p->prev.line, p->prev.col);
        if (!n) { free(s); return NULL; }
        n->as.str_val = s;
        return n;
    }
    if (p_match(p, TOKEN_CHAR)) {
        char c = '\0';
        if (p_unescape_char(p->prev.start, p->prev.length, &c) != 0) return NULL;
        AstNode *n = ast_new(AST_CHAR, p->prev.line, p->prev.col);
        if (n) n->as.char_val = c;
        return n;
    }
    if (p_match(p, TOKEN_TRUE) || p_match(p, TOKEN_FALSE)) {
        AstNode *n = ast_new(AST_BOOL, p->prev.line, p->prev.col);
        if (n) n->as.bool_val = (p->prev.type == TOKEN_TRUE);
        return n;
    }
    if (p_match(p, TOKEN_NULL)) return ast_new(AST_NULL, p->prev.line, p->prev.col);
    if (p_match(p, TOKEN_IDENT)) {
        int line = p->prev.line, col = p->prev.col;
        char *name = ast_strdup(p->prev.start, p->prev.length);
        if (name && name[0] >= 'A' && name[0] <= 'Z' && p_match(p, TOKEN_LBRACE)) {
            return parse_struct_lit(p, name, line, col);
        }
        AstNode *n = ast_new(AST_IDENT, line, col);
        if (!n) { free(name); return NULL; }
        n->as.str_val = name;
        return n;
    }
    if (p_match(p, TOKEN_LPAREN)) {
        p->depth++;
        AstNode *inner = p_parse_expr(p);
        p->depth--;
        if (!inner) return NULL;
        if (!p_expect(p, TOKEN_RPAREN, "expected ')' after expression")) { ast_free(inner); return NULL; }
        return inner;
    }
    if (p_match(p, TOKEN_LBRACKET)) {
        AstNode *arr = ast_new(AST_ARRAY, p->prev.line, p->prev.col);
        if (!arr) return NULL;
        if (!p_check(p, TOKEN_RBRACKET)) {
            do {
                AstNode *el = p_parse_expr(p);
                if (!el || ast_list_push(&arr->as.array_items, el) != 0) { ast_free(el); ast_free(arr); return NULL; }
            } while (p_match(p, TOKEN_COMMA));
        }
        if (!p_expect(p, TOKEN_RBRACKET, "expected ']' to close array literal")) { ast_free(arr); return NULL; }
        return arr;
    }
    if (p_match(p, TOKEN_LBRACE)) return parse_map_lit(p);
    if (p_match(p, TOKEN_FN)) return p_parse_fn_expr(p);
    p_error(p, DIAG_SYNTAX, p->curr.line, p->curr.col, "expected expression");
    return NULL;
}

static AstNode *parse_postfix(Parser *p) {
    AstNode *expr = parse_primary(p);
    while (expr && !p->had_error) {
        if (p_match(p, TOKEN_LPAREN)) {
            AstNode *call = ast_new(AST_CALL, p->prev.line, p->prev.col);
            if (!call) { ast_free(expr); return NULL; }
            call->as.call.callee = expr;
            if (!p_check(p, TOKEN_RPAREN)) {
                do {
                    AstNode *arg = p_parse_expr(p);
                    if (!arg || ast_list_push(&call->as.call.args, arg) != 0) {
                        ast_free(arg); ast_free(call); return NULL;
                    }
                } while (p_match(p, TOKEN_COMMA));
            }
            if (!p_expect(p, TOKEN_RPAREN, "expected ')' after arguments")) { ast_free(call); return NULL; }
            expr = call;
        } else if (p_match(p, TOKEN_LBRACKET)) {
            AstNode *idx = p_parse_expr(p);
            if (!idx || !p_expect(p, TOKEN_RBRACKET, "expected ']' after index")) {
                ast_free(idx); ast_free(expr); return NULL;
            }
            AstNode *node = ast_new(AST_INDEX, p->prev.line, p->prev.col);
            if (!node) { ast_free(idx); ast_free(expr); return NULL; }
            node->as.index.object = expr;
            node->as.index.index = idx;
            expr = node;
        } else if (p_match(p, TOKEN_DOT)) {
            if (!p_expect(p, TOKEN_IDENT, "expected field or method name after '.'")) { ast_free(expr); return NULL; }
            AstNode *node = ast_new(AST_MEMBER, p->prev.line, p->prev.col);
            if (!node) { ast_free(expr); return NULL; }
            node->as.member.object = expr;
            node->as.member.field = ast_strdup(p->prev.start, p->prev.length);
            expr = node;
        } else {
            break;
        }
    }
    return expr;
}

static AstNode *parse_cast(Parser *p) {
    AstNode *expr = parse_postfix(p);
    while (expr && p_match(p, TOKEN_AS)) {
        if (!p_expect(p, TOKEN_IDENT, "expected type name after 'as'")) { ast_free(expr); return NULL; }
        AstNode *n = ast_new(AST_CAST, p->prev.line, p->prev.col);
        if (!n) { ast_free(expr); return NULL; }
        n->as.cast.expr = expr;
        n->as.cast.type_name = ast_strdup(p->prev.start, p->prev.length);
        expr = n;
    }
    return expr;
}

static AstNode *parse_unary(Parser *p) {
    if (p_match(p, TOKEN_BANG) || p_match(p, TOKEN_MINUS)) {
        Token op = p->prev;
        p->depth++;
        AstNode *r = parse_unary(p);
        p->depth--;
        if (!r) return NULL;
        AstNode *n = ast_new(AST_UNARY, op.line, op.col);
        if (!n) { ast_free(r); return NULL; }
        n->as.unary.op = op.type;
        n->as.unary.right = r;
        return n;
    }
    return parse_cast(p);
}

static AstNode *parse_bin(Parser *p, AstNode *(*next)(Parser *), const TokenType *ops, size_t nops) {
    AstNode *left = next(p);
    while (left && !p->had_error) {
        int matched = 0;
        for (size_t i = 0; i < nops; i++) {
            if (p_match(p, ops[i])) {
                Token op = p->prev;
                AstNode *right = next(p);
                if (!right) { ast_free(left); return NULL; }
                AstNode *b = ast_new(AST_BINARY, op.line, op.col);
                if (!b) { ast_free(left); ast_free(right); return NULL; }
                b->as.binary.op = op.type;
                b->as.binary.left = left;
                b->as.binary.right = right;
                left = b;
                matched = 1;
                break;
            }
        }
        if (!matched) break;
    }
    return left;
}

static AstNode *parse_mul(Parser *p) {
    static const TokenType ops[] = {TOKEN_STAR, TOKEN_SLASH, TOKEN_PERCENT};
    return parse_bin(p, parse_unary, ops, 3);
}
static AstNode *parse_add(Parser *p) {
    static const TokenType ops[] = {TOKEN_PLUS, TOKEN_MINUS};
    return parse_bin(p, parse_mul, ops, 2);
}
static AstNode *parse_cmp(Parser *p) {
    static const TokenType ops[] = {TOKEN_LT, TOKEN_LTE, TOKEN_GT, TOKEN_GTE};
    return parse_bin(p, parse_add, ops, 4);
}
static AstNode *parse_eq(Parser *p) {
    static const TokenType ops[] = {TOKEN_EQ, TOKEN_NEQ};
    return parse_bin(p, parse_cmp, ops, 2);
}
static AstNode *parse_and(Parser *p) {
    static const TokenType ops[] = {TOKEN_AND};
    return parse_bin(p, parse_eq, ops, 1);
}
static AstNode *parse_or(Parser *p) {
    static const TokenType ops[] = {TOKEN_OR};
    return parse_bin(p, parse_and, ops, 1);
}

static AstNode *parse_ternary(Parser *p) {
    AstNode *cond = parse_or(p);
    if (cond && p_match(p, TOKEN_QUESTION)) {
        int line = p->prev.line, col = p->prev.col;
        AstNode *t = p_parse_expr(p);
        if (!t || !p_expect(p, TOKEN_COLON, "expected ':' in ternary expression")) {
            ast_free(t); ast_free(cond); return NULL;
        }
        AstNode *e = parse_ternary(p);
        if (!e) { ast_free(t); ast_free(cond); return NULL; }
        AstNode *n = ast_new(AST_TERNARY, line, col);
        if (!n) { ast_free(cond); ast_free(t); ast_free(e); return NULL; }
        n->as.ternary.cond = cond;
        n->as.ternary.then_e = t;
        n->as.ternary.else_e = e;
        return n;
    }
    return cond;
}

AstNode *p_parse_expr(Parser *p) {
    AstNode *expr = parse_ternary(p);
    if (!expr) return NULL;
    static const TokenType aops[] = {
        TOKEN_ASSIGN, TOKEN_PLUS_EQ, TOKEN_MINUS_EQ, TOKEN_STAR_EQ, TOKEN_SLASH_EQ, TOKEN_PERCENT_EQ
    };
    for (size_t i = 0; i < 6; i++) {
        if (p_match(p, aops[i])) {
            Token op = p->prev;
            if (expr->kind != AST_IDENT && expr->kind != AST_INDEX && expr->kind != AST_MEMBER) {
                p_error(p, DIAG_SYNTAX, op.line, op.col, "invalid assignment target");
                ast_free(expr);
                return NULL;
            }
            AstNode *val = p_parse_expr(p);
            if (!val) { ast_free(expr); return NULL; }
            AstNode *n = ast_new(AST_ASSIGN, op.line, op.col);
            if (!n) { ast_free(expr); ast_free(val); return NULL; }
            n->as.assign.op = op.type;
            n->as.assign.target = expr;
            n->as.assign.value = val;
            return n;
        }
    }
    return expr;
}

int parser_parse_program(const char *source, const char *file, AstProgram *out, Diagnostic *err) {
    memset(out, 0, sizeof(*out));
    Parser p;
    memset(&p, 0, sizeof(p));
    p.file = file;
    p.err = err;
    lexer_init(&p.lexer, source ? source : "");
    p_advance(&p);
    while (!p.had_error && !p_check(&p, TOKEN_EOF)) {
        AstNode *stmt = p_parse_stmt(&p);
        if (!stmt || ast_list_push(&out->stmts, stmt) != 0) {
            ast_free(stmt);
            ast_program_free(out);
            return -1;
        }
    }
    if (p.had_error) {
        ast_program_free(out);
        return -1;
    }
    return 0;
}
