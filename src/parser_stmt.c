#include "parser.h"

#include <stdlib.h>
#include <string.h>

static int is_const_case_dup(const AstNode *sw, const AstNode *val) {
    for (size_t i = 0; i < sw->as.switch_s.case_count; i++) {
        const AstNode *prev = sw->as.switch_s.cases[i].value;
        if (prev->kind != val->kind) continue;
        if (val->kind == AST_INT && prev->as.int_val == val->as.int_val) return 1;
        if (val->kind == AST_CHAR && prev->as.char_val == val->as.char_val) return 1;
        if (val->kind == AST_BOOL && prev->as.bool_val == val->as.bool_val) return 1;
        if (val->kind == AST_STRING && strcmp(prev->as.str_val, val->as.str_val) == 0) return 1;
    }
    return 0;
}

AstNode *p_parse_block(Parser *p) {
    if (p->depth >= ZEVQIR_MAX_PARSE_DEPTH) {
        p_error(p, DIAG_SYNTAX, p->curr.line, p->curr.col, "exceeded max nesting depth (%d)", ZEVQIR_MAX_PARSE_DEPTH);
        return NULL;
    }
    int line = p->prev.line, col = p->prev.col;
    AstNode *blk = ast_new(AST_BLOCK, line, col);
    if (!blk) return NULL;
    p->depth++;
    while (!p->had_error && !p_check(p, TOKEN_RBRACE) && !p_check(p, TOKEN_EOF)) {
        AstNode *s = p_parse_stmt(p);
        if (!s || ast_list_push(&blk->as.block, s) != 0) {
            ast_free(s);
            ast_free(blk);
            p->depth--;
            return NULL;
        }
    }
    p->depth--;
    if (!p_expect(p, TOKEN_RBRACE, "expected '}' to close block")) {
        ast_free(blk);
        return NULL;
    }
    return blk;
}

AstNode *p_parse_var_decl(Parser *p, int is_const) {
    int line = p->prev.line, col = p->prev.col;
    if (!p_expect(p, TOKEN_IDENT, "expected variable name")) return NULL;
    char *name = ast_strdup(p->prev.start, p->prev.length);
    char *type_name = NULL;
    if (p_match(p, TOKEN_COLON)) {
        if (!p_expect(p, TOKEN_IDENT, "expected type name after ':'")) {
            free(name);
            return NULL;
        }
        type_name = ast_strdup(p->prev.start, p->prev.length);
        if (p_match(p, TOKEN_LT)) {
            while (!p_check(p, TOKEN_GT) && !p_check(p, TOKEN_EOF)) p_advance(p);
            p_expect(p, TOKEN_GT, "expected '>' closing generic type");
        }
    }
    if (!p_expect(p, TOKEN_ASSIGN, is_const ? "const declaration requires '='" : "expected '=' after variable name")) {
        free(name);
        free(type_name);
        return NULL;
    }
    AstNode *init = p_parse_expr(p);
    if (!init || !p_expect(p, TOKEN_SEMI, "expected ';' after variable declaration")) {
        free(name);
        free(type_name);
        ast_free(init);
        return NULL;
    }
    AstNode *n = ast_new(AST_VAR_DECL, line, col);
    if (!n) { free(name); free(type_name); ast_free(init); return NULL; }
    n->as.var_decl.is_const = is_const;
    n->as.var_decl.name = name;
    n->as.var_decl.type_name = type_name;
    n->as.var_decl.init = init;
    return n;
}

AstNode *p_parse_if(Parser *p) {
    int line = p->prev.line, col = p->prev.col;
    if (!p_expect(p, TOKEN_LPAREN, "expected '(' after 'if'")) return NULL;
    AstNode *cond = p_parse_expr(p);
    if (!cond || !p_expect(p, TOKEN_RPAREN, "expected ')' after if condition")) {
        ast_free(cond);
        return NULL;
    }
    AstNode *then_b = p_parse_stmt(p);
    if (!then_b) { ast_free(cond); return NULL; }
    AstNode *else_b = NULL;
    if (p_match(p, TOKEN_ELSE)) {
        else_b = p_parse_stmt(p);
        if (!else_b) { ast_free(cond); ast_free(then_b); return NULL; }
    }
    AstNode *n = ast_new(AST_IF, line, col);
    if (!n) { ast_free(cond); ast_free(then_b); ast_free(else_b); return NULL; }
    n->as.if_s.cond = cond;
    n->as.if_s.then_b = then_b;
    n->as.if_s.else_b = else_b;
    return n;
}

