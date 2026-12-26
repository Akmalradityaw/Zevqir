#include "types.h"

#include <string.h>

const char *type_name(ZTypeKind kind) {
    switch (kind) {
        case TYPE_INT: return "int";
        case TYPE_FLOAT: return "float";
        case TYPE_BOOL: return "bool";
        case TYPE_CHAR: return "char";
        case TYPE_STRING: return "string";
        case TYPE_NULL: return "null";
        case TYPE_VOID: return "void";
        case TYPE_ARRAY: return "array";
        case TYPE_MAP: return "map";
        case TYPE_STRUCT: return "struct";
        case TYPE_FUNC: return "func";
        case TYPE_ANY: return "any";
        case TYPE_UNKNOWN:
        default: return "unknown";
    }
}

ZTypeKind type_from_name(const char *name) {
    if (name == NULL) return TYPE_UNKNOWN;
    if (strcmp(name, "int") == 0) return TYPE_INT;
    if (strcmp(name, "float") == 0 || strcmp(name, "double") == 0) return TYPE_FLOAT;
    if (strcmp(name, "bool") == 0) return TYPE_BOOL;
    if (strcmp(name, "char") == 0) return TYPE_CHAR;
    if (strcmp(name, "string") == 0) return TYPE_STRING;
    if (strcmp(name, "null") == 0) return TYPE_NULL;
    if (strcmp(name, "void") == 0) return TYPE_VOID;
    if (strcmp(name, "array") == 0) return TYPE_ARRAY;
    if (strcmp(name, "map") == 0) return TYPE_MAP;
    if (strcmp(name, "func") == 0) return TYPE_FUNC;
    if (strcmp(name, "any") == 0) return TYPE_ANY;
    if (name[0] >= 'A' && name[0] <= 'Z') return TYPE_STRUCT;
    return TYPE_UNKNOWN;
}

int type_is_compatible(ZTypeKind expected, ZTypeKind actual) {
    if (expected == TYPE_ANY || expected == TYPE_UNKNOWN) return 1;
    if (expected == actual) return 1;
    if (actual == TYPE_NULL && (expected == TYPE_STRING || expected == TYPE_ARRAY ||
                                expected == TYPE_MAP || expected == TYPE_STRUCT ||
                                expected == TYPE_FUNC)) {
        return 1;
    }
    return 0;
}
