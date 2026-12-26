#include "http.h"
#include "map.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void to_lower_copy(const char *src, size_t len, char *dst, size_t cap) {
    size_t n = (len < cap - 1) ? len : cap - 1;
    for (size_t i = 0; i < n; i++) dst[i] = (char)tolower((unsigned char)src[i]);
    dst[n] = '\0';
}

static void parse_cookies(const char *hdr, size_t len, ZMap *out) {
    if (!out || !hdr || len == 0) return;
    const char *p = hdr;
    const char *end = hdr + len;
    while (p < end) {
        while (p < end && (*p == ' ' || *p == '\t' || *p == ';')) p++;
        if (p >= end) break;
        const char *semi = memchr(p, ';', (size_t)(end - p));
        const char *seg_end = semi ? semi : end;
        const char *eq = memchr(p, '=', (size_t)(seg_end - p));
        if (eq && eq > p) {
            const char *k_end = eq;
            while (k_end > p && (k_end[-1] == ' ' || k_end[-1] == '\t')) k_end--;
            const char *v = eq + 1;
            while (v < seg_end && (*v == ' ' || *v == '\t')) v++;
            const char *v_end = seg_end;
            while (v_end > v && (v_end[-1] == ' ' || v_end[-1] == '\t')) v_end--;
            char kbuf[128];
            size_t kl = (size_t)(k_end - p);
            if (kl > 0 && kl < sizeof(kbuf)) {
                memcpy(kbuf, p, kl);
                kbuf[kl] = '\0';
                map_set(out, kbuf, value_string(v, (size_t)(v_end - v)));
            }
        }
        p = semi ? semi + 1 : end;
    }
}

void http_request_free(HttpRequest *req) {
    if (!req) return;
    free(req->body);
    req->body = NULL;
    req->body_len = 0;
    if (req->headers) { map_free(req->headers); req->headers = NULL; }
    if (req->cookies) { map_free(req->cookies); req->cookies = NULL; }
}

int http_header_is_safe(const char *val) {
    if (!val) return 1;
    for (const unsigned char *p = (const unsigned char *)val; *p; p++) {
        if (*p == '\r' || *p == '\n') return 0;
    }
    return 1;
}

int http_parse_raw(const char *raw, size_t raw_len, HttpRequest *req) {
    if (!raw || !req || raw_len == 0) return -1;
    memset(req, 0, sizeof(*req));

    const char *hdr_end = strstr(raw, "\r\n\r\n");
    if (!hdr_end) return -1;
    if ((size_t)(hdr_end - raw) > ZEVQIR_HTTP_MAX_HEADER) return -2;

    const char *line_end = strstr(raw, "\r\n");
    if (!line_end) return -1;

    char target[768] = {0};
    if (sscanf(raw, "%15s %767s", req->method, target) != 2) return -1;

    const char *qm = strchr(target, '?');
    if (qm) {
        size_t plen = (size_t)(qm - target);
        if (plen >= sizeof(req->path)) plen = sizeof(req->path) - 1;
        memcpy(req->path, target, plen);
        req->path[plen] = '\0';
        size_t qlen = strlen(qm + 1);
        if (qlen >= sizeof(req->query)) qlen = sizeof(req->query) - 1;
        memcpy(req->query, qm + 1, qlen);
        req->query[qlen] = '\0';
    } else {
        size_t plen = strlen(target);
        if (plen >= sizeof(req->path)) plen = sizeof(req->path) - 1;
        memcpy(req->path, target, plen);
        req->path[plen] = '\0';
    }

    req->headers = map_new();
    req->cookies = map_new();
    if (!req->headers || !req->cookies) { http_request_free(req); return -1; }

    size_t hdr_count = 0;
    const char *p = line_end + 2;
    while (p < hdr_end) {
        const char *eol = strstr(p, "\r\n");
        if (!eol || eol > hdr_end) eol = hdr_end;
        if (eol > p) {
            if (++hdr_count > ZEVQIR_HTTP_MAX_HEADERS) { http_request_free(req); return -2; }
            const char *colon = memchr(p, ':', (size_t)(eol - p));
            if (!colon || colon == p) { http_request_free(req); return -2; }
            char kbuf[128];
            to_lower_copy(p, (size_t)(colon - p), kbuf, sizeof(kbuf));
            const char *v = colon + 1;
            while (v < eol && (*v == ' ' || *v == '\t')) v++;
            const char *v_end = eol;
            while (v_end > v && (v_end[-1] == ' ' || v_end[-1] == '\t')) v_end--;
            size_t vl = (size_t)(v_end - v);
            map_set(req->headers, kbuf, value_string(v, vl));
            if (strcmp(kbuf, "content-length") == 0) {
                char num[32];
                if (vl == 0 || vl >= sizeof(num)) { http_request_free(req); return -1; }
                memcpy(num, v, vl);
                num[vl] = '\0';
                errno = 0;
                char *end = NULL;
                long long cl = strtoll(num, &end, 10);
                if (cl < 0 || errno == ERANGE || !end || *end != '\0') { http_request_free(req); return -1; }
                if ((size_t)cl > ZEVQIR_HTTP_MAX_BODY) { http_request_free(req); return -3; }
                req->content_length = (size_t)cl;
            } else if (strcmp(kbuf, "content-type") == 0) {
                size_t cl = (vl >= sizeof(req->content_type)) ? sizeof(req->content_type) - 1 : vl;
                memcpy(req->content_type, v, cl);
                req->content_type[cl] = '\0';
            } else if (strcmp(kbuf, "cookie") == 0) {
                parse_cookies(v, vl, req->cookies);
            }
        }
        p = (eol < hdr_end) ? eol + 2 : hdr_end;
    }

    const char *body_start = hdr_end + 4;
    size_t body_avail = (raw_len > (size_t)(body_start - raw))
        ? raw_len - (size_t)(body_start - raw)
        : 0;
    size_t take = (req->content_length > 0 && req->content_length <= body_avail)
        ? req->content_length
        : body_avail;
    if (take > 0) {
        req->body = malloc(take + 1);
        if (!req->body) { http_request_free(req); return -1; }
        memcpy(req->body, body_start, take);
        req->body[take] = '\0';
        req->body_len = take;
    }
    return 0;
}
