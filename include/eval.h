#ifndef ZEVQIR_EVAL_H
#define ZEVQIR_EVAL_H

#include <stddef.h>
#include "ast.h"
#include "diag.h"
#include "env.h"
#include "file_loader.h"
#include "struct_val.h"

#define ZEVQIR_MAX_CALL_DEPTH 256

typedef enum {
    CTRL_NONE = 0,
    CTRL_BREAK,
    CTRL_CONTINUE,
    CTRL_RETURN,
    CTRL_THROW
} ControlSignal;

typedef struct {
    char *name;
    const AstNode *decl;
} ZFunc;

typedef struct {
    ZFunc *items;
    size_t count;
    size_t cap;
} FuncTable;

typedef struct {
    const char *name;
    const char *file;
    int line;
} CallFrame;

typedef enum {
    MOD_LOADING = 0,
    MOD_LOADED
} ModuleState;

typedef struct {
    char *abs_path;
    SourceBuffer source;
    AstProgram prog;
    ModuleState state;
} ModuleEntry;

typedef struct {
    ModuleEntry *items;
    size_t count;
    size_t cap;
} ModuleCache;

typedef struct EvalContext {
    Env root_env;
    Env *env;
    FuncTable funcs;
    StructTable structs;
    ModuleCache modules;
    const char *current_file;
    ControlSignal ctrl;
    ZValue ret_val;
    ZValue pending_err;
    CallFrame frames[ZEVQIR_MAX_CALL_DEPTH];
    int call_depth;
    uint64_t steps;
    uint64_t max_steps;
    int http_debug;
} EvalContext;

void eval_ctx_init(EvalContext *ctx, const char *file);
void eval_ctx_free(EvalContext *ctx);
void eval_print_stacktrace(FILE *stream, const EvalContext *ctx);
void eval_raise_diag(EvalContext *ctx, const Diagnostic *err);
int eval_to_diag(const EvalContext *ctx, Diagnostic *out);

int eval_func_define(FuncTable *t, const char *name, const AstNode *decl);
const ZFunc *eval_func_lookup(const FuncTable *t, const char *name);

int eval_binary(const AstNode *node, TokenType op, const ZValue *l, const ZValue *r,
                ZValue *out, Diagnostic *err, const char *file);
int eval_unary(const AstNode *node, TokenType op, const ZValue *r,
               ZValue *out, Diagnostic *err, const char *file);

int eval_expr(EvalContext *ctx, const AstNode *node, ZValue *out, Diagnostic *err);
int eval_stmt(EvalContext *ctx, const AstNode *node, Diagnostic *err);
int eval_block(EvalContext *ctx, const AstList *stmts, Env *scope_env, Diagnostic *err);
int eval_call_fn(EvalContext *ctx, const AstNode *decl, ZInstance *self_inst,
                 const ZValue *args, size_t argc, ZValue *out, Diagnostic *err,
                 int call_line, int call_col);
int eval_call_closure(EvalContext *ctx, ZClosure *cl, const ZValue *args, size_t argc,
                      ZValue *out, Diagnostic *err, int call_line, int call_col);
int eval_call_by_name(EvalContext *ctx, const char *name, const ZValue *args, size_t argc,
                      ZValue *out, Diagnostic *err, int line, int col);
int eval_import(EvalContext *ctx, const char *rel_path, int line, int col, Diagnostic *err);
int eval_program(EvalContext *ctx, const AstProgram *prog, Diagnostic *err);

#endif /* ZEVQIR_EVAL_H */
