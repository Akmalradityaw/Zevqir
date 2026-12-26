#ifndef ZEVQIR_AST_H
#define ZEVQIR_AST_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include "token.h"

typedef struct AstNode AstNode;

typedef struct {
    AstNode **items;
    size_t count;
    size_t cap;
} AstList;

typedef struct {
    char *name;
    char *type_name;
} AstParam;

typedef struct {
    AstNode *value;
    AstList body;
} AstCase;

typedef enum {
    AST_INT,
    AST_FLOAT,
    AST_STRING,
    AST_CHAR,
    AST_BOOL,
    AST_NULL,
    AST_IDENT,
    AST_UNARY,
    AST_BINARY,
    AST_TERNARY,
    AST_CAST,
    AST_ASSIGN,
    AST_CALL,
    AST_ARRAY,
    AST_MAP,
    AST_INDEX,
    AST_MEMBER,
    AST_STRUCT_LIT,
    AST_VAR_DECL,
    AST_EXPR_STMT,
    AST_BLOCK,
    AST_IF,
    AST_SWITCH,
    AST_WHILE,
    AST_DO_WHILE,
    AST_FOR,
    AST_BREAK,
    AST_CONTINUE,
    AST_RETURN,
    AST_THROW,
    AST_TRY,
    AST_FN_DECL,
    AST_FN_EXPR,
    AST_STRUCT_DECL,
    AST_IMPORT
} AstKind;

typedef struct {
    char *key;
    AstNode *val;
} AstKv;

struct AstNode {
    AstKind kind;
    int line;
    int col;
    union {
        int64_t int_val;
        double float_val;
        int bool_val;
        char char_val;
        char *str_val;
        struct { TokenType op; AstNode *right; } unary;
        struct { TokenType op; AstNode *left; AstNode *right; } binary;
        struct { AstNode *cond; AstNode *then_e; AstNode *else_e; } ternary;
        struct { AstNode *expr; char *type_name; } cast;
        struct { TokenType op; AstNode *target; AstNode *value; } assign;
        struct { AstNode *callee; AstList args; } call;
        AstList array_items;
        struct { AstKv *items; size_t count; size_t cap; } map_items;
        struct { AstNode *object; AstNode *index; } index;
        struct { AstNode *object; char *field; } member;
        struct { char *name; AstKv *fields; size_t count; size_t cap; } struct_lit;
        struct { int is_const; char *name; char *type_name; AstNode *init; } var_decl;
        AstNode *expr_stmt;
        AstList block;
        struct { AstNode *cond; AstNode *then_b; AstNode *else_b; } if_s;
        struct { AstNode *expr; AstCase *cases; size_t case_count; size_t case_cap; AstList def_body; int has_def; } switch_s;
        struct { AstNode *cond; AstNode *body; } loop;
        struct { AstNode *init; AstNode *cond; AstNode *update; AstNode *body; } for_s;
        AstNode *ret_expr;
        AstNode *throw_expr;
        struct { AstNode *try_b; char *catch_var; AstNode *catch_b; AstNode *finally_b; } try_s;
        struct { char *name; AstParam *params; size_t pcount; char *ret_type; AstNode *body; } fn_decl;
        struct { char *name; AstParam *fields; size_t fcount; AstList methods; } struct_decl;
        char *import_path;
    } as;
};

typedef struct {
    AstList stmts;
} AstProgram;

char *ast_strdup(const char *s, size_t len);
AstNode *ast_new(AstKind kind, int line, int col);
int ast_list_push(AstList *list, AstNode *node);
void ast_list_free(AstList *list);
void ast_free(AstNode *node);
void ast_program_free(AstProgram *prog);
void ast_dump(FILE *out, const AstProgram *prog);

#endif /* ZEVQIR_AST_H */
