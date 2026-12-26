#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#include "http_loop.h"

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

typedef struct {
    int fd;
    ConnPhase phase;
    char *rbuf;
    size_t rlen;
    size_t rcap;
    size_t need_total;
    int hdr_parsed;
    HttpRawResponse resp;
    size_t woff;
    double last_active_ms;
} LinuxConn;

static double mono_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

static int set_nonblock(int fd) {
    int fl = fcntl(fd, F_GETFL, 0);
    if (fl < 0) return -1;
    return fcntl(fd, F_SETFL, fl | O_NONBLOCK);
}

static void conn_free(LinuxConn *c) {
    if (!c) return;
    if (c->fd >= 0) close(c->fd);
    free(c->rbuf);
    http_raw_response_free(&c->resp);
    free(c);
}

static void close_and_remove(int ep, LinuxConn **slots, size_t max_slots, LinuxConn *c) {
    epoll_ctl(ep, EPOLL_CTL_DEL, c->fd, NULL);
    for (size_t i = 0; i < max_slots; i++) {
        if (slots[i] == c) { slots[i] = NULL; break; }
    }
    conn_free(c);
}

static void mod_ep(int ep, LinuxConn *c, uint32_t ev) {
    struct epoll_event e;
    memset(&e, 0, sizeof(e));
    e.events = ev;
    e.data.ptr = c;
    epoll_ctl(ep, EPOLL_CTL_MOD, c->fd, &e);
}

static void handle_read(int ep, EvalContext *ctx, const HttpServerState *srv,
                        LinuxConn **slots, size_t max_slots, LinuxConn *c) {
    for (;;) {
        if (c->rlen + 1 >= c->rcap) {
            if (c->rcap >= ZEVQIR_HTTP_MAX_HEADER + ZEVQIR_HTTP_MAX_BODY + 64) {
                http_make_error_response(413, "{\"ok\":false,\"error\":\"payload too large\"}", "", &c->resp);
                c->phase = CONN_WRITING;
                mod_ep(ep, c, EPOLLOUT);
                return;
            }
            size_t ncap = c->rcap * 2;
            char *tmp = realloc(c->rbuf, ncap);
            if (!tmp) { close_and_remove(ep, slots, max_slots, c); return; }
            c->rbuf = tmp;
            c->rcap = ncap;
        }
        ssize_t n = recv(c->fd, c->rbuf + c->rlen, c->rcap - c->rlen - 1, 0);
        if (n < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) return;
            close_and_remove(ep, slots, max_slots, c);
            return;
        }
        if (n == 0) {
            if (c->rlen == 0) { close_and_remove(ep, slots, max_slots, c); return; }
            break;
        }
        c->rlen += (size_t)n;
        c->rbuf[c->rlen] = '\0';
        c->last_active_ms = mono_ms();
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
                    c->phase = CONN_WRITING;
                    mod_ep(ep, c, EPOLLOUT);
                    return;
                }
                c->need_total = (size_t)((hdr_end + 4) - c->rbuf) + probe.content_length;
                c->hdr_parsed = 1;
                http_request_free(&probe);
            } else if (c->rlen > ZEVQIR_HTTP_MAX_HEADER) {
                http_make_error_response(400, "{\"ok\":false,\"error\":\"header too large\"}", "", &c->resp);
                c->phase = CONN_WRITING;
                mod_ep(ep, c, EPOLLOUT);
                return;
            }
        }
        if (c->hdr_parsed && c->rlen >= c->need_total) break;
    }
    http_handle_raw_request(ctx, srv, c->rbuf, c->rlen, &c->resp);
    c->phase = CONN_WRITING;
    c->woff = 0;
    c->last_active_ms = mono_ms();
    mod_ep(ep, c, EPOLLOUT);
}

static void handle_write(int ep, LinuxConn **slots, size_t max_slots, LinuxConn *c) {
    while (c->woff < c->resp.len) {
        ssize_t n = send(c->fd, c->resp.data + c->woff, c->resp.len - c->woff, 0);
        if (n < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) return;
            break;
        }
        if (n == 0) break;
        c->woff += (size_t)n;
        c->last_active_ms = mono_ms();
    }
    close_and_remove(ep, slots, max_slots, c);
}