static int case_terminates(const AstList *body) {
    if (body->count == 0) return 1;
    AstKind k = body->items[body->count - 1]->kind;
    return k == AST_BREAK || k == AST_RETURN || k == AST_THROW || k == AST_CONTINUE;
}

AstNode *p_parse_switch(Parser *p) {
    int line = p->prev.line, col = p->prev.col;
    if (!p_expect(p, TOKEN_LPAREN, "expected '(' after 'switch'")) return NULL;
    AstNode *expr = p_parse_expr(p);
    if (!expr || !p_expect(p, TOKEN_RPAREN, "expected ')' after switch expression") ||
        !p_expect(p, TOKEN_LBRACE, "expected '{' after switch header")) {
        ast_free(expr);
        return NULL;
    }
    AstNode *sw = ast_new(AST_SWITCH, line, col);
    if (!sw) { ast_free(expr); return NULL; }
    sw->as.switch_s.expr = expr;
    p->switch_depth++;
    while (!p->had_error && !p_check(p, TOKEN_RBRACE) && !p_check(p, TOKEN_EOF)) {
        if (p_match(p, TOKEN_CASE)) {
            int cline = p->prev.line, ccol = p->prev.col;
            AstNode *val = p_parse_expr(p);
            if (!val || !p_expect(p, TOKEN_COLON, "expected ':' after case value")) {
                ast_free(val);
                break;
            }
            if (is_const_case_dup(sw, val)) {
                p_error(p, DIAG_SYNTAX, cline, ccol, "duplicate case value in switch");
                ast_free(val);
                break;
            }
            AstList body = {0};
            while (!p->had_error && !p_check(p, TOKEN_CASE) && !p_check(p, TOKEN_DEFAULT) &&
                   !p_check(p, TOKEN_RBRACE) && !p_check(p, TOKEN_EOF)) {
                AstNode *s = p_parse_stmt(p);
                if (!s || ast_list_push(&body, s) != 0) { ast_free(s); ast_list_free(&body); break; }
            }
            if (!p->had_error && !case_terminates(&body)) {
                p_error(p, DIAG_SYNTAX, cline, ccol, "non-empty switch case must end with 'break'");
                ast_free(val);
                ast_list_free(&body);
                break;
            }
            if (sw->as.switch_s.case_count >= sw->as.switch_s.case_cap) {
                size_t ncap = sw->as.switch_s.case_cap == 0 ? 4 : sw->as.switch_s.case_cap * 2;
                AstCase *tmp = realloc(sw->as.switch_s.cases, ncap * sizeof(*tmp));
                if (!tmp) { ast_free(val); ast_list_free(&body); break; }
                sw->as.switch_s.cases = tmp;
                sw->as.switch_s.case_cap = ncap;
            }
            sw->as.switch_s.cases[sw->as.switch_s.case_count].value = val;
            sw->as.switch_s.cases[sw->as.switch_s.case_count].body = body;
            sw->as.switch_s.case_count++;
        } else if (p_match(p, TOKEN_DEFAULT)) {
            if (sw->as.switch_s.has_def) {
                p_error(p, DIAG_SYNTAX, p->prev.line, p->prev.col, "duplicate 'default' clause in switch");
                break;
            }
            if (!p_expect(p, TOKEN_COLON, "expected ':' after 'default'")) break;
            sw->as.switch_s.has_def = 1;
            while (!p->had_error && !p_check(p, TOKEN_CASE) && !p_check(p, TOKEN_DEFAULT) &&
                   !p_check(p, TOKEN_RBRACE) && !p_check(p, TOKEN_EOF)) {
                AstNode *s = p_parse_stmt(p);
                if (!s || ast_list_push(&sw->as.switch_s.def_body, s) != 0) { ast_free(s); break; }
            }
        } else {
            p_error(p, DIAG_SYNTAX, p->curr.line, p->curr.col, "expected 'case' or 'default' in switch");
            break;
        }
    }
    p->switch_depth--;
    if (p->had_error || !p_expect(p, TOKEN_RBRACE, "expected '}' to close switch")) {
        ast_free(sw);
        return NULL;
    }
    return sw;
}

