#ifndef ZEVQIR_BUILTINS_H
#define ZEVQIR_BUILTINS_H

#include <stddef.h>
#include "eval.h"

int builtin_dispatch(EvalContext *ctx, const char *name, const ZValue *args, size_t argc,
                     ZValue *out, Diagnostic *err, int line, int col);
int builtin_io_call(EvalContext *ctx, const char *name, const ZValue *args, size_t argc,
                    int *handled, ZValue *out, Diagnostic *err, int line, int col);
int builtin_stdin_call(EvalContext *ctx, const char *name, const ZValue *args, size_t argc,
                       int *handled, ZValue *out, Diagnostic *err, int line, int col);
int builtin_std_call(EvalContext *ctx, const char *name, const ZValue *args, size_t argc,
                     int *handled, ZValue *out, Diagnostic *err, int line, int col);
int builtin_fs_call(EvalContext *ctx, const char *name, const ZValue *args, size_t argc,
                    int *handled, ZValue *out, Diagnostic *err, int line, int col);
int builtin_http_call(EvalContext *ctx, const char *name, const ZValue *args, size_t argc,
                      int *handled, ZValue *out, Diagnostic *err, int line, int col);

#endif /* ZEVQIR_BUILTINS_H */
