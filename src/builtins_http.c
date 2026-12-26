#include "builtins.h"
#include "http.h"

#include <stdlib.h>
#include <string.h>

static HttpServerState g_srv = {0};

int builtin_http_call(EvalContext *ctx, const char *name, const ZValue *args, size_t argc,
                      int *handled, ZValue *out, Diagnostic *err, int line, int col) {
    if (strcmp(name, "http_route") == 0) {
        *handled = 1;
        if (argc != 3 || args[0].kind != TYPE_STRING || args[1].kind != TYPE_STRING || args[2].kind != TYPE_STRING) {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col,
                     "http_route expects (method, path, handler_name)");
            return -1;
        }
        if (http_server_add_route(&g_srv, args[0].as.str->data, args[1].as.str->data, args[2].as.str->data) != 0) {
            diag_set(err, DIAG_RUNTIME, ctx->current_file, line, col, "failed to register route");
            return -1;
        }
        *out = value_bool(1);
        return 0;
    }
    if (strcmp(name, "http_use") == 0) {
        *handled = 1;
        if (argc != 2 || args[0].kind != TYPE_STRING || args[1].kind != TYPE_STRING) {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col,
                     "http_use expects (phase: \"before\"|\"after\", handler_name)");
            return -1;
        }
        if (http_server_add_mw(&g_srv, args[0].as.str->data, args[1].as.str->data) != 0) {
            diag_set(err, DIAG_RUNTIME, ctx->current_file, line, col,
                     "invalid middleware phase or handler");
            return -1;
        }
        *out = value_bool(1);
        return 0;
    }
    if (strcmp(name, "http_cors") == 0) {
        *handled = 1;
        if (argc != 1 || args[0].kind != TYPE_STRING) {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col,
                     "http_cors expects (origin: string)");
            return -1;
        }
        if (http_server_set_cors(&g_srv, args[0].as.str->data) != 0) {
            diag_set(err, DIAG_RUNTIME, ctx->current_file, line, col,
                     "unsafe CORS origin header");
            return -1;
        }
        *out = value_bool(1);
        return 0;
    }
    if (strcmp(name, "http_serve") == 0) {
        *handled = 1;
        if (argc != 1 || args[0].kind != TYPE_INT) {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "http_serve expects (port: int)");
            return -1;
        }
        int rc = http_serve_run(ctx, &g_srv, (int)args[0].as.int_val, err);
        http_server_reset(&g_srv);
        *out = value_void();
        return rc;
    }
    return 0;
}
