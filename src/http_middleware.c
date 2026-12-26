#include "array.h"
#include "http.h"
#include "map.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *dup_mw(const char *s) {
    size_t n = strlen(s);
    char *c = malloc(n + 1);
    if (!c) return NULL;
    memcpy(c, s, n + 1);
    return c;
}

int http_server_add_mw(HttpServerState *srv, const char *phase, const char *handler) {
    if (!srv || !phase || !handler || handler[0] == '\0') return -1;
    char ***list = NULL;
    size_t *cnt = NULL;
    if (strcmp(phase, "before") == 0) { list = &srv->before_mws; cnt = &srv->before_count; }
    else if (strcmp(phase, "after") == 0) { list = &srv->after_mws; cnt = &srv->after_count; }
    else return -1;
    char **tmp = realloc(*list, (*cnt + 1) * sizeof(char *));
    if (!tmp) return -1;
    *list = tmp;
    (*list)[*cnt] = dup_mw(handler);
    if (!(*list)[*cnt]) return -1;
    (*cnt)++;
    return 0;
}

int http_server_set_cors(HttpServerState *srv, const char *origin) {
    if (!srv || !origin || !http_header_is_safe(origin)) return -1;
    free(srv->cors_origin);
    srv->cors_origin = dup_mw(origin);
    return srv->cors_origin ? 0 : -1;
}

int http_mw_run_before(EvalContext *ctx, const HttpServerState *srv, ZValue *req_arg,
                       int *short_circuit, ZValue *out_res, Diagnostic *err) {
    *short_circuit = 0;
    for (size_t i = 0; i < srv->before_count; i++) {
        ZValue res = value_null();
        Diagnostic m_err;
        diag_clear(&m_err);
        int rc = eval_call_by_name(ctx, srv->before_mws[i], req_arg, 1, &res, &m_err, 0, 0);
        ctx->ctrl = CTRL_NONE;
        value_free(&ctx->pending_err);
        if (rc != 0) {
            value_free(&res);
            if (err) *err = m_err;
            return -1;
        }
        if (res.kind == TYPE_MAP && res.as.map && map_has(res.as.map, "status")) {
            *short_circuit = 1;
            *out_res = res;
            return 0;
        }
        value_free(&res);
    }
    return 0;
}

int http_mw_run_after(EvalContext *ctx, const HttpServerState *srv, ZValue *req_arg,
                      ZValue *res, Diagnostic *err) {
    for (size_t i = 0; i < srv->after_count; i++) {
        ZValue args[2];
        args[0] = value_clone(req_arg);
        args[1] = value_clone(res);
        ZValue out = value_null();
        Diagnostic m_err;
        diag_clear(&m_err);
        int rc = eval_call_by_name(ctx, srv->after_mws[i], args, 2, &out, &m_err, 0, 0);
        value_free(&args[0]);
        value_free(&args[1]);
        ctx->ctrl = CTRL_NONE;
        value_free(&ctx->pending_err);
        if (rc != 0) {
            value_free(&out);
            if (err) *err = m_err;
            return -1;
        }
        if (out.kind == TYPE_MAP && out.as.map && (map_has(out.as.map, "status") || map_has(out.as.map, "body") || map_has(out.as.map, "headers"))) {
            value_free(res);
            *res = out;
        } else {
            value_free(&out);
        }
    }
    return 0;
}

int http_build_extra_headers(const HttpServerState *srv, const ZValue *res,
                             char *buf, size_t buf_size, Diagnostic *err) {
    buf[0] = '\0';
    size_t used = 0;
    if (srv->cors_origin && srv->cors_origin[0] != '\0') {
        if (!http_header_is_safe(srv->cors_origin)) {
            diag_set(err, DIAG_RUNTIME, "<http>", 0, 0, "unsafe CORS origin header");
            return -1;
        }
        int n = snprintf(buf + used, buf_size - used,
                         "Access-Control-Allow-Origin: %s\r\n"
                         "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n"
                         "Access-Control-Allow-Headers: Content-Type, Authorization, X-Api-Key\r\n",
                         srv->cors_origin);
        if (n < 0 || (size_t)n >= buf_size - used) return -1;
        used += (size_t)n;
    }
    if (res && res->kind == TYPE_MAP && res->as.map && map_has(res->as.map, "headers")) {
        ZValue hv = value_null();
        map_get(res->as.map, "headers", &hv);
        if (hv.kind == TYPE_MAP && hv.as.map) {
            ZArray *ks = map_keys(hv.as.map);
            for (size_t i = 0; i < ks->len; i++) {
                const char *k = ks->items[i].as.str->data;
                ZValue vv = value_null();
                map_get(hv.as.map, k, &vv);
                const char *vs = (vv.kind == TYPE_STRING && vv.as.str) ? vv.as.str->data : "";
                if (!http_header_is_safe(k) || !http_header_is_safe(vs)) {
                    value_free(&vv);
                    array_free(ks);
                    value_free(&hv);
                    diag_set(err, DIAG_RUNTIME, "<http>", 0, 0, "CRLF detected in response header");
                    return -1;
                }
                int n = snprintf(buf + used, buf_size - used, "%s: %s\r\n", k, vs);
                value_free(&vv);
                if (n < 0 || (size_t)n >= buf_size - used) {
                    array_free(ks);
                    value_free(&hv);
                    return -1;
                }
                used += (size_t)n;
            }
            array_free(ks);
        }
        value_free(&hv);
    }
    return 0;
}
