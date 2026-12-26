#include "parser.h"

#include <stdlib.h>
#include <string.h>

static int parse_param_list(Parser *p, AstParam **out_params, size_t *out_count) {
    AstParam *params = NULL;
    size_t count = 0, cap = 0;
    if (!p_check(p, TOKEN_RPAREN)) {
        do {
            if (!p_expect(p, TOKEN_IDENT, "expected parameter name")) goto fail;
            char *pname = ast_strdup(p->prev.start, p->prev.length);
            char *ptype = NULL;
            if (p_match(p, TOKEN_COLON)) {
                if (!p_expect(p, TOKEN_IDENT, "expected parameter type")) { free(pname); goto fail; }
                ptype = ast_strdup(p->prev.start, p->prev.length);
            }
            if (count >= cap) {
                size_t ncap = cap == 0 ? 4 : cap * 2;
                AstParam *tmp = realloc(params, ncap * sizeof(*tmp));
                if (!tmp) { free(pname); free(ptype); goto fail; }
                params = tmp;
                cap = ncap;
            }
            params[count].name = pname;
            params[count].type_name = ptype;
            count++;
        } while (p_match(p, TOKEN_COMMA));
    }
    if (!p_expect(p, TOKEN_RPAREN, "expected ')' after parameter list")) goto fail;
    *out_params = params;
    *out_count = count;
    return 0;
fail:
    for (size_t i = 0; i < count; i++) { free(params[i].name); free(params[i].type_name); }
    free(params);
    return -1;
}

AstNode *p_parse_fn(Parser *p) {
    int line = p->prev.line, col = p->prev.col;
    if (!p_expect(p, TOKEN_IDENT, "expected function name")) return NULL;
    char *name = ast_strdup(p->prev.start, p->prev.length);
    if (!p_expect(p, TOKEN_LPAREN, "expected '(' after function name")) { free(name); return NULL; }
    AstParam *params = NULL;
    size_t pcount = 0;
    if (parse_param_list(p, &params, &pcount) != 0) { free(name); return NULL; }
    char *ret_type = NULL;
    if (p_match(p, TOKEN_ARROW)) {
        if (!p_expect(p, TOKEN_IDENT, "expected return type after '->'")) {
            for (size_t i = 0; i < pcount; i++) { free(params[i].name); free(params[i].type_name); }
            free(params); free(name); return NULL;
        }
        ret_type = ast_strdup(p->prev.start, p->prev.length);
    }
    if (!p_expect(p, TOKEN_LBRACE, "expected '{' before function body")) {
        for (size_t i = 0; i < pcount; i++) { free(params[i].name); free(params[i].type_name); }
        free(params); free(ret_type); free(name); return NULL;
    }
    int saved_loop = p->loop_depth, saved_sw = p->switch_depth;
    p->loop_depth = 0;
    p->switch_depth = 0;
    p->fn_depth++;
    AstNode *body = p_parse_block(p);
    p->fn_depth--;
    p->loop_depth = saved_loop;
    p->switch_depth = saved_sw;
    if (!body) {
        for (size_t i = 0; i < pcount; i++) { free(params[i].name); free(params[i].type_name); }
        free(params); free(ret_type); free(name); return NULL;
    }
    AstNode *n = ast_new(AST_FN_DECL, line, col);
    if (!n) {
        ast_free(body);
        for (size_t i = 0; i < pcount; i++) { free(params[i].name); free(params[i].type_name); }
        free(params); free(ret_type); free(name); return NULL;
    }
    n->as.fn_decl.name = name;
    n->as.fn_decl.params = params;
    n->as.fn_decl.pcount = pcount;
    n->as.fn_decl.ret_type = ret_type;
    n->as.fn_decl.body = body;
    return n;
}

AstNode *p_parse_fn_expr(Parser *p) {
    int line = p->prev.line, col = p->prev.col;
    if (!p_expect(p, TOKEN_LPAREN, "expected '(' after 'fn'")) return NULL;
    AstParam *params = NULL;
    size_t pcount = 0;
    if (parse_param_list(p, &params, &pcount) != 0) return NULL;
    char *ret_type = NULL;
    if (p_match(p, TOKEN_ARROW)) {
        if (!p_expect(p, TOKEN_IDENT, "expected return type after '->'")) {
            for (size_t i = 0; i < pcount; i++) { free(params[i].name); free(params[i].type_name); }
            free(params); return NULL;
        }
        ret_type = ast_strdup(p->prev.start, p->prev.length);
    }
    if (!p_expect(p, TOKEN_LBRACE, "expected '{' before function body")) {
        for (size_t i = 0; i < pcount; i++) { free(params[i].name); free(params[i].type_name); }
        free(params); free(ret_type); return NULL;
    }
    int saved_loop = p->loop_depth, saved_sw = p->switch_depth;
    p->loop_depth = 0;
    p->switch_depth = 0;
    p->fn_depth++;
    AstNode *body = p_parse_block(p);
    p->fn_depth--;
    p->loop_depth = saved_loop;
    p->switch_depth = saved_sw;
    if (!body) {
        for (size_t i = 0; i < pcount; i++) { free(params[i].name); free(params[i].type_name); }
        free(params); free(ret_type); return NULL;
    }
    AstNode *n = ast_new(AST_FN_EXPR, line, col);
    if (!n) {
        ast_free(body);
        for (size_t i = 0; i < pcount; i++) { free(params[i].name); free(params[i].type_name); }
        free(params); free(ret_type); return NULL;
    }
    n->as.fn_decl.name = ast_strdup("<anon>", 6);
    n->as.fn_decl.params = params;
    n->as.fn_decl.pcount = pcount;
    n->as.fn_decl.ret_type = ret_type;
    n->as.fn_decl.body = body;
    return n;
}

