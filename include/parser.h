#ifndef ZEVQIR_PARSER_H
#define ZEVQIR_PARSER_H

#include "ast.h"
#include "diag.h"
#include "lexer.h"

#define ZEVQIR_MAX_PARSE_DEPTH 128

typedef struct {
    Lexer lexer;
    Token prev;
    Token curr;
    const char *file;
    Diagnostic *err;
    int had_error;
    int depth;
    int loop_depth;
    int switch_depth;
    int fn_depth;
} Parser;

int parser_parse_program(const char *source, const char *file, AstProgram *out, Diagnostic *err);

/* Internal parser helpers split across parser_*.c */
void p_advance(Parser *p);
int p_check(const Parser *p, TokenType t);
int p_match(Parser *p, TokenType t);
int p_expect(Parser *p, TokenType t, const char *msg);
void p_error(Parser *p, DiagKind kind, int line, int col, const char *fmt, ...);
int p_unescape_string(const char *src, size_t len, char **out, size_t *out_len);
int p_unescape_char(const char *src, size_t len, char *out);

AstNode *p_parse_expr(Parser *p);
AstNode *p_parse_stmt(Parser *p);
AstNode *p_parse_block(Parser *p);
AstNode *p_parse_var_decl(Parser *p, int is_const);
AstNode *p_parse_if(Parser *p);
AstNode *p_parse_switch(Parser *p);
AstNode *p_parse_while(Parser *p);
AstNode *p_parse_do_while(Parser *p);
AstNode *p_parse_for(Parser *p);
AstNode *p_parse_try(Parser *p);
AstNode *p_parse_fn(Parser *p);
AstNode *p_parse_fn_expr(Parser *p);
AstNode *p_parse_struct(Parser *p);

#endif /* ZEVQIR_PARSER_H */
