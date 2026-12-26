#include "json.h"
#include "array.h"
#include "map.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char *data;
    size_t len;
    size_t cap;
} Buf;

static int buf_put(Buf *b, const char *s, size_t n) {
    if (b->len + n + 1 > b->cap) {
        size_t ncap = (b->cap == 0) ? 128 : b->cap * 2;
        while (ncap < b->len + n + 1) ncap *= 2;
        char *tmp = realloc(b->data, ncap);
        if (!tmp) return -1;
        b->data = tmp;
        b->cap = ncap;
    }
    if (n > 0) memcpy(b->data + b->len, s, n);
    b->len += n;
    b->data[b->len] = '\0';
    return 0;
}

static int buf_esc(Buf *b, const char *s, size_t n) {
    if (buf_put(b, "\"", 1) != 0) return -1;
    for (size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];
        char hex[8];
        if (c == '"') { if (buf_put(b, "\\\"", 2) != 0) return -1; }
        else if (c == '\\') { if (buf_put(b, "\\\\", 2) != 0) return -1; }
        else if (c == '\b') { if (buf_put(b, "\\b", 2) != 0) return -1; }
        else if (c == '\f') { if (buf_put(b, "\\f", 2) != 0) return -1; }
        else if (c == '\n') { if (buf_put(b, "\\n", 2) != 0) return -1; }
        else if (c == '\r') { if (buf_put(b, "\\r", 2) != 0) return -1; }
        else if (c == '\t') { if (buf_put(b, "\\t", 2) != 0) return -1; }
        else if (c < 0x20) {
            int hn = snprintf(hex, sizeof(hex), "\\u%04x", (unsigned int)c);
            if (hn < 0 || buf_put(b, hex, (size_t)hn) != 0) return -1;
        } else {
            char ch = (char)c;
            if (buf_put(b, &ch, 1) != 0) return -1;
        }
    }
    return buf_put(b, "\"", 1);
}

static int key_cmp(const void *a, const void *b) {
    const char *sa = *(const char *const *)a;
    const char *sb = *(const char *const *)b;
    return strcmp(sa, sb);
}

static int write_val(Buf *b, const ZValue *v, int depth, Diagnostic *err) {
    if (depth > ZEVQIR_MAX_JSON_DEPTH) {
        diag_set(err, DIAG_RUNTIME, "<json>", 0, 0, "exceeded max JSON stringify depth");
        return -1;
    }
    char tmp[128];
    switch (v->kind) {
        case TYPE_NULL:
        case TYPE_VOID: return buf_put(b, "null", 4);
        case TYPE_BOOL: return buf_put(b, v->as.bool_val ? "true" : "false", v->as.bool_val ? 4 : 5);
        case TYPE_INT: {
            int n = snprintf(tmp, sizeof(tmp), "%lld", (long long)v->as.int_val);
            return (n > 0) ? buf_put(b, tmp, (size_t)n) : -1;
        }
        case TYPE_FLOAT: {
            double d = (v->as.float_val == 0.0) ? 0.0 : v->as.float_val;
            if (isnan(d) || isinf(d)) return buf_put(b, "null", 4);
            int n = snprintf(tmp, sizeof(tmp), "%g", d);
            return (n > 0) ? buf_put(b, tmp, (size_t)n) : -1;
        }
        case TYPE_CHAR: return buf_esc(b, &v->as.char_val, 1);
        case TYPE_STRING:
            return v->as.str ? buf_esc(b, v->as.str->data, v->as.str->len) : buf_put(b, "\"\"", 2);
        case TYPE_ARRAY:
            if (buf_put(b, "[", 1) != 0) return -1;
            if (v->as.arr) {
                for (size_t i = 0; i < v->as.arr->len; i++) {
                    if (i > 0 && buf_put(b, ",", 1) != 0) return -1;
                    if (write_val(b, &v->as.arr->items[i], depth + 1, err) != 0) return -1;
                }
            }
            return buf_put(b, "]", 1);
        case TYPE_MAP: {
            if (buf_put(b, "{", 1) != 0) return -1;
            if (v->as.map && v->as.map->count > 0) {
                const char **keys = malloc(v->as.map->count * sizeof(*keys));
                if (!keys) return -1;
                size_t kn = 0;
                for (size_t i = 0; i < v->as.map->cap; i++) {
                    if (v->as.map->entries[i].state == 1) keys[kn++] = v->as.map->entries[i].key;
                }
                qsort(keys, kn, sizeof(*keys), key_cmp);
                for (size_t i = 0; i < kn; i++) {
                    if (i > 0 && buf_put(b, ",", 1) != 0) { free(keys); return -1; }
                    if (buf_esc(b, keys[i], strlen(keys[i])) != 0 || buf_put(b, ":", 1) != 0) { free(keys); return -1; }
                    ZValue item = value_null();
                    map_get(v->as.map, keys[i], &item);
                    int rc = write_val(b, &item, depth + 1, err);
                    value_free(&item);
                    if (rc != 0) { free(keys); return -1; }
                }
                free(keys);
            }
            return buf_put(b, "}", 1);
        }
        default:
            diag_set(err, DIAG_TYPE, "<json>", 0, 0, "cannot stringify value of type %s", type_name(v->kind));
            return -1;
    }
}

int json_stringify(const ZValue *val, char **out_str, size_t *out_len, Diagnostic *err) {
    if (!val || !out_str) return -1;
    Buf b = {0};
    if (write_val(&b, val, 0, err) != 0) {
        free(b.data);
        return -1;
    }
    *out_str = b.data;
    if (out_len) *out_len = b.len;
    return 0;
}

int json_escape_str(const char *src, size_t len, char **out_str, size_t *out_len) {
    if (!out_str) return -1;
    Buf b = {0};
    if (buf_esc(&b, src ? src : "", len) != 0) {
        free(b.data);
        return -1;
    }
    *out_str = b.data;
    if (out_len) *out_len = b.len;
    return 0;
}
