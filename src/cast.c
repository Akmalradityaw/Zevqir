#include "cast.h"

#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>

int value_cast(const ZValue *src, ZTypeKind target, ZValue *out,
               Diagnostic *err, const char *file, int line, int col) {
    if (!src || !out) return -1;
    if (src->kind == target || target == TYPE_ANY) {
        *out = value_clone(src);
        return 0;
    }
    if (target == TYPE_STRING) {
        char *s = value_to_cstr(src);
        if (!s) {
            diag_set(err, DIAG_RUNTIME, file, line, col, "out of memory converting to string");
            return -1;
        }
        *out = value_string_cstr(s);
        free(s);
        return 0;
    }
    if (target == TYPE_INT) {
        if (src->kind == TYPE_FLOAT) {
            double d = src->as.float_val;
            if (isnan(d) || isinf(d) || d < (double)INT64_MIN || d >= (double)INT64_MAX) {
                diag_set(err, DIAG_RUNTIME, file, line, col, "float value out of int64 range");
                return -1;
            }
            *out = value_int((int64_t)d);
            return 0;
        }
        if (src->kind == TYPE_BOOL) { *out = value_int(src->as.bool_val ? 1 : 0); return 0; }
        if (src->kind == TYPE_CHAR) { *out = value_int((int64_t)(unsigned char)src->as.char_val); return 0; }
        if (src->kind == TYPE_STRING && src->as.str) {
            errno = 0;
            char *end = NULL;
            long long v = strtoll(src->as.str->data, &end, 10);
            if (src->as.str->len == 0 || errno == ERANGE || !end || *end != '\0') {
                diag_set(err, DIAG_TYPE, file, line, col, "cannot cast string '%s' to int", src->as.str->data);
                return -1;
            }
            *out = value_int((int64_t)v);
            return 0;
        }
    }
    if (target == TYPE_FLOAT) {
        if (src->kind == TYPE_INT) { *out = value_float((double)src->as.int_val); return 0; }
        if (src->kind == TYPE_STRING && src->as.str) {
            errno = 0;
            char *end = NULL;
            double v = strtod(src->as.str->data, &end);
            if (src->as.str->len == 0 || errno == ERANGE || !end || *end != '\0') {
                diag_set(err, DIAG_TYPE, file, line, col, "cannot cast string '%s' to float", src->as.str->data);
                return -1;
            }
            *out = value_float(v);
            return 0;
        }
    }
    if (target == TYPE_BOOL) {
        if (src->kind == TYPE_INT) { *out = value_bool(src->as.int_val != 0); return 0; }
    }
    if (target == TYPE_CHAR) {
        if (src->kind == TYPE_INT && src->as.int_val >= 0 && src->as.int_val <= 127) {
            *out = value_char((char)src->as.int_val);
            return 0;
        }
    }
    diag_set(err, DIAG_TYPE, file, line, col, "invalid cast from %s to %s",
             type_name(src->kind), type_name(target));
    return -1;
}
