#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define TokenType WinTokenType
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#undef TokenType

#include "http_loop.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    SOCKET fd;
    ConnPhase phase;
    char *rbuf;
    size_t rlen;
    size_t rcap;
    size_t need_total;
    int hdr_parsed;
    HttpRawResponse resp;
    size_t woff;
    double last_active_ms;
} WinConn;

static double mono_ms(void) {
    LARGE_INTEGER f, c;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart * 1000.0 / (double)f.QuadPart;
}

static void set_nonblock(SOCKET fd) {
    u_long mode = 1;
    ioctlsocket(fd, FIONBIO, &mode);
}

static void conn_free(WinConn *c) {
    if (!c) return;
    if (c->fd != INVALID_SOCKET) closesocket(c->fd);
    free(c->rbuf);
    http_raw_response_free(&c->resp);
    free(c);
}

int http_loop_run(EvalContext *ctx, const HttpServerState *srv,
                  const HttpLoopConfig *cfg, Diagnostic *err) {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        diag_set(err, DIAG_IO, ctx->current_file, 0, 0, "WSAStartup failed");
        return -1;
    }
    SOCKET lfd = socket(AF_INET, SOCK_STREAM, 0);
    if (lfd == INVALID_SOCKET) {
        WSACleanup();
        diag_set(err, DIAG_IO, ctx->current_file, 0, 0, "socket failed");
        return -1;
    }
    int opt = 1;
    setsockopt(lfd, SOL_SOCKET, SO_REUSEADDR, (const char *)&opt, (int)sizeof(opt));
    set_nonblock(lfd);
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons((uint16_t)cfg->port);
    if (bind(lfd, (struct sockaddr *)&addr, (int)sizeof(addr)) < 0 || listen(lfd, 64) < 0) {
        diag_set(err, DIAG_IO, ctx->current_file, 0, 0, "bind/listen failed: wsa %d", WSAGetLastError());
        closesocket(lfd);
        WSACleanup();
        return -1;
    }

    size_t max_slots = cfg->max_conns > 0 ? cfg->max_conns : ZEVQIR_HTTP_MAX_CONNS;
    WinConn **slots = calloc(max_slots, sizeof(*slots));
    WSAPOLLFD *pfds = calloc(max_slots + 1, sizeof(*pfds));
    if (!slots || !pfds) {
        free(slots); free(pfds); closesocket(lfd); WSACleanup(); return -1;
    }

    while (!(*cfg->stop_flag)) {
        size_t nf = 0;
        pfds[nf].fd = lfd;
        pfds[nf].events = POLLRDNORM;
        pfds[nf].revents = 0;
        nf++;
        size_t *map_idx = malloc(max_slots * sizeof(size_t));
        if (!map_idx) break;
        for (size_t s = 0; s < max_slots; s++) {
            if (!slots[s]) continue;
            pfds[nf].fd = slots[s]->fd;
            pfds[nf].events = (slots[s]->phase == CONN_READING) ? POLLRDNORM : POLLWRNORM;
            pfds[nf].revents = 0;
            map_idx[nf - 1] = s;
            nf++;
        }
        int rc = WSAPoll(pfds, (ULONG)nf, 250);
        if (rc < 0) { free(map_idx); break; }
        double now = mono_ms();

        if (pfds[0].revents & POLLRDNORM) {
            for (;;) {
                SOCKET cfd = accept(lfd, NULL, NULL);
                if (cfd == INVALID_SOCKET) break;
                size_t free_idx = max_slots;
                for (size_t s = 0; s < max_slots; s++) {
                    if (!slots[s]) { free_idx = s; break; }
                }
                if (free_idx == max_slots) {
                    const char *s503 = "HTTP/1.1 503 Service Unavailable\r\nContent-Length: 39\r\nConnection: close\r\n\r\n{\"ok\":false,\"error\":\"too many clients\"}";
                    send(cfd, s503, (int)strlen(s503), 0);
                    closesocket(cfd);
                    continue;
                }
                set_nonblock(cfd);
                WinConn *c = calloc(1, sizeof(*c));
                if (!c) { closesocket(cfd); continue; }
                c->fd = cfd;
                c->phase = CONN_READING;
                c->rcap = 4096;
                c->rbuf = malloc(c->rcap);
                if (!c->rbuf) { free(c); closesocket(cfd); continue; }
                c->rbuf[0] = '\0';
                c->last_active_ms = now;
                slots[free_idx] = c;
            }
        }

        for (size_t i = 1; i < nf; i++) {
            size_t s = map_idx[i - 1];
            WinConn *c = slots[s];
            if (!c) continue;
            short re = pfds[i].revents;
            if (re & (POLLERR | POLLHUP | POLLNVAL)) {
                conn_free(c); slots[s] = NULL; continue;
            }
            if (c->phase == CONN_READING && (re & POLLRDNORM)) {
                for (;;) {
                    if (c->rlen + 1 >= c->rcap) {
                        if (c->rcap >= ZEVQIR_HTTP_MAX_HEADER + ZEVQIR_HTTP_MAX_BODY + 64) {
                            http_make_error_response(413, "{\"ok\":false,\"error\":\"payload too large\"}", "", &c->resp);
                            c->phase = CONN_WRITING; break;
                        }
                        size_t ncap = c->rcap * 2;
                        char *tmp = realloc(c->rbuf, ncap);
                        if (!tmp) { conn_free(c); slots[s] = NULL; c = NULL; break; }
                        c->rbuf = tmp; c->rcap = ncap;
                    }
                    int n = recv(c->fd, c->rbuf + c->rlen, (int)(c->rcap - c->rlen - 1), 0);
                    if (n < 0) {
                        if (WSAGetLastError() == WSAEWOULDBLOCK) break;
                        conn_free(c); slots[s] = NULL; c = NULL; break;
                    }
                    if (n == 0) {
                        if (c->rlen == 0) { conn_free(c); slots[s] = NULL; c = NULL; }
                        else { http_handle_raw_request(ctx, srv, c->rbuf, c->rlen, &c->resp); c->phase = CONN_WRITING; c->woff = 0; }
                        break;
                    }
                    c->rlen += (size_t)n;
                    c->rbuf[c->rlen] = '\0';
                    c->last_active_ms = now;
                    if (!c->hdr_parsed) {
                        const char *hdr_end = strstr(c->rbuf, "\r\n\r\n");
                        if (hdr_end) {
                            HttpRequest probe;
                            int pr = http_parse_raw(c->rbuf, c->rlen, &probe);
                            if (pr != 0) {
                                int st = (pr == -3) ? 413 : 400;
                                const char *msg = (st == 413) ? "{\"ok\":false,\"error\":\"payload too large\"}"
                                                              : "{\"ok\":false,\"error\":\"bad request\"}";
                                http_make_error_response(st, msg, "", &c->resp);
                                c->phase = CONN_WRITING; break;
                            }
                            c->need_total = (size_t)((hdr_end + 4) - c->rbuf) + probe.content_length;
                            c->hdr_parsed = 1;
                            http_request_free(&probe);
                        } else if (c->rlen > ZEVQIR_HTTP_MAX_HEADER) {
                            http_make_error_response(400, "{\"ok\":false,\"error\":\"header too large\"}", "", &c->resp);
                            c->phase = CONN_WRITING; break;
                        }
                    }
                    if (c->hdr_parsed && c->rlen >= c->need_total) {
                        http_handle_raw_request(ctx, srv, c->rbuf, c->rlen, &c->resp);
                        c->phase = CONN_WRITING;
                        c->woff = 0;
                        break;
                    }
                }
            } else if (c->phase == CONN_WRITING && (re & POLLWRNORM)) {
                while (c->woff < c->resp.len) {
                    int chunk = (c->resp.len - c->woff > 65536U) ? 65536 : (int)(c->resp.len - c->woff);
                    int n = send(c->fd, c->resp.data + c->woff, chunk, 0);
                    if (n < 0) {
                        if (WSAGetLastError() == WSAEWOULDBLOCK) break;
                        break;
                    }
                    if (n == 0) break;
                    c->woff += (size_t)n;
                    c->last_active_ms = now;
                }
                if (c->woff >= c->resp.len) { conn_free(c); slots[s] = NULL; }
            }
        }
        free(map_idx);

        now = mono_ms();
        for (size_t s = 0; s < max_slots; s++) {
            if (slots[s] && (now - slots[s]->last_active_ms) > (double)cfg->idle_timeout_ms) {
                conn_free(slots[s]);
                slots[s] = NULL;
            }
        }
    }

    for (size_t s = 0; s < max_slots; s++) {
        if (slots[s]) conn_free(slots[s]);
    }
    free(slots);
    free(pfds);
    closesocket(lfd);
    WSACleanup();
    return 0;
}
#endif
