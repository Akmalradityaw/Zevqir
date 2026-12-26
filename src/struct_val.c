#include "struct_val.h"

#include <stdlib.h>
#include <string.h>

static char *dup_s(const char *s) {
    size_t n = strlen(s);
    char *c = malloc(n + 1);
    if (!c) return NULL;
    memcpy(c, s, n + 1);
    return c;
}

void struct_table_free(StructTable *t) {
    if (!t) return;
    for (size_t i = 0; i < t->count; i++) {
        free(t->items[i].name);
    }
    free(t->items);
    t->items = NULL;
    t->count = 0;
    t->cap = 0;
}

int struct_table_define(StructTable *t, const char *name, const AstNode *decl) {
    for (size_t i = 0; i < t->count; i++) {
        if (strcmp(t->items[i].name, name) == 0) {
            t->items[i].decl = decl;
            return 0;
        }
    }
    if (t->count >= t->cap) {
        size_t ncap = (t->cap == 0) ? 8 : t->cap * 2;
        ZStructDef *tmp = realloc(t->items, ncap * sizeof(*tmp));
        if (!tmp) return -1;
        t->items = tmp;
        t->cap = ncap;
    }
    char *copy = dup_s(name);
    if (!copy) return -1;
    t->items[t->count].name = copy;
    t->items[t->count].decl = decl;
    t->count++;
    return 0;
}

const ZStructDef *struct_table_lookup(const StructTable *t, const char *name) {
    if (!t || !name) return NULL;
    for (size_t i = 0; i < t->count; i++) {
        if (strcmp(t->items[i].name, name) == 0) return &t->items[i];
    }
    return NULL;
}

const AstNode *struct_find_method(const ZStructDef *def, const char *name) {
    if (!def || !def->decl || !name) return NULL;
    const AstList *ms = &def->decl->as.struct_decl.methods;
    for (size_t i = 0; i < ms->count; i++) {
        if (strcmp(ms->items[i]->as.fn_decl.name, name) == 0) return ms->items[i];
    }
    return NULL;
}

ZInstance *instance_new(const char *struct_name) {
    ZInstance *inst = calloc(1, sizeof(*inst));
    if (!inst) return NULL;
    inst->struct_name = dup_s(struct_name ? struct_name : "");
    inst->fields = map_new();
    if (!inst->struct_name || !inst->fields) {
        instance_free(inst);
        return NULL;
    }
    return inst;
}

ZInstance *instance_clone(const ZInstance *src) {
    if (!src) return NULL;
    ZInstance *dst = calloc(1, sizeof(*dst));
    if (!dst) return NULL;
    dst->struct_name = dup_s(src->struct_name);
    dst->fields = map_clone(src->fields);
    if (!dst->struct_name || !dst->fields) {
        instance_free(dst);
        return NULL;
    }
    return dst;
}

void instance_free(ZInstance *inst) {
    if (!inst) return;
    free(inst->struct_name);
    map_free(inst->fields);
    free(inst);
}
