#include "value.h"
#include "array.h"
#include "closure.h"
#include "map.h"
#include "struct_val.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

ZValue value_int(int64_t v) { ZValue x = {0}; x.kind = TYPE_INT; x.as.int_val = v; return x; }
ZValue value_float(double v) { ZValue x = {0}; x.kind = TYPE_FLOAT; x.as.float_val = (v == 0.0) ? 0.0 : v; return x; }
ZValue value_bool(int v) { ZValue x = {0}; x.kind = TYPE_BOOL; x.as.bool_val = v ? 1 : 0; return x; }
ZValue value_char(char c) { ZValue x = {0}; x.kind = TYPE_CHAR; x.as.char_val = c; return x; }
ZValue value_null(void) { ZValue x = {0}; x.kind = TYPE_NULL; return x; }
ZValue value_void(void) { ZValue x = {0}; x.kind = TYPE_VOID; return x; }
ZValue value_array(ZArray *arr) { ZValue x = {0}; x.kind = TYPE_ARRAY; x.as.arr = arr; return x; }
ZValue value_map(ZMap *map) { ZValue x = {0}; x.kind = TYPE_MAP; x.as.map = map; return x; }
ZValue value_instance(ZInstance *inst) { ZValue x = {0}; x.kind = TYPE_STRUCT; x.as.inst = inst; return x; }
ZValue value_func(ZClosure *cl) { ZValue x = {0}; x.kind = TYPE_FUNC; x.as.func = cl; return x; }

ZValue value_string(const char *s, size_t len) {
    ZValue x = {0};
    ZString *zs = malloc(sizeof(*zs));
    if (!zs) return value_null();
    char *buf = malloc(len + 1);
    if (!buf) { free(zs); return value_null(); }
    if (len > 0 && s != NULL) memcpy(buf, s, len);
    buf[len] = '\0';
    zs->data = buf;
    zs->len = len;
    x.kind = TYPE_STRING;
    x.as.str = zs;
    return x;
}

ZValue value_string_cstr(const char *s) {
    return value_string(s ? s : "", s ? strlen(s) : 0);
}

ZValue value_clone(const ZValue *v) {
    if (!v) return value_null();
    switch (v->kind) {
        case TYPE_STRING: return v->as.str ? value_string(v->as.str->data, v->as.str->len) : value_string("", 0);
        case TYPE_ARRAY: return value_array(array_clone(v->as.arr));
        case TYPE_MAP: return value_map(map_clone(v->as.map));
        case TYPE_STRUCT: return value_instance(instance_clone(v->as.inst));
        case TYPE_FUNC: return value_func(zclosure_retain(v->as.func));
        default: return *v;
    }
}

void value_free(ZValue *v) {
    if (!v) return;
    switch (v->kind) {
        case TYPE_STRING:
            if (v->as.str) { free(v->as.str->data); free(v->as.str); }
            break;
        case TYPE_ARRAY:
            array_free(v->as.arr);
            break;
        case TYPE_MAP:
            map_free(v->as.map);
            break;
        case TYPE_STRUCT:
            instance_free(v->as.inst);
            break;
        case TYPE_FUNC:
            zclosure_release(v->as.func);
            break;
        default:
            break;
    }
    v->kind = TYPE_NULL;
    v->as.str = NULL;
}

int value_equals(const ZValue *a, const ZValue *b) {
    if (!a || !b || a->kind != b->kind) return 0;
    switch (a->kind) {
        case TYPE_INT: return a->as.int_val == b->as.int_val;
        case TYPE_FLOAT: return a->as.float_val == b->as.float_val;
        case TYPE_BOOL: return a->as.bool_val == b->as.bool_val;
        case TYPE_CHAR: return a->as.char_val == b->as.char_val;
        case TYPE_NULL:
        case TYPE_VOID: return 1;
        case TYPE_STRING:
            if (!a->as.str || !b->as.str || a->as.str->len != b->as.str->len) return 0;
            return memcmp(a->as.str->data, b->as.str->data, a->as.str->len) == 0;
        default: return 0;
    }
}

static int sb_append(char **buf, size_t *len, size_t *cap, const char *s, size_t n) {
    if (*len + n + 1 > *cap) {
        size_t ncap = (*cap == 0) ? 64 : *cap * 2;
        while (ncap < *len + n + 1) ncap *= 2;
        char *tmp = realloc(*buf, ncap);
        if (!tmp) return -1;
        *buf = tmp;
        *cap = ncap;
    }
    memcpy(*buf + *len, s, n);
    *len += n;
    (*buf)[*len] = '\0';
    return 0;
}

