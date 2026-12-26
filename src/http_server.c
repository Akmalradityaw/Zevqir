#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include "http.h"
#include "http_loop.h"
#include "json.h"
#include "map.h"
#include "version.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define TokenType WinTokenType
#include <windows.h>
#undef TokenType
#endif

static volatile int g_stop = 0;

static void handle_sig(int sig) {
    (void)sig;
    g_stop = 1;
}

static void install_signals(void) {
#ifdef _WIN32
    signal(SIGINT, handle_sig);
    signal(SIGTERM, handle_sig);
#else
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_sig;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    signal(SIGPIPE, SIG_IGN);
#endif
}

static double now_ms(void) {
#ifdef _WIN32
    LARGE_INTEGER freq, counter;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&counter);
    return (double)counter.QuadPart * 1000.0 / (double)freq.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
#endif
}

static const char *status_reason(int code) {
    switch (code) {
        case 200: return "OK";
        case 201: return "Created";
        case 204: return "No Content";
        case 400: return "Bad Request";
        case 401: return "Unauthorized";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 413: return "Payload Too Large";
        case 503: return "Service Unavailable";
        default: return "Internal Server Error";
    }
}

static void build_raw_resp(int status, const char *extra_hdr, const char *body,
                           size_t body_len, HttpRawResponse *out) {
    char hdr[2048];
    int hl = snprintf(hdr, sizeof(hdr),
                      "HTTP/1.1 %d %s\r\n"
                      "Content-Type: application/json\r\n"
                      "%s"
                      "Content-Length: %zu\r\n"
                      "Connection: close\r\n\r\n",
                      status, status_reason(status), extra_hdr ? extra_hdr : "", body_len);
    if (hl < 0) hl = 0;
    size_t total = (size_t)hl + body_len;
    char *buf = malloc(total + 1);
    if (!buf) { out->status = 500; out->data = NULL; out->len = 0; return; }
    memcpy(buf, hdr, (size_t)hl);
    if (body && body_len > 0) memcpy(buf + hl, body, body_len);
    buf[total] = '\0';
    out->status = status;
    out->data = buf;
    out->len = total;
}

void http_raw_response_free(HttpRawResponse *r) {
    if (!r) return;
    free(r->data);
    r->data = NULL;
    r->len = 0;
}

void http_make_error_response(int status, const char *msg, const char *extra_hdr, HttpRawResponse *out) {
    build_raw_resp(status, extra_hdr, msg, msg ? strlen(msg) : 0, out);
}

static void serialize_value_response(const HttpServerState *srv, const ZValue *res,
                                     HttpRawResponse *out) {
    int status = 200;
    char extra[1536] = {0};
    Diagnostic herr;
    diag_clear(&herr);
    if (http_build_extra_headers(srv, res, extra, sizeof(extra), &herr) != 0) {
        const char *fb = "{\"ok\":false,\"error\":\"invalid response header\"}";
        build_raw_resp(500, "", fb, strlen(fb), out);
        return;
    }
    char *body = NULL;
    size_t blen = 0;
    if (res->kind == TYPE_MAP && res->as.map && map_has(res->as.map, "status")) {
        ZValue sv = value_null();
        map_get(res->as.map, "status", &sv);
        if (sv.kind == TYPE_INT) status = (int)sv.as.int_val;
        value_free(&sv);
        if (map_has(res->as.map, "body")) {
            ZValue bv = value_null();
            map_get(res->as.map, "body", &bv);
            json_stringify(&bv, &body, &blen, &herr);
            value_free(&bv);
        } else {
            json_stringify(res, &body, &blen, &herr);
        }
    } else if (res->kind == TYPE_STRING && res->as.str) {
        body = malloc(res->as.str->len + 1);
        if (body) { memcpy(body, res->as.str->data, res->as.str->len + 1); blen = res->as.str->len; }
    } else {
        json_stringify(res, &body, &blen, &herr);
    }
    if (!body) {
        const char *fb = "{\"ok\":false,\"error\":\"serialization error\"}";
        build_raw_resp(500, extra, fb, strlen(fb), out);
        return;
    }
    build_raw_resp(status, extra, body, blen, out);
    free(body);
}

static void log_req(const char *method, const char *path, int status, double ms) {
    const char *tag = (status >= 500) ? "ERR" : (status >= 400 ? "WARN" : "OK");
    printf("[%s] %s %s -> %d (%.1fms)\n", tag, method, path, status, ms);
    fflush(stdout);
}

