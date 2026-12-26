#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
typedef int hc_sock_t;
#define HC_INVALID (-1)
#define hc_close(s) close(s)
#else
#define WIN32_LEAN_AND_MEAN
#define TokenType WinTokenType
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#undef TokenType
typedef SOCKET hc_sock_t;
#define HC_INVALID INVALID_SOCKET
#define hc_close(s) closesocket(s)
#endif

#include "builtins.h"
#include "http.h"
#include "map.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int parse_http_url(const char *url, char *host, size_t hcap, int *port, char *path, size_t pcap, Diagnostic *err) {
    if (!http_header_is_safe(url)) {
        diag_set(err, DIAG_IO, url, 0, 0, "unsafe CRLF character in URL");
        return -1;
    }
    if (strncmp(url, "https://", 8) == 0) {
        diag_set(err, DIAG_IO, url, 0, 0, "https:// requires TLS build (planned in v4.6.0)");
        return -1;
    }
    if (strncmp(url, "http://", 7) != 0) {
        diag_set(err, DIAG_IO, url, 0, 0, "URL must start with http://");
        return -1;
    }
    const char *p = url + 7;
    const char *slash = strchr(p, '/');
    const char *host_end = slash ? slash : p + strlen(p);
    const char *colon = memchr(p, ':', (size_t)(host_end - p));
    *port = 80;
    if (colon) {
        size_t hl = (size_t)(colon - p);
        if (hl == 0 || hl >= hcap) { diag_set(err, DIAG_IO, url, 0, 0, "invalid URL host"); return -1; }
        memcpy(host, p, hl); host[hl] = '\0';
        *port = atoi(colon + 1);
        if (*port <= 0 || *port > 65535) { diag_set(err, DIAG_IO, url, 0, 0, "invalid URL port"); return -1; }
    } else {
        size_t hl = (size_t)(host_end - p);
        if (hl == 0 || hl >= hcap) { diag_set(err, DIAG_IO, url, 0, 0, "invalid URL host"); return -1; }
        memcpy(host, p, hl); host[hl] = '\0';
    }
    snprintf(path, pcap, "%s", slash ? slash : "/");
    return 0;
}

static int send_all(hc_sock_t fd, const char *buf, size_t len) {
    size_t off = 0;
    while (off < len) {
        size_t rem = len - off;
#ifdef _WIN32
        int chunk = (rem > 65536U) ? 65536 : (int)rem;
        int n = send(fd, buf + off, chunk, 0);
#else
        ssize_t n = send(fd, buf + off, rem, 0);
#endif
        if (n <= 0) return -1;
        off += (size_t)n;
    }
    return 0;
}

static void set_sock_timeout(hc_sock_t fd, int sec) {
#ifdef _WIN32
    DWORD ms = (DWORD)(sec * 1000);
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, (const char *)&ms, (int)sizeof(ms));
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, (const char *)&ms, (int)sizeof(ms));
#else
    struct timeval tv;
    tv.tv_sec = sec;
    tv.tv_usec = 0;
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
#endif
}

static int do_http_req(const char *method, const char *url, const char *body, size_t body_len,
                       const char *ctype, ZValue *out, Diagnostic *err) {
    char host[256], path[512];
    int port = 80;
    if (parse_http_url(url, host, sizeof(host), &port, path, sizeof(path), err) != 0) return -1;

#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) { diag_set(err, DIAG_IO, url, 0, 0, "WSAStartup failed"); return -1; }
#endif
    char port_s[16]; snprintf(port_s, sizeof(port_s), "%d", port);
    struct addrinfo hints, *res = NULL;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host, port_s, &hints, &res) != 0 || !res) {
#ifdef _WIN32
        WSACleanup();
#endif
        diag_set(err, DIAG_IO, url, 0, 0, "DNS lookup failed for %s", host);
        return -1;
    }
    hc_sock_t fd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (fd == HC_INVALID || connect(fd, res->ai_addr, (int)res->ai_addrlen) < 0) {
        if (fd != HC_INVALID) hc_close(fd);
        freeaddrinfo(res);
#ifdef _WIN32
        WSACleanup();
#endif
        diag_set(err, DIAG_IO, url, 0, 0, "connection failed to %s:%d", host, port);
        return -1;
    }
    freeaddrinfo(res);
    set_sock_timeout(fd, 10);

    char hdr[1536];
    int hl = snprintf(hdr, sizeof(hdr),
                      "%s %s HTTP/1.1\r\nHost: %s\r\nConnection: close\r\n"
                      "%s%s%sContent-Length: %zu\r\n\r\n",
                      method, path, host,
                      ctype ? "Content-Type: " : "", ctype ? ctype : "", ctype ? "\r\n" : "",
                      body_len);
    if (hl < 0 || send_all(fd, hdr, (size_t)hl) != 0 ||
        (body && body_len > 0 && send_all(fd, body, body_len) != 0)) {
        hc_close(fd);
#ifdef _WIN32
        WSACleanup();
#endif
        diag_set(err, DIAG_IO, url, 0, 0, "failed sending HTTP request to %s:%d", host, port);
        return -1;
    }

    size_t cap = 4096, len = 0;
    char *buf = malloc(cap);
    if (!buf) { hc_close(fd); diag_set(err, DIAG_IO, url, 0, 0, "oom"); return -1; }
    for (;;) {
        if (len + 1 >= cap) {
            if (cap >= ZEVQIR_HTTP_MAX_BODY) { free(buf); hc_close(fd); diag_set(err, DIAG_IO, url, 0, 0, "response too large"); return -1; }
            cap *= 2;
            char *tmp = realloc(buf, cap);
            if (!tmp) { free(buf); hc_close(fd); return -1; }
            buf = tmp;
        }
#ifdef _WIN32
        int n = recv(fd, buf + len, (int)(cap - len - 1), 0);
#else
        ssize_t n = recv(fd, buf + len, cap - len - 1, 0);
#endif
        if (n <= 0) break;
        len += (size_t)n;
    }
    buf[len] = '\0';
    hc_close(fd);
#ifdef _WIN32
    WSACleanup();
#endif

    int status = 0;
    (void)sscanf(buf, "HTTP/%*s %d", &status);
    const char *bstart = strstr(buf, "\r\n\r\n");
    const char *rbody = bstart ? bstart + 4 : "";
    ZMap *m = map_new();
    map_set(m, "status", value_int(status));
    map_set(m, "body", value_string_cstr(rbody));
    free(buf);
    *out = value_map(m);
    return 0;
}

int builtin_http_client_call(EvalContext *ctx, const char *name, const ZValue *args, size_t argc,
                             int *handled, ZValue *out, Diagnostic *err, int line, int col) {
    if (strcmp(name, "http_get") == 0) {
        *handled = 1;
        if (argc != 1 || args[0].kind != TYPE_STRING) {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "http_get expects (url: string)");
            return -1;
        }
        return do_http_req("GET", args[0].as.str->data, NULL, 0, NULL, out, err);
    }
    if (strcmp(name, "http_post") == 0) {
        *handled = 1;
        if (argc < 2 || argc > 3 || args[0].kind != TYPE_STRING || args[1].kind != TYPE_STRING) {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "http_post expects (url, body[, content_type])");
            return -1;
        }
        const char *ct = (argc == 3 && args[2].kind == TYPE_STRING) ? args[2].as.str->data : "application/json";
        return do_http_req("POST", args[0].as.str->data, args[1].as.str->data, args[1].as.str->len, ct, out, err);
    }
    return 0;
}