static void fmt_rec(const ZValue *v, char **buf, size_t *len, size_t *cap, int depth) {
    char tmp[128];
    if (!v || depth > 32) { sb_append(buf, len, cap, "...", 3); return; }
    switch (v->kind) {
        case TYPE_INT: {
            int n = snprintf(tmp, sizeof(tmp), "%lld", (long long)v->as.int_val);
            if (n > 0) sb_append(buf, len, cap, tmp, (size_t)n);
            break;
        }
        case TYPE_FLOAT: {
            double d = (v->as.float_val == 0.0) ? 0.0 : v->as.float_val;
            if (isnan(d)) sb_append(buf, len, cap, "NaN", 3);
            else if (isinf(d)) sb_append(buf, len, cap, d < 0 ? "-Inf" : "Inf", d < 0 ? 4 : 3);
            else {
                int n = snprintf(tmp, sizeof(tmp), "%g", d);
                if (n > 0) sb_append(buf, len, cap, tmp, (size_t)n);
                if (strchr(tmp, '.') == NULL && strchr(tmp, 'e') == NULL && strchr(tmp, 'E') == NULL) {
                    sb_append(buf, len, cap, ".0", 2);
                }
            }
            break;
        }
        case TYPE_BOOL:
            sb_append(buf, len, cap, v->as.bool_val ? "true" : "false", v->as.bool_val ? 4 : 5);
            break;
        case TYPE_CHAR:
            tmp[0] = v->as.char_val;
            sb_append(buf, len, cap, tmp, 1);
            break;
        case TYPE_STRING:
            if (v->as.str) sb_append(buf, len, cap, v->as.str->data, v->as.str->len);
            break;
        case TYPE_NULL: sb_append(buf, len, cap, "null", 4); break;
        case TYPE_VOID: sb_append(buf, len, cap, "void", 4); break;
        case TYPE_ARRAY:
            sb_append(buf, len, cap, "[", 1);
            if (v->as.arr) {
                for (size_t i = 0; i < v->as.arr->len; i++) {
                    if (i > 0) sb_append(buf, len, cap, ", ", 2);
                    fmt_rec(&v->as.arr->items[i], buf, len, cap, depth + 1);
                }
            }
            sb_append(buf, len, cap, "]", 1);
            break;
        case TYPE_MAP:
            sb_append(buf, len, cap, "{", 1);
            if (v->as.map) {
                int first = 1;
                for (size_t i = 0; i < v->as.map->cap; i++) {
                    if (v->as.map->entries[i].state != 1) continue;
                    if (!first) sb_append(buf, len, cap, ", ", 2);
                    first = 0;
                    sb_append(buf, len, cap, "\"", 1);
                    sb_append(buf, len, cap, v->as.map->entries[i].key, strlen(v->as.map->entries[i].key));
                    sb_append(buf, len, cap, "\": ", 3);
                    fmt_rec(&v->as.map->entries[i].val, buf, len, cap, depth + 1);
                }
            }
            sb_append(buf, len, cap, "}", 1);
            break;
        case TYPE_STRUCT:
            if (v->as.inst) {
                sb_append(buf, len, cap, v->as.inst->struct_name, strlen(v->as.inst->struct_name));
                sb_append(buf, len, cap, "{...}", 5);
            }
            break;
        case TYPE_FUNC:
            sb_append(buf, len, cap, "<func>", 6);
            break;
        default:
            sb_append(buf, len, cap, "<value>", 7);
            break;
    }
}

char *value_to_cstr(const ZValue *v) {
    char *buf = NULL;
    size_t len = 0, cap = 0;
    if (sb_append(&buf, &len, &cap, "", 0) != 0) return NULL;
    fmt_rec(v, &buf, &len, &cap, 0);
    return buf;
}

int value_format(const ZValue *v, char *buf, size_t size) {
    if (!buf || size == 0) return -1;
    char *s = value_to_cstr(v);
    if (!s) { buf[0] = '\0'; return -1; }
    int n = snprintf(buf, size, "%s", s);
    free(s);
    return (n < 0) ? -1 : n;
}
