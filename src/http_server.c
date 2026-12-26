#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#else
#define WIN32_LEAN_AND_MEAN
/* Avoid winnt.h TokenType enum clashing with include/token.h */
#define TokenType WinTokenType
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#undef TokenType
#endif
#include "http.h"
#include "json.h"
#include "map.h"
#include "version.h"

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
typedef SOCKET z_sock_t;
#define Z_INVALID_SOCK INVALID_SOCKET
#define z_close_sock(s) closesocket(s)
#else
#include <arpa/inet.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
typedef int z_sock_t;
#define Z_INVALID_SOCK (-1)
#define z_close_sock(s) close(s)
#endif

static volatile sig_atomic_t g_stop = 0;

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

static void write_all(z_sock_t fd, const char *buf, size_t len) {
    size_t off = 0;
    while (off < len) {
#ifdef _WIN32
        int chunk = (len - off > 65536U) ? 65536 : (int)(len - off);
        int n = send(fd, buf + off, chunk, 0);
#else
        ssize_t n = write(fd, buf + off, len - off);
#endif
        if (n <= 0) break;
        off += (size_t)n;
    }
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
        default: return "Internal Server Error";
    }
}

static void send_response(z_sock_t fd, int status, const char *extra_hdr, const char *body, size_t body_len) {
    char hdr[1024];
    int hl = snprintf(hdr, sizeof(hdr),
                      "HTTP/1.1 %d %s\r\n"
                      "Content-Type: application/json\r\n"
                      "%s"
                      "Content-Length: %zu\r\n"
                      "Connection: close\r\n\r\n",
                      status, status_reason(status), extra_hdr ? extra_hdr : "", body_len);
    if (hl > 0) write_all(fd, hdr, (size_t)hl);
    if (body && body_len > 0) write_all(fd, body, body_len);
}

static void log_req(const char *method, const char *path, int status, double ms) {
    const char *tag = (status >= 500) ? "ERR" : (status >= 400 ? "WARN" : "OK");
    printf("[%s] %s %s -> %d (%.1fms)\n", tag, method, path, status, ms);
    fflush(stdout);
}

static char *read_full_http(z_sock_t fd, size_t *out_len, int *out_err_status) {
    *out_err_status = 0;
    size_t cap = 4096, len = 0;
    char *buf = malloc(cap);
    if (!buf) return NULL;
    const char *hdr_end = NULL;
    size_t need_total = 0;
    for (;;) {
        if (len + 1 >= cap) {
            if (cap >= ZEVQIR_HTTP_MAX_HEADER + ZEVQIR_HTTP_MAX_BODY + 64) {
                free(buf); *out_err_status = 413; return NULL;
            }
            cap *= 2;
            char *tmp = realloc(buf, cap);
            if (!tmp) { free(buf); return NULL; }
            buf = tmp;
        }
#ifdef _WIN32
        int n = recv(fd, buf + len, (int)(cap - len - 1), 0);
#else
        ssize_t n = read(fd, buf + len, cap - len - 1);
#endif
        if (n <= 0) break;
        len += (size_t)n;
        buf[len] = '\0';
        if (!hdr_end) {
            hdr_end = strstr(buf, "\r\n\r\n");
            if (hdr_end) {
                HttpRequest probe;
                int pr = http_parse_raw(buf, len, &probe);
                if (pr == -2) { free(buf); *out_err_status = 400; return NULL; }
                if (pr == -3) { free(buf); *out_err_status = 413; return NULL; }
                if (pr == 0) need_total = (size_t)((hdr_end + 4) - buf) + probe.content_length;
                http_request_free(&probe);
            } else if (len > ZEVQIR_HTTP_MAX_HEADER) {
                free(buf); *out_err_status = 400; return NULL;
            }
        }
        if (hdr_end && len >= need_total) break;
    }
    *out_len = len;
    return buf;
}

