#include "http.h"
#include "map.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

static int hex_val(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static int url_decode(const char *src, size_t len, char **out) {
    char *buf = malloc(len + 1);
    if (!buf) return -1;
    size_t j = 0;
    for (size_t i = 0; i < len; i++) {
        if (src[i] == '+') {
            buf[j++] = ' ';
        } else if (src[i] == '%') {
            if (i + 2 >= len) { free(buf); return -1; }
            int hi = hex_val(src[i + 1]);
            int lo = hex_val(src[i + 2]);
            if (hi < 0 || lo < 0) { free(buf); return -1; }
            buf[j++] = (char)((hi << 4) | lo);
            i += 2;
        } else {
            buf[j++] = src[i];
        }
    }
    buf[j] = '\0';
    *out = buf;
    return 0;
}

int http_parse_query(const char *query, ZMap *out) {
    if (!query || query[0] == '\0' || !out) return 0;
    const char *p = query;
    while (*p != '\0') {
        const char *amp = strchr(p, '&');
        size_t plen = amp ? (size_t)(amp - p) : strlen(p);
        if (plen > 0) {
            const char *eq = memchr(p, '=', plen);
            size_t klen = eq ? (size_t)(eq - p) : plen;
            char *k = NULL, *v = NULL;
            if (url_decode(p, klen, &k) != 0) return -1;
            if (eq) {
                if (url_decode(eq + 1, plen - klen - 1, &v) != 0) { free(k); return -1; }
            } else {
                v = malloc(1);
                if (!v) { free(k); return -1; }
                v[0] = '\0';
            }
            map_set(out, k, value_string_cstr(v));
            free(k);
            free(v);
        }
        if (!amp) break;
        p = amp + 1;
    }
    return 0;
}

int http_route_match(const char *pattern, const char *path, ZMap *params) {
    if (!pattern || !path) return 0;
    if (strcmp(pattern, path) == 0) return 1;
    const char *pp = pattern;
    const char *pa = path;
    while (*pp != '\0' && *pa != '\0') {
        if (*pp == '/') pp++;
        if (*pa == '/') pa++;
        if (*pp == '\0' && *pa == '\0') return 1;
        if (*pp == '\0' || *pa == '\0') return 0;
        const char *p_end = strchr(pp, '/');
        const char *a_end = strchr(pa, '/');
        size_t pl = p_end ? (size_t)(p_end - pp) : strlen(pp);
        size_t al = a_end ? (size_t)(a_end - pa) : strlen(pa);
        if (pl == 0 || al == 0) return 0;
        if (pp[0] == ':' && pl > 1) {
            if (params) {
                char *k = malloc(pl);
                char *v = malloc(al + 1);
                if (!k || !v) { free(k); free(v); return 0; }
                memcpy(k, pp + 1, pl - 1);
                k[pl - 1] = '\0';
                memcpy(v, pa, al);
                v[al] = '\0';
                map_set(params, k, value_string_cstr(v));
                free(k);
                free(v);
            }
        } else if (pl != al || memcmp(pp, pa, pl) != 0) {
            return 0;
        }
        pp += pl;
        pa += al;
    }
    return (*pp == '\0' && *pa == '\0');
}

void http_build_allow(const HttpServerState *srv, const char *path, char *out, size_t out_size) {
    char methods[128] = {0};
    size_t used = 0;
    for (size_t i = 0; i < srv->count; i++) {
        if (!http_route_match(srv->routes[i].path, path, NULL)) continue;
        const char *m = srv->routes[i].method;
        if (strstr(methods, m) != NULL) continue;
        size_t ml = strlen(m);
        if (used + ml + 3 >= sizeof(methods)) break;
        if (used > 0) { methods[used++] = ','; methods[used++] = ' '; }
        memcpy(methods + used, m, ml);
        used += ml;
        methods[used] = '\0';
    }
    snprintf(out, out_size, "Allow: %s\r\n", methods);
}

static char *dup_s(const char *s) {
    size_t n = strlen(s);
    char *c = malloc(n + 1);
    if (!c) return NULL;
    memcpy(c, s, n + 1);
    return c;
}

int http_server_add_route(HttpServerState *srv, const char *method, const char *path, const char *handler) {
    if (!srv || !method || !path || !handler) return -1;
    if (srv->count >= srv->cap) {
        size_t ncap = (srv->cap == 0) ? 8 : srv->cap * 2;
        HttpRoute *tmp = realloc(srv->routes, ncap * sizeof(*tmp));
        if (!tmp) return -1;
        srv->routes = tmp;
        srv->cap = ncap;
    }
    HttpRoute *r = &srv->routes[srv->count];
    memset(r, 0, sizeof(*r));
    snprintf(r->method, sizeof(r->method), "%s", method);
    r->path = dup_s(path);
    r->handler_name = dup_s(handler);
    if (!r->path || !r->handler_name) { free(r->path); free(r->handler_name); return -1; }
    srv->count++;
    return 0;
}

void http_server_reset(HttpServerState *srv) {
    if (!srv) return;
    for (size_t i = 0; i < srv->count; i++) {
        free(srv->routes[i].path);
        free(srv->routes[i].handler_name);
    }
    free(srv->routes);
    for (size_t i = 0; i < srv->before_count; i++) free(srv->before_mws[i]);
    free(srv->before_mws);
    for (size_t i = 0; i < srv->after_count; i++) free(srv->after_mws[i]);
    free(srv->after_mws);
    free(srv->cors_origin);
    memset(srv, 0, sizeof(*srv));
}
