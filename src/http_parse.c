#include "http.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int ci_starts(const char *s, const char *prefix) {
    while (*prefix) {
        if (tolower((unsigned char)*s) != tolower((unsigned char)*prefix)) return 0;
        s++; prefix++;
    }
    return 1;
}

void http_request_free(HttpRequest *req) {
    if (!req) return;
    free(req->body);
    req->body = NULL;
    req->body_len = 0;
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
    size_t hdr_len = (size_t)(hdr_end - raw);
    if (hdr_len > ZEVQIR_HTTP_MAX_HEADER) return -2;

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

    const char *p = line_end + 2;
    while (p < hdr_end) {
        const char *eol = strstr(p, "\r\n");
        if (!eol || eol > hdr_end) eol = hdr_end;
        if (ci_starts(p, "content-length:")) {
            const char *v = p + 15;
            while (v < eol && (*v == ' ' || *v == '\t')) v++;
            char num[32];
            size_t nl = (size_t)(eol - v);
            if (nl == 0 || nl >= sizeof(num)) return -1;
            memcpy(num, v, nl);
            num[nl] = '\0';
            errno = 0;
            char *end = NULL;
            long long cl = strtoll(num, &end, 10);
            if (cl < 0 || errno == ERANGE || !end || *end != '\0') return -1;
            if ((size_t)cl > ZEVQIR_HTTP_MAX_BODY) return -3;
            req->content_length = (size_t)cl;
        } else if (ci_starts(p, "content-type:")) {
            const char *v = p + 13;
            while (v < eol && (*v == ' ' || *v == '\t')) v++;
            size_t cl = (size_t)(eol - v);
            if (cl >= sizeof(req->content_type)) cl = sizeof(req->content_type) - 1;
            memcpy(req->content_type, v, cl);
            req->content_type[cl] = '\0';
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
        if (!req->body) return -1;
        memcpy(req->body, body_start, take);
        req->body[take] = '\0';
        req->body_len = take;
    }
    return 0;
}