AstNode *p_parse_while(Parser *p) {
    int line = p->prev.line, col = p->prev.col;
    if (!p_expect(p, TOKEN_LPAREN, "expected '(' after 'while'")) return NULL;
    AstNode *cond = p_parse_expr(p);
    if (!cond || !p_expect(p, TOKEN_RPAREN, "expected ')' after while condition")) { ast_free(cond); return NULL; }
    p->loop_depth++;
    AstNode *body = p_parse_stmt(p);
    p->loop_depth--;
    if (!body) { ast_free(cond); return NULL; }
    AstNode *n = ast_new(AST_WHILE, line, col);
    if (!n) { ast_free(cond); ast_free(body); return NULL; }
    n->as.loop.cond = cond;
    n->as.loop.body = body;
    return n;
}

AstNode *p_parse_do_while(Parser *p) {
    int line = p->prev.line, col = p->prev.col;
    p->loop_depth++;
    AstNode *body = p_parse_stmt(p);
    p->loop_depth--;
    if (!body || !p_expect(p, TOKEN_WHILE, "expected 'while' after do body") ||
        !p_expect(p, TOKEN_LPAREN, "expected '(' after 'while'")) { ast_free(body); return NULL; }
    AstNode *cond = p_parse_expr(p);
    if (!cond || !p_expect(p, TOKEN_RPAREN, "expected ')' after do-while condition") ||
        !p_expect(p, TOKEN_SEMI, "expected ';' after do-while statement")) {
        ast_free(body); ast_free(cond); return NULL;
    }
    AstNode *n = ast_new(AST_DO_WHILE, line, col);
    if (!n) { ast_free(body); ast_free(cond); return NULL; }
    n->as.loop.body = body;
    n->as.loop.cond = cond;
    return n;
}

AstNode *p_parse_for(Parser *p) {
    int line = p->prev.line, col = p->prev.col;
    if (!p_expect(p, TOKEN_LPAREN, "expected '(' after 'for'")) return NULL;
    AstNode *init = NULL, *cond = NULL, *update = NULL;
    if (p_match(p, TOKEN_SEMI)) {
        init = NULL;
    } else if (p_match(p, TOKEN_LET)) {
        init = p_parse_var_decl(p, 0);
    } else {
        AstNode *e = p_parse_expr(p);
        if (!e || !p_expect(p, TOKEN_SEMI, "expected ';' after for init")) { ast_free(e); return NULL; }
        init = ast_new(AST_EXPR_STMT, e->line, e->col);
        if (init) init->as.expr_stmt = e; else ast_free(e);
    }
    if (p->had_error) { ast_free(init); return NULL; }
    if (!p_check(p, TOKEN_SEMI)) {
        cond = p_parse_expr(p);
        if (!cond) { ast_free(init); return NULL; }
    }
    if (!p_expect(p, TOKEN_SEMI, "expected ';' after for condition")) { ast_free(init); ast_free(cond); return NULL; }
    if (!p_check(p, TOKEN_RPAREN)) {
        update = p_parse_expr(p);
        if (!update) { ast_free(init); ast_free(cond); return NULL; }
    }
    if (!p_expect(p, TOKEN_RPAREN, "expected ')' after for clauses")) {
        ast_free(init); ast_free(cond); ast_free(update); return NULL;
    }
    p->loop_depth++;
    AstNode *body = p_parse_stmt(p);
    p->loop_depth--;
    if (!body) { ast_free(init); ast_free(cond); ast_free(update); return NULL; }
    AstNode *n = ast_new(AST_FOR, line, col);
    if (!n) { ast_free(init); ast_free(cond); ast_free(update); ast_free(body); return NULL; }
    n->as.for_s.init = init;
    n->as.for_s.cond = cond;
    n->as.for_s.update = update;
    n->as.for_s.body = body;
    return n;
}
