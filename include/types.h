#ifndef ZEVQIR_TYPES_H
#define ZEVQIR_TYPES_H

typedef enum {
    TYPE_UNKNOWN = 0,
    TYPE_INT,
    TYPE_FLOAT,
    TYPE_BOOL,
    TYPE_CHAR,
    TYPE_STRING,
    TYPE_NULL,
    TYPE_VOID,
    TYPE_ARRAY,
    TYPE_MAP,
    TYPE_STRUCT,
    TYPE_FUNC,
    TYPE_ANY
} ZTypeKind;

const char *type_name(ZTypeKind kind);
ZTypeKind type_from_name(const char *name);
int type_is_compatible(ZTypeKind expected, ZTypeKind actual);

#endif /* ZEVQIR_TYPES_H */
