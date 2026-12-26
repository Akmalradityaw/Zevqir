#include "env.h"
#include "closure.h"

#include <stdlib.h>
#include <string.h>

static char *dup_name(const char *s) {
    size_t n = strlen(s);
    char *c = malloc(n + 1);
    if (!c) return NULL;
    memcpy(c, s, n + 1);
    return c;
}

void env_init(Env *env, Env *parent) {
    memset(env, 0, sizeof(*env));
    env->parent = parent;
}

void env_clear(Env *env) {
    if (!env) return;
    for (size_t i = 0; i < env->count; i++) {
        free(env->items[i].name);
        if (env->items[i].cell) zcell_release(env->items[i].cell);
        else value_free(&env->items[i].val);
    }
    free(env->items);
    env->items = NULL;
    env->count = 0;
    env->cap = 0;
}

void env_free(Env *env) {
    env_clear(env);
    if (env) env->parent = NULL;
}

EnvEntry *env_lookup_local(Env *env, const char *name) {
    if (!env || !name) return NULL;
    for (size_t i = 0; i < env->count; i++) {
        if (strcmp(env->items[i].name, name) == 0) return &env->items[i];
    }
    return NULL;
}

EnvEntry *env_lookup(Env *env, const char *name) {
    for (Env *cur = env; cur != NULL; cur = cur->parent) {
        EnvEntry *e = env_lookup_local(cur, name);
        if (e) return e;
    }
    return NULL;
}

int env_define(Env *env, const char *name, ZTypeKind type, int is_const, ZValue val,
               Diagnostic *err, const char *file, int line, int col) {
    if (env_lookup_local(env, name) != NULL) {
        value_free(&val);
        diag_set(err, DIAG_TYPE, file, line, col, "variable '%s' already defined in this scope", name);
        return -1;
    }
    ZTypeKind effective = (type == TYPE_UNKNOWN) ? val.kind : type;
    if (!type_is_compatible(effective, val.kind)) {
        ZTypeKind actual = val.kind;
        value_free(&val);
        diag_set(err, DIAG_TYPE, file, line, col, "cannot initialize '%s' of type %s with %s",
                 name, type_name(effective), type_name(actual));
        return -1;
    }
    if (env->count >= env->cap) {
        size_t ncap = (env->cap == 0) ? 8 : env->cap * 2;
        EnvEntry *tmp = realloc(env->items, ncap * sizeof(*tmp));
        if (!tmp) {
            value_free(&val);
            diag_set(err, DIAG_RUNTIME, file, line, col, "out of memory in environment");
            return -1;
        }
        env->items = tmp;
        env->cap = ncap;
    }
    char *copy = dup_name(name);
    if (!copy) {
        value_free(&val);
        diag_set(err, DIAG_RUNTIME, file, line, col, "out of memory copying variable name");
        return -1;
    }
    env->items[env->count].name = copy;
    env->items[env->count].declared_type = effective;
    env->items[env->count].is_const = is_const ? 1 : 0;
    env->items[env->count].val = val;
    env->items[env->count].cell = NULL;
    env->count++;
    return 0;
}

ZCell *env_entry_promote(EnvEntry *e) {
    if (!e) return NULL;
    if (!e->cell) {
        e->cell = zcell_new(e->val);
        e->val = value_null();
    }
    return e->cell;
}

ZValue *env_entry_ptr(EnvEntry *e) {
    return e->cell ? &e->cell->val : &e->val;
}

int env_define_cell(Env *env, const char *name, ZTypeKind type, int is_const, ZCell *cell) {
    if (env->count >= env->cap) {
        size_t ncap = (env->cap == 0) ? 8 : env->cap * 2;
        EnvEntry *tmp = realloc(env->items, ncap * sizeof(*tmp));
        if (!tmp) return -1;
        env->items = tmp;
        env->cap = ncap;
    }
    char *copy = dup_name(name);
    if (!copy) return -1;
    env->items[env->count].name = copy;
    env->items[env->count].declared_type = type;
    env->items[env->count].is_const = is_const ? 1 : 0;
    env->items[env->count].val = value_null();
    env->items[env->count].cell = zcell_retain(cell);
    env->count++;
    return 0;
}

int env_assign(Env *env, const char *name, ZValue val,
               Diagnostic *err, const char *file, int line, int col) {
    EnvEntry *e = env_lookup(env, name);
    if (!e) {
        value_free(&val);
        diag_set(err, DIAG_RUNTIME, file, line, col, "undefined variable '%s'", name);
        return -1;
    }
    if (e->is_const) {
        value_free(&val);
        diag_set(err, DIAG_TYPE, file, line, col, "cannot assign to const variable '%s'", name);
        return -1;
    }
    if (!type_is_compatible(e->declared_type, val.kind)) {
        ZTypeKind actual = val.kind;
        value_free(&val);
        diag_set(err, DIAG_TYPE, file, line, col, "cannot assign %s to '%s' of type %s",
                 type_name(actual), name, type_name(e->declared_type));
        return -1;
    }
    ZValue *slot = env_entry_ptr(e);
    value_free(slot);
    *slot = val;
    return 0;
}