int http_loop_run(EvalContext *ctx, const HttpServerState *srv,
                  const HttpLoopConfig *cfg, Diagnostic *err) {
    int lfd = socket(AF_INET, SOCK_STREAM, 0);
    if (lfd < 0) { diag_set(err, DIAG_IO, ctx->current_file, 0, 0, "socket failed"); return -1; }
    int opt = 1;
    setsockopt(lfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    set_nonblock(lfd);
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons((uint16_t)cfg->port);
    if (bind(lfd, (struct sockaddr *)&addr, sizeof(addr)) < 0 || listen(lfd, 64) < 0) {
        diag_set(err, DIAG_IO, ctx->current_file, 0, 0, "bind/listen failed: %s", strerror(errno));
        close(lfd);
        return -1;
    }

    int ep = epoll_create1(0);
    if (ep < 0) { close(lfd); diag_set(err, DIAG_IO, ctx->current_file, 0, 0, "epoll_create1 failed"); return -1; }
    struct epoll_event ev;
    memset(&ev, 0, sizeof(ev));
    ev.events = EPOLLIN;
    ev.data.ptr = NULL;
    epoll_ctl(ep, EPOLL_CTL_ADD, lfd, &ev);

    size_t max_slots = cfg->max_conns > 0 ? cfg->max_conns : ZEVQIR_HTTP_MAX_CONNS;
    LinuxConn **slots = calloc(max_slots, sizeof(*slots));
    struct epoll_event events[64];
    if (!slots) { close(ep); close(lfd); return -1; }

    while (!(*cfg->stop_flag)) {
        int nfds = epoll_wait(ep, events, 64, 250);
        if (nfds < 0) {
            if (errno == EINTR) continue;
            break;
        }
        double now = mono_ms();
        for (int i = 0; i < nfds; i++) {
            if (events[i].data.ptr == NULL) {
                for (;;) {
                    int cfd = accept(lfd, NULL, NULL);
                    if (cfd < 0) {
                        if (errno == EAGAIN || errno == EWOULDBLOCK) break;
                        break;
                    }
                    size_t free_idx = max_slots;
                    for (size_t s = 0; s < max_slots; s++) {
                        if (!slots[s]) { free_idx = s; break; }
                    }
                    if (free_idx == max_slots) {
                        const char *s503 = "HTTP/1.1 503 Service Unavailable\r\nContent-Length: 39\r\nConnection: close\r\n\r\n{\"ok\":false,\"error\":\"too many clients\"}";
                        (void)send(cfd, s503, strlen(s503), 0);
                        close(cfd);
                        continue;
                    }
                    set_nonblock(cfd);
                    LinuxConn *c = calloc(1, sizeof(*c));
                    if (!c) { close(cfd); continue; }
                    c->fd = cfd;
                    c->phase = CONN_READING;
                    c->rcap = 4096;
                    c->rbuf = malloc(c->rcap);
                    if (!c->rbuf) { free(c); close(cfd); continue; }
                    c->rbuf[0] = '\0';
                    c->last_active_ms = now;
                    slots[free_idx] = c;
                    struct epoll_event ce;
                    memset(&ce, 0, sizeof(ce));
                    ce.events = EPOLLIN;
                    ce.data.ptr = c;
                    epoll_ctl(ep, EPOLL_CTL_ADD, cfd, &ce);
                }
            } else {
                LinuxConn *c = (LinuxConn *)events[i].data.ptr;
                if (events[i].events & (EPOLLERR | EPOLLHUP)) {
                    close_and_remove(ep, slots, max_slots, c);
                } else if (c->phase == CONN_READING && (events[i].events & EPOLLIN)) {
                    handle_read(ep, ctx, srv, slots, max_slots, c);
                } else if (c->phase == CONN_WRITING && (events[i].events & EPOLLOUT)) {
                    handle_write(ep, slots, max_slots, c);
                }
            }
        }
        now = mono_ms();
        for (size_t s = 0; s < max_slots; s++) {
            if (slots[s] && (now - slots[s]->last_active_ms) > (double)cfg->idle_timeout_ms) {
                close_and_remove(ep, slots, max_slots, slots[s]);
            }
        }
    }

    for (size_t s = 0; s < max_slots; s++) {
        if (slots[s]) conn_free(slots[s]);
    }
    free(slots);
    close(ep);
    close(lfd);
    return 0;
}
#endif
