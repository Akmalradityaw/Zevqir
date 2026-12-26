#include "closure.h"

#include <stdlib.h>
#include <string.h>

ZCell *zcell_new(ZValue initial) {
    ZCell *c = malloc(sizeof(*c));
    if (!c) { value_free(&initial); return NULL; }
    c->refcount = 1;
    c->val = initial;
    return c;
}

ZCell *zcell_retain(ZCell *c) {
    if (c) c->refcount++;
    return c;
}

void zcell_release(ZCell *c) {
    if (!c) return;
    if (--c->refcount == 0) {
        value_free(&c->val);
        free(c);
    }
}

ZClosure *zclosure_new_ast(const AstNode *decl) {
    ZClosure *cl = calloc(1, sizeof(*cl));
    if (!cl) return NULL;
    cl->refcount = 1;
    cl->decl = decl;
    return cl;
}

ZClosure *zclosure_retain(ZClosure *cl) {
    if (cl) cl->refcount++;
    return cl;
}

void zclosure_release(ZClosure *cl) {
    if (!cl) return;
    if (--cl->refcount == 0) {
        for (size_t i = 0; i < cl->cap_count; i++) {
            free(cl->caps[i].name);
            zcell_release(cl->caps[i].cell);
        }
        free(cl->caps);
        free(cl);
    }
}

int zclosure_add_cap(ZClosure *cl, const char *name, ZTypeKind t, int is_const, ZCell *cell) {
    if (!cl || !name || !cell) return -1;
    for (size_t i = 0; i < cl->cap_count; i++) {
        if (strcmp(cl->caps[i].name, name) == 0) return 0;
    }
    ZCapture *tmp = realloc(cl->caps, (cl->cap_count + 1) * sizeof(*tmp));
    if (!tmp) return -1;
    cl->caps = tmp;
    size_t n = strlen(name);
    char *copy = malloc(n + 1);
    if (!copy) return -1;
    memcpy(copy, name, n + 1);
    cl->caps[cl->cap_count].name = copy;
    cl->caps[cl->cap_count].declared_type = t;
    cl->caps[cl->cap_count].is_const = is_const;
    cl->caps[cl->cap_count].cell = zcell_retain(cell);
    cl->cap_count++;
    return 0;
}