void http_handle_raw_request(EvalContext *ctx, const HttpServerState *srv,
                             const char *raw, size_t raw_len, HttpRawResponse *out) {
    double t0 = now_ms();
    HttpRequest req;
    int pr = http_parse_raw(raw, raw_len, &req);
    if (pr != 0) {
        int st = (pr == -3) ? 413 : 400;
        const char *msg = (st == 413) ? "{\"ok\":false,\"error\":\"payload too large\"}"
                                      : "{\"ok\":false,\"error\":\"bad request\"}";
        build_raw_resp(st, "", msg, strlen(msg), out);
        return;
    }
    char cors_hdr[512] = {0};
    if (srv->cors_origin && srv->cors_origin[0] != '\0') {
        snprintf(cors_hdr, sizeof(cors_hdr),
                 "Access-Control-Allow-Origin: %s\r\n"
                 "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n"
                 "Access-Control-Allow-Headers: Content-Type, Authorization, X-Api-Key\r\n",
                 srv->cors_origin);
    }
    if (strcmp(req.method, "OPTIONS") == 0 && srv->cors_origin) {
        build_raw_resp(204, cors_hdr, "", 0, out);
        goto done;
    }
    if (ctx->http_debug && strcmp(req.path, "/_debug") == 0) {
        char *qesc = NULL;
        json_escape_str(req.query, strlen(req.query), &qesc, NULL);
        char dbg[1024];
        snprintf(dbg, sizeof(dbg),
                 "{\"ok\":true,\"method\":\"%s\",\"path\":\"%s\",\"query\":%s,\"body_len\":%zu}",
                 req.method, req.path, qesc ? qesc : "\"\"", req.body_len);
        free(qesc);
        build_raw_resp(200, cors_hdr, dbg, strlen(dbg), out);
        goto done;
    }
    ZMap *query = map_new();
    if (http_parse_query(req.query, query) != 0) {
        build_raw_resp(400, cors_hdr, "{\"ok\":false,\"error\":\"invalid query encoding\"}", 44, out);
        map_free(query);
        goto done;
    }
    ZMap *req_map = map_new();
    map_set(req_map, "method", value_string_cstr(req.method));
    map_set(req_map, "path", value_string_cstr(req.path));
    map_set(req_map, "raw_body", value_string(req.body ? req.body : "", req.body_len));
    map_set(req_map, "query", value_map(query));
    map_set(req_map, "headers", value_map(map_clone(req.headers)));
    map_set(req_map, "cookies", value_map(map_clone(req.cookies)));

    const HttpRoute *matched = NULL;
    int path_exists = 0;
    ZMap *matched_params = map_new();
    for (size_t i = 0; i < srv->count; i++) {
        ZMap *tmp = map_new();
        if (http_route_match(srv->routes[i].path, req.path, tmp)) {
            path_exists = 1;
            if (strcmp(srv->routes[i].method, req.method) == 0) {
                matched = &srv->routes[i];
                map_free(matched_params);
                matched_params = tmp;
                break;
            }
        }
        map_free(tmp);
    }
    map_set(req_map, "params", value_map(matched_params));

    if (req.body_len > 0 && strstr(req.content_type, "application/json") != NULL) {
        ZValue jv = value_null();
        Diagnostic jerr;
        diag_clear(&jerr);
        if (json_parse(req.body, req.body_len, &jv, &jerr) != 0) {
            build_raw_resp(400, cors_hdr, "{\"error\":\"invalid JSON body\",\"ok\":false}", 40, out);
            map_free(req_map);
            goto done;
        }
        map_set(req_map, "json", jv);
    }

    ZValue req_arg = value_map(req_map);
    int sc = 0;
    ZValue res = value_null();
    Diagnostic herr;
    diag_clear(&herr);
    if (http_mw_run_before(ctx, srv, &req_arg, &sc, &res, &herr) != 0) {
        build_raw_resp(500, cors_hdr, "{\"ok\":false,\"error\":\"middleware error\"}", 39, out);
    } else if (sc) {
        http_mw_run_after(ctx, srv, &req_arg, &res, &herr);
        serialize_value_response(srv, &res, out);
    } else if (!matched) {
        if (path_exists) {
            char allow[256];
            http_build_allow(srv, req.path, allow, sizeof(allow));
            char hdrs[768];
            snprintf(hdrs, sizeof(hdrs), "%s%s", cors_hdr, allow);
            build_raw_resp(405, hdrs, "{\"ok\":false,\"error\":\"method not allowed\"}", 41, out);
        } else {
            build_raw_resp(404, cors_hdr, "{\"ok\":false,\"error\":\"route not found\"}", 38, out);
        }
    } else {
        int rc = eval_call_by_name(ctx, matched->handler_name, &req_arg, 1, &res, &herr, 0, 0);
        ctx->ctrl = CTRL_NONE;
        value_free(&ctx->pending_err);
        if (rc != 0) {
            build_raw_resp(500, cors_hdr, "{\"ok\":false,\"error\":\"internal server error\"}", 44, out);
        } else {
            if (http_mw_run_after(ctx, srv, &req_arg, &res, &herr) != 0) {
                build_raw_resp(500, cors_hdr, "{\"ok\":false,\"error\":\"middleware error\"}", 39, out);
            } else {
                serialize_value_response(srv, &res, out);
            }
        }
    }
    value_free(&res);
    value_free(&req_arg);

done:
    log_req(req.method, req.path, out->status, now_ms() - t0);
    http_request_free(&req);
}

int http_serve_run(EvalContext *ctx, HttpServerState *srv, int port, Diagnostic *err) {
    if (port <= 0 || port > 65535) {
        diag_set(err, DIAG_RUNTIME, ctx->current_file, 0, 0, "invalid port %d", port);
        return -1;
    }
    g_stop = 0;
    install_signals();
    HttpLoopConfig cfg;
    cfg.stop_flag = &g_stop;
    cfg.port = port;
    cfg.max_conns = srv->max_conns ? srv->max_conns : ZEVQIR_HTTP_MAX_CONNS;
    cfg.idle_timeout_ms = srv->idle_timeout_ms ? srv->idle_timeout_ms : ZEVQIR_HTTP_IDLE_MS;
    printf("[OK] %s v%s listening on http://localhost:%d (debug=%s, %zu routes, max_conns=%zu)\n",
           ZEVQIR_NAME, ZEVQIR_VERSION, port, ctx->http_debug ? "on" : "off",
           srv->count, cfg.max_conns);
    fflush(stdout);
    int rc = http_loop_run(ctx, srv, &cfg, err);
    if (rc == 0) {
        printf("[OK] Shutdown signal received, closing server cleanly.\n");
        fflush(stdout);
    }
    return rc;
}