static int send_value_response(z_sock_t fd, const ZValue *res, int *out_status) {
    int status = 200;
    char extra[512] = {0};
    char *body = NULL;
    size_t blen = 0;
    Diagnostic jerr;
    diag_clear(&jerr);
    if (res->kind == TYPE_MAP && res->as.map && map_has(res->as.map, "status")) {
        ZValue sv = value_null();
        map_get(res->as.map, "status", &sv);
        if (sv.kind == TYPE_INT) status = (int)sv.as.int_val;
        value_free(&sv);
        if (map_has(res->as.map, "body")) {
            ZValue bv = value_null();
            map_get(res->as.map, "body", &bv);
            json_stringify(&bv, &body, &blen, &jerr);
            value_free(&bv);
        } else {
            json_stringify(res, &body, &blen, &jerr);
        }
    } else if (res->kind == TYPE_STRING && res->as.str) {
        body = malloc(res->as.str->len + 1);
        if (body) { memcpy(body, res->as.str->data, res->as.str->len + 1); blen = res->as.str->len; }
    } else {
        json_stringify(res, &body, &blen, &jerr);
    }
    if (!body) {
        const char *fb = "{\"ok\":false,\"error\":\"serialization error\"}";
        send_response(fd, 500, "", fb, strlen(fb));
        *out_status = 500;
        return 0;
    }
    send_response(fd, status, extra, body, blen);
    free(body);
    *out_status = status;
    return 0;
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

int http_serve_run(EvalContext *ctx, HttpServerState *srv, int port, Diagnostic *err) {
    if (port <= 0 || port > 65535) {
        diag_set(err, DIAG_RUNTIME, ctx->current_file, 0, 0, "invalid port %d", port);
        return -1;
    }
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        diag_set(err, DIAG_IO, ctx->current_file, 0, 0, "WSAStartup failed");
        return -1;
    }
#endif
    z_sock_t fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == Z_INVALID_SOCK) {
        diag_set(err, DIAG_IO, ctx->current_file, 0, 0, "socket failed");
#ifdef _WIN32
        WSACleanup();
#endif
        return -1;
    }
    int opt = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, (const char *)&opt, (int)sizeof(opt));
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons((uint16_t)port);
    if (bind(fd, (struct sockaddr *)&addr, (int)sizeof(addr)) < 0 || listen(fd, 32) < 0) {
#ifdef _WIN32
        diag_set(err, DIAG_IO, ctx->current_file, 0, 0, "bind/listen failed: wsa %d", WSAGetLastError());
        z_close_sock(fd);
        WSACleanup();
#else
        diag_set(err, DIAG_IO, ctx->current_file, 0, 0, "bind/listen failed: %s", strerror(errno));
        z_close_sock(fd);
#endif
        return -1;
    }
    g_stop = 0;
    install_signals();
    printf("[OK] %s v%s listening on http://localhost:%d (debug=%s, %zu routes)\n",
           ZEVQIR_NAME, ZEVQIR_VERSION, port, ctx->http_debug ? "on" : "off", srv->count);
    fflush(stdout);

    while (!g_stop) {
        z_sock_t client = accept(fd, NULL, NULL);
        if (client == Z_INVALID_SOCK) {
#ifdef _WIN32
            if (g_stop || WSAGetLastError() == WSAEINTR) break;
#else
            if (g_stop || errno == EINTR) break;
#endif
            continue;
        }
        double t0 = now_ms();
        size_t raw_len = 0;
        int err_status = 0;
        char *raw = read_full_http(client, &raw_len, &err_status);
        if (!raw) {
            int st = err_status ? err_status : 400;
            const char *msg = (st == 413) ? "{\"ok\":false,\"error\":\"payload too large\"}" : "{\"ok\":false,\"error\":\"bad request\"}";
            send_response(client, st, "", msg, strlen(msg));
            z_close_sock(client);
            continue;
        }
        HttpRequest req;
        int pr = http_parse_raw(raw, raw_len, &req);
        free(raw);
        if (pr != 0) {
            const char *msg = "{\"ok\":false,\"error\":\"bad request\"}";
            send_response(client, 400, "", msg, strlen(msg));
            z_close_sock(client);
            continue;
        }
        int status = 404;
        if (ctx->http_debug && strcmp(req.path, "/_debug") == 0) {
            char *qesc = NULL;
            json_escape_str(req.query, strlen(req.query), &qesc, NULL);
            char dbg[1024];
            snprintf(dbg, sizeof(dbg), "{\"ok\":true,\"method\":\"%s\",\"path\":\"%s\",\"query\":%s,\"body_len\":%zu}",
                     req.method, req.path, qesc ? qesc : "\"\"", req.body_len);
            free(qesc);
            send_response(client, 200, "", dbg, strlen(dbg));
            status = 200;
        } else {
            ZMap *params = map_new();
            ZMap *query = map_new();
            if (http_parse_query(req.query, query) != 0) {
                const char *msg = "{\"ok\":false,\"error\":\"invalid query encoding\"}";
                send_response(client, 400, "", msg, strlen(msg));
                status = 400;
            } else {
                const HttpRoute *matched = NULL;
                int path_exists = 0;
                for (size_t i = 0; i < srv->count; i++) {
                    ZMap *tmp = map_new();
                    if (http_route_match(srv->routes[i].path, req.path, tmp)) {
                        path_exists = 1;
                        if (strcmp(srv->routes[i].method, req.method) == 0) {
                            matched = &srv->routes[i];
                            map_free(params);
                            params = tmp;
                            break;
                        }
                    }
                    map_free(tmp);
                }
                if (!matched) {
                    if (path_exists) {
                        char allow[160];
                        http_build_allow(srv, req.path, allow, sizeof(allow));
                        const char *msg = "{\"ok\":false,\"error\":\"method not allowed\"}";
                        send_response(client, 405, allow, msg, strlen(msg));
                        status = 405;
                    } else {
                        const char *msg = "{\"ok\":false,\"error\":\"route not found\"}";
                        send_response(client, 404, "", msg, strlen(msg));
                        status = 404;
                    }
                } else {
                    ZMap *req_map = map_new();
                    map_set(req_map, "method", value_string_cstr(req.method));
                    map_set(req_map, "path", value_string_cstr(req.path));
                    map_set(req_map, "raw_body", value_string(req.body ? req.body : "", req.body_len));
                    map_set(req_map, "params", value_map(map_clone(params)));
                    map_set(req_map, "query", value_map(map_clone(query)));
                    int bad_json = 0;
                    if (req.body_len > 0 && strstr(req.content_type, "application/json") != NULL) {
                        ZValue jv = value_null();
                        Diagnostic jerr;
                        diag_clear(&jerr);
                        if (json_parse(req.body, req.body_len, &jv, &jerr) != 0) bad_json = 1;
                        else map_set(req_map, "json", jv);
                    }
                    if (bad_json) {
                        const char *msg = "{\"error\":\"invalid JSON body\",\"ok\":false}";
                        send_response(client, 400, "", msg, strlen(msg));
                        status = 400;
                    } else {
                        ZValue arg = value_map(req_map);
                        req_map = NULL;
                        ZValue res = value_null();
                        Diagnostic herr;
                        diag_clear(&herr);
                        int rc = eval_call_by_name(ctx, matched->handler_name, &arg, 1, &res, &herr, 0, 0);
                        value_free(&arg);
                        ctx->ctrl = CTRL_NONE;
                        value_free(&ctx->pending_err);
                        if (rc != 0) {
                            const char *msg = "{\"ok\":false,\"error\":\"internal server error\"}";
                            send_response(client, 500, "", msg, strlen(msg));
                            status = 500;
                        } else {
                            send_value_response(client, &res, &status);
                        }
                        value_free(&res);
                    }
                    map_free(req_map);
                }
            }
            map_free(params);
            map_free(query);
        }
        double t1 = now_ms();
        log_req(req.method, req.path, status, t1 - t0);
        http_request_free(&req);
        z_close_sock(client);
    }
    z_close_sock(fd);
#ifdef _WIN32
    WSACleanup();
#endif
    printf("[OK] Shutdown signal received, closing server cleanly.\n");
    fflush(stdout);
    return 0;
}
