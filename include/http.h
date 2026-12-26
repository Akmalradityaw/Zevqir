#ifndef ZEVQIR_HTTP_H
#define ZEVQIR_HTTP_H

#include <stddef.h>
#include "eval.h"

#define ZEVQIR_HTTP_MAX_HEADER  (16U * 1024U)
#define ZEVQIR_HTTP_MAX_HEADERS 64U
#define ZEVQIR_HTTP_MAX_BODY    (4U * 1024U * 1024U)
#define ZEVQIR_HTTP_MAX_CONNS   256U
#define ZEVQIR_HTTP_IDLE_MS     5000

typedef struct {
    char method[16];
    char path[256];
    char query[512];
    char content_type[128];
    size_t content_length;
    ZMap *headers;
    ZMap *cookies;
    char *body;
    size_t body_len;
} HttpRequest;

typedef struct {
    char method[16];
    char *path;
    char *handler_name;
} HttpRoute;

typedef struct {
    HttpRoute *routes;
    size_t count;
    size_t cap;
    char **before_mws;
    size_t before_count;
    char **after_mws;
    size_t after_count;
    char *cors_origin;
    size_t max_conns;
    int idle_timeout_ms;
} HttpServerState;

typedef struct {
    int status;
    char *data;
    size_t len;
} HttpRawResponse;

int http_parse_raw(const char *raw, size_t raw_len, HttpRequest *req);
void http_request_free(HttpRequest *req);
int http_route_match(const char *pattern, const char *path, ZMap *params);
int http_parse_query(const char *query, ZMap *out);
void http_build_allow(const HttpServerState *srv, const char *path, char *out, size_t out_size);
int http_header_is_safe(const char *val);

int http_server_add_route(HttpServerState *srv, const char *method, const char *path, const char *handler);
int http_server_add_mw(HttpServerState *srv, const char *phase, const char *handler);
int http_server_set_cors(HttpServerState *srv, const char *origin);
void http_server_reset(HttpServerState *srv);

int http_mw_run_before(EvalContext *ctx, const HttpServerState *srv, ZValue *req_arg,
                       int *short_circuit, ZValue *out_res, Diagnostic *err);
int http_mw_run_after(EvalContext *ctx, const HttpServerState *srv, ZValue *req_arg,
                      ZValue *res, Diagnostic *err);
int http_build_extra_headers(const HttpServerState *srv, const ZValue *res,
                             char *buf, size_t buf_size, Diagnostic *err);

void http_handle_raw_request(EvalContext *ctx, const HttpServerState *srv,
                             const char *raw, size_t raw_len, HttpRawResponse *out);
void http_raw_response_free(HttpRawResponse *r);
void http_make_error_response(int status, const char *msg, const char *extra_hdr, HttpRawResponse *out);
int http_serve_run(EvalContext *ctx, HttpServerState *srv, int port, Diagnostic *err);

#endif /* ZEVQIR_HTTP_H */
