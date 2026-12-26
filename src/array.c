#include "array.h"

#include <stdlib.h>

ZArray *array_new(void) {
    return calloc(1, sizeof(ZArray));
}

ZArray *array_clone(const ZArray *src) {
    if (!src) return array_new();
    ZArray *dst = array_new();
    if (!dst) return NULL;
    for (size_t i = 0; i < src->len; i++) {
        if (array_push(dst, value_clone(&src->items[i])) != 0) {
            array_free(dst);
            return NULL;
        }
    }
    return dst;
}

void array_free(ZArray *arr) {
    if (!arr) return;
    for (size_t i = 0; i < arr->len; i++) {
        value_free(&arr->items[i]);
    }
    free(arr->items);
    free(arr);
}

int array_push(ZArray *arr, ZValue val) {
    if (!arr) { value_free(&val); return -1; }
    if (arr->len >= arr->cap) {
        size_t ncap = (arr->cap == 0) ? 8 : arr->cap * 2;
        ZValue *tmp = realloc(arr->items, ncap * sizeof(*tmp));
        if (!tmp) { value_free(&val); return -1; }
        arr->items = tmp;
        arr->cap = ncap;
    }
    arr->items[arr->len++] = val;
    return 0;
}

int array_pop(ZArray *arr, ZValue *out, Diagnostic *err, const char *file, int line, int col) {
    if (!arr || arr->len == 0) {
        diag_set(err, DIAG_RUNTIME, file, line, col, "cannot pop from empty array");
        return -1;
    }
    arr->len--;
    *out = arr->items[arr->len];
    return 0;
}

int array_get(const ZArray *arr, int64_t index, ZValue *out, Diagnostic *err, const char *file, int line, int col) {
    if (!arr || index < 0 || (size_t)index >= arr->len) {
        diag_set(err, DIAG_RUNTIME, file, line, col, "array index %lld out of bounds (len %zu)",
                 (long long)index, arr ? arr->len : 0);
        return -1;
    }
    *out = value_clone(&arr->items[index]);
    return 0;
}

int array_set(ZArray *arr, int64_t index, ZValue val, Diagnostic *err, const char *file, int line, int col) {
    if (!arr || index < 0 || (size_t)index >= arr->len) {
        value_free(&val);
        diag_set(err, DIAG_RUNTIME, file, line, col, "array index %lld out of bounds (len %zu)",
                 (long long)index, arr ? arr->len : 0);
        return -1;
    }
    value_free(&arr->items[index]);
    arr->items[index] = val;
    return 0;
}
