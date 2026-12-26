#ifndef ZEVQIR_VALUE_H
#define ZEVQIR_VALUE_H

#include <stddef.h>
#include <stdint.h>
#include "types.h"

typedef struct ZArray ZArray;
typedef struct ZMap ZMap;
typedef struct ZInstance ZInstance;
typedef struct ZClosure ZClosure;

typedef struct {
    char *data;
    size_t len;
} ZString;

typedef struct {
    ZTypeKind kind;
    union {
        int64_t int_val;
        double float_val;
        int bool_val;
        char char_val;
        ZString *str;
        ZArray *arr;
        ZMap *map;
        ZInstance *inst;
        ZClosure *func;
    } as;
} ZValue;

ZValue value_int(int64_t v);
ZValue value_float(double v);
ZValue value_bool(int v);
ZValue value_char(char c);
ZValue value_string(const char *s, size_t len);
ZValue value_string_cstr(const char *s);
ZValue value_null(void);
ZValue value_void(void);
ZValue value_array(ZArray *arr);
ZValue value_map(ZMap *map);
ZValue value_instance(ZInstance *inst);
ZValue value_func(ZClosure *cl);

ZValue value_clone(const ZValue *v);
void value_free(ZValue *v);
int value_equals(const ZValue *a, const ZValue *b);
int value_format(const ZValue *v, char *buf, size_t size);
char *value_to_cstr(const ZValue *v);

#endif /* ZEVQIR_VALUE_H */
