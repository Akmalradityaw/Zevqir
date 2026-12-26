#ifndef ZEVQIR_CLOSURE_H
#define ZEVQIR_CLOSURE_H

#include <stddef.h>
#include "ast.h"
#include "value.h"

typedef struct ZCell {
    size_t refcount;
    ZValue val;
} ZCell;

typedef struct {
    char *name;
    ZTypeKind declared_type;
    int is_const;
    ZCell *cell;
} ZCapture;

struct ZClosure {
    size_t refcount;
    const AstNode *decl; /* AST_FN_EXPR or AST_FN_DECL (borrowed from AST) */
    ZCapture *caps;
    size_t cap_count;
    /* Optional bytecode closure index for VM */
    int is_bc;
    size_t bc_func_idx;
};

ZCell *zcell_new(ZValue initial);
ZCell *zcell_retain(ZCell *c);
void zcell_release(ZCell *c);

ZClosure *zclosure_new_ast(const AstNode *decl);
ZClosure *zclosure_retain(ZClosure *cl);
void zclosure_release(ZClosure *cl);
int zclosure_add_cap(ZClosure *cl, const char *name, ZTypeKind t, int is_const, ZCell *cell);

#endif /* ZEVQIR_CLOSURE_H */
