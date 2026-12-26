#include "builtins.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int builtin_io_call(EvalContext *ctx, const char *name, const ZValue *args, size_t argc,
                    int *handled, ZValue *out, Diagnostic *err, int line, int col) {
    (void)ctx;
    int is_print = (strcmp(name, "print") == 0);
    int is_println = (strcmp(name, "println") == 0);
    if (is_print || is_println) {
        *handled = 1;
        for (size_t i = 0; i < argc; i++) {
            if (i > 0) fputc(' ', stdout);
            char *s = value_to_cstr(&args[i]);
            if (s) {
                fputs(s, stdout);
                free(s);
            }
        }
        if (is_println) fputc('\n', stdout);
        fflush(stdout);
        *out = value_void();
        return 0;
    }
    if (strcmp(name, "assert") == 0) {
        *handled = 1;
        if (argc < 1 || argc > 2 || args[0].kind != TYPE_BOOL) {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col,
                     "assert expects (bool[, string])");
            return -1;
        }
        if (!args[0].as.bool_val) {
            const char *msg = "assertion failed";
            if (argc == 2 && args[1].kind == TYPE_STRING && args[1].as.str) {
                msg = args[1].as.str->data;
            }
            diag_set(err, DIAG_RUNTIME, ctx->current_file, line, col, "%s", msg);
            return -1;
        }
        *out = value_bool(1);
        return 0;
    }
    return 0;
}

int builtin_dispatch(EvalContext *ctx, const char *name, const ZValue *args, size_t argc,
                     ZValue *out, Diagnostic *err, int line, int col) {
    int handled = 0;
    int rc = builtin_io_call(ctx, name, args, argc, &handled, out, err, line, col);
    if (handled) return rc;
    rc = builtin_stdin_call(ctx, name, args, argc, &handled, out, err, line, col);
    if (handled) return rc;
    rc = builtin_std_call(ctx, name, args, argc, &handled, out, err, line, col);
    if (handled) return rc;
    rc = builtin_fs_call(ctx, name, args, argc, &handled, out, err, line, col);
    if (handled) return rc;
    rc = builtin_time_call(ctx, name, args, argc, &handled, out, err, line, col);
    if (handled) return rc;
    rc = builtin_path_call(ctx, name, args, argc, &handled, out, err, line, col);
    if (handled) return rc;
    rc = builtin_match_call(ctx, name, args, argc, &handled, out, err, line, col);
    if (handled) return rc;
    rc = builtin_http_call(ctx, name, args, argc, &handled, out, err, line, col);
    if (handled) return rc;
    rc = builtin_http_client_call(ctx, name, args, argc, &handled, out, err, line, col);
    if (handled) return rc;
    rc = builtin_db_call(ctx, name, args, argc, &handled, out, err, line, col);
    if (handled) return rc;

    diag_set(err, DIAG_RUNTIME, ctx->current_file, line, col, "unknown function '%s'", name);
    return -1;
}
