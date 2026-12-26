#ifndef ZEVQIR_ARRAY_H
#define ZEVQIR_ARRAY_H

#include <stddef.h>
#include "diag.h"
#include "value.h"

struct ZArray {
    ZValue *items;
    size_t len;
    size_t cap;
};

ZArray *array_new(void);
ZArray *array_clone(const ZArray *src);
void array_free(ZArray *arr);
int array_push(ZArray *arr, ZValue val);
int array_pop(ZArray *arr, ZValue *out, Diagnostic *err, const char *file, int line, int col);
int array_get(const ZArray *arr, int64_t index, ZValue *out, Diagnostic *err, const char *file, int line, int col);
int array_set(ZArray *arr, int64_t index, ZValue val, Diagnostic *err, const char *file, int line, int col);

#endif /* ZEVQIR_ARRAY_H */