AstNode *p_parse_struct(Parser *p) {
    int line = p->prev.line, col = p->prev.col;
    if (!p_expect(p, TOKEN_IDENT, "expected struct name")) return NULL;
    char *name = ast_strdup(p->prev.start, p->prev.length);
    if (!p_expect(p, TOKEN_LBRACE, "expected '{' after struct name")) { free(name); return NULL; }
    AstNode *st = ast_new(AST_STRUCT_DECL, line, col);
    if (!st) { free(name); return NULL; }
    st->as.struct_decl.name = name;
    size_t fcap = 0;
    while (!p->had_error && !p_check(p, TOKEN_RBRACE) && !p_check(p, TOKEN_EOF)) {
        if (p_match(p, TOKEN_FN)) {
            AstNode *m = p_parse_fn(p);
            if (!m || ast_list_push(&st->as.struct_decl.methods, m) != 0) { ast_free(m); ast_free(st); return NULL; }
        } else if (p_expect(p, TOKEN_IDENT, "expected field name or method in struct")) {
            char *fname = ast_strdup(p->prev.start, p->prev.length);
            for (size_t i = 0; i < st->as.struct_decl.fcount; i++) {
                if (strcmp(st->as.struct_decl.fields[i].name, fname) == 0) {
                    p_error(p, DIAG_SYNTAX, p->prev.line, p->prev.col, "duplicate struct field '%s'", fname);
                    free(fname); ast_free(st); return NULL;
                }
            }
            if (!p_expect(p, TOKEN_COLON, "expected ':' after field name") ||
                !p_expect(p, TOKEN_IDENT, "expected field type")) { free(fname); ast_free(st); return NULL; }
            char *ftype = ast_strdup(p->prev.start, p->prev.length);
            if (!p_expect(p, TOKEN_SEMI, "expected ';' after struct field")) { free(fname); free(ftype); ast_free(st); return NULL; }
            if (st->as.struct_decl.fcount >= fcap) {
                size_t ncap = fcap == 0 ? 4 : fcap * 2;
                AstParam *tmp = realloc(st->as.struct_decl.fields, ncap * sizeof(*tmp));
                if (!tmp) { free(fname); free(ftype); ast_free(st); return NULL; }
                st->as.struct_decl.fields = tmp;
                fcap = ncap;
            }
            st->as.struct_decl.fields[st->as.struct_decl.fcount].name = fname;
            st->as.struct_decl.fields[st->as.struct_decl.fcount].type_name = ftype;
            st->as.struct_decl.fcount++;
        } else {
            ast_free(st);
            return NULL;
        }
    }
    if (!p_expect(p, TOKEN_RBRACE, "expected '}' to close struct")) { ast_free(st); return NULL; }
    return st;
}

AstNode *p_parse_try(Parser *p) {
    int line = p->prev.line, col = p->prev.col;
    if (!p_expect(p, TOKEN_LBRACE, "expected '{' after 'try'")) return NULL;
    AstNode *try_b = p_parse_block(p);
    if (!try_b) return NULL;
    char *catch_var = NULL;
    AstNode *catch_b = NULL, *finally_b = NULL;
    if (p_match(p, TOKEN_CATCH)) {
        if (!p_expect(p, TOKEN_LPAREN, "expected '(' after 'catch'") ||
            !p_expect(p, TOKEN_IDENT, "expected error variable name in catch")) {
            ast_free(try_b); return NULL;
        }
        catch_var = ast_strdup(p->prev.start, p->prev.length);
        if (!p_expect(p, TOKEN_RPAREN, "expected ')' after catch variable") ||
            !p_expect(p, TOKEN_LBRACE, "expected '{' before catch body")) {
            free(catch_var); ast_free(try_b); return NULL;
        }
        catch_b = p_parse_block(p);
        if (!catch_b) { free(catch_var); ast_free(try_b); return NULL; }
    }
    if (p_match(p, TOKEN_FINALLY)) {
        if (!p_expect(p, TOKEN_LBRACE, "expected '{' after 'finally'")) {
            free(catch_var); ast_free(catch_b); ast_free(try_b); return NULL;
        }
        finally_b = p_parse_block(p);
        if (!finally_b) { free(catch_var); ast_free(catch_b); ast_free(try_b); return NULL; }
    }
    if (!catch_b && !finally_b) {
        p_error(p, DIAG_SYNTAX, line, col, "'try' requires 'catch' or 'finally'");
        ast_free(try_b);
        return NULL;
    }
    AstNode *n = ast_new(AST_TRY, line, col);
    if (!n) { free(catch_var); ast_free(try_b); ast_free(catch_b); ast_free(finally_b); return NULL; }
    n->as.try_s.try_b = try_b;
    n->as.try_s.catch_var = catch_var;
    n->as.try_s.catch_b = catch_b;
    n->as.try_s.finally_b = finally_b;
    return n;
}

