#ifndef ZEVQIR_STRUCT_VAL_H
#define ZEVQIR_STRUCT_VAL_H

#include <stddef.h>
#include "ast.h"
#include "map.h"

typedef struct {
    char *name;
    const AstNode *decl;
} ZStructDef;

struct ZInstance {
    char *struct_name;
    ZMap *fields;
};

typedef struct {
    ZStructDef *items;
    size_t count;
    size_t cap;
} StructTable;

void struct_table_free(StructTable *t);
int struct_table_define(StructTable *t, const char *name, const AstNode *decl);
const ZStructDef *struct_table_lookup(const StructTable *t, const char *name);
const AstNode *struct_find_method(const ZStructDef *def, const char *name);
ZInstance *instance_new(const char *struct_name);
ZInstance *instance_clone(const ZInstance *src);
void instance_free(ZInstance *inst);

#endif /* ZEVQIR_STRUCT_VAL_H */
