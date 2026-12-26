#ifndef ZEVQIR_BC_INTERNAL_H
#define ZEVQIR_BC_INTERNAL_H

#include "bytecode.h"

typedef struct {
    char *name;
    int depth;
    int is_captured;
} BcLocal;

typedef struct {
    size_t breaks[32];
    int break_cnt;
    size_t conts[32];
    int cont_cnt;
    size_t loop_start;
    int scope_depth;
} BcLoopCtx;

typedef struct BcCompiler {
    struct BcCompiler *enclosing;
    BcChunk *chunk;
    size_t func_idx;
    uint16_t file_idx;
    BcLocal locals[256];
    int local_count;
    BcUpvalDesc upvals[256];
    int upval_count;
    int scope_depth;
    BcLoopCtx loops[16];
    int loop_depth;
    const AstNode *finally_stack[16];
    int finally_depth;
    int in_finally;
    Diagnostic *err;
    const char *file;
} BcCompiler;

int bc_comp_expr(BcCompiler *c, const AstNode *n);
int bc_comp_stmt(BcCompiler *c, const AstNode *n);
int bc_comp_func(BcCompiler *enclosing, const AstNode *decl, int is_expr, size_t *out_func_idx);

#endif /* ZEVQIR_BC_INTERNAL_H */