AstNode *p_parse_stmt(Parser *p) {
    if (p_match(p, TOKEN_LET)) return p_parse_var_decl(p, 0);
    if (p_match(p, TOKEN_CONST)) return p_parse_var_decl(p, 1);
    if (p_match(p, TOKEN_LBRACE)) return p_parse_block(p);
    if (p_match(p, TOKEN_IF)) return p_parse_if(p);
    if (p_match(p, TOKEN_SWITCH)) return p_parse_switch(p);
    if (p_match(p, TOKEN_WHILE)) return p_parse_while(p);
    if (p_match(p, TOKEN_DO)) return p_parse_do_while(p);
    if (p_match(p, TOKEN_FOR)) return p_parse_for(p);
    if (p_match(p, TOKEN_TRY)) return p_parse_try(p);
    if (p_match(p, TOKEN_FN)) return p_parse_fn(p);
    if (p_match(p, TOKEN_STRUCT)) return p_parse_struct(p);
    if (p_match(p, TOKEN_IMPORT)) {
        int line = p->prev.line, col = p->prev.col;
        if (!p_expect(p, TOKEN_STRING, "expected module path string after 'import'")) return NULL;
        char *path = NULL;
        if (p_unescape_string(p->prev.start, p->prev.length, &path, NULL) != 0) return NULL;
        if (!p_expect(p, TOKEN_SEMI, "expected ';' after import statement")) { free(path); return NULL; }
        AstNode *n = ast_new(AST_IMPORT, line, col);
        if (!n) { free(path); return NULL; }
        n->as.import_path = path;
        return n;
    }
    if (p_match(p, TOKEN_BREAK)) {
        int line = p->prev.line, col = p->prev.col;
        if (p->loop_depth == 0 && p->switch_depth == 0) {
            p_error(p, DIAG_SYNTAX, line, col, "'break' outside of loop or switch");
            return NULL;
        }
        if (!p_expect(p, TOKEN_SEMI, "expected ';' after 'break'")) return NULL;
        return ast_new(AST_BREAK, line, col);
    }
    if (p_match(p, TOKEN_CONTINUE)) {
        int line = p->prev.line, col = p->prev.col;
        if (p->loop_depth == 0) {
            p_error(p, DIAG_SYNTAX, line, col, "'continue' outside of loop");
            return NULL;
        }
        if (!p_expect(p, TOKEN_SEMI, "expected ';' after 'continue'")) return NULL;
        return ast_new(AST_CONTINUE, line, col);
    }
    if (p_match(p, TOKEN_RETURN)) {
        int line = p->prev.line, col = p->prev.col;
        AstNode *val = NULL;
        if (!p_check(p, TOKEN_SEMI)) {
            val = p_parse_expr(p);
            if (!val) return NULL;
        }
        if (!p_expect(p, TOKEN_SEMI, "expected ';' after 'return'")) { ast_free(val); return NULL; }
        AstNode *n = ast_new(AST_RETURN, line, col);
        if (!n) { ast_free(val); return NULL; }
        n->as.ret_expr = val;
        return n;
    }
    if (p_match(p, TOKEN_THROW)) {
        int line = p->prev.line, col = p->prev.col;
        AstNode *val = p_parse_expr(p);
        if (!val || !p_expect(p, TOKEN_SEMI, "expected ';' after 'throw'")) { ast_free(val); return NULL; }
        AstNode *n = ast_new(AST_THROW, line, col);
        if (!n) { ast_free(val); return NULL; }
        n->as.throw_expr = val;
        return n;
    }
    AstNode *e = p_parse_expr(p);
    if (!e) return NULL;
    if (!p_expect(p, TOKEN_SEMI, "expected ';' after expression")) { ast_free(e); return NULL; }
    AstNode *n = ast_new(AST_EXPR_STMT, e->line, e->col);
    if (!n) { ast_free(e); return NULL; }
    n->as.expr_stmt = e;
    return n;
}
