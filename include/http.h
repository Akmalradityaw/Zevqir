#ifndef ZEVQIR_HTTP_H
#define ZEVQIR_HTTP_H

#include <stddef.h>
#include "eval.h"

#define ZEVQIR_HTTP_MAX_HEADER (16U * 1024U)
#define ZEVQIR_HTTP_MAX_BODY   (4U * 1024U * 1024U)

typedef struct {
    char method[16];
    char path[256];
    char query[512];
    char content_type[128];
    size_t content_length;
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
    char *before_mw;
    char *after_mw;
} HttpServerState;

int http_parse_raw(const char *raw, size_t raw_len, HttpRequest *req);
void http_request_free(HttpRequest *req);
int http_route_match(const char *pattern, const char *path, ZMap *params);
int http_parse_query(const char *query, ZMap *out);
void http_build_allow(const HttpServerState *srv, const char *path, char *out, size_t out_size);
int http_header_is_safe(const char *val);
int http_server_add_route(HttpServerState *srv, const char *method, const char *path, const char *handler);
void http_server_reset(HttpServerState *srv);
int http_serve_run(EvalContext *ctx, HttpServerState *srv, int port, Diagnostic *err);

#endif /* ZEVQIR_HTTP_H */
