#ifndef ZEVQIR_ENV_H
#define ZEVQIR_ENV_H

#include <stddef.h>
#include "diag.h"
#include "value.h"

typedef struct {
    char *name;
    ZTypeKind declared_type;
    int is_const;
    ZValue val;
} EnvEntry;

typedef struct Env {
    struct Env *parent;
    EnvEntry *items;
    size_t count;
    size_t cap;
} Env;

void env_init(Env *env, Env *parent);
void env_free(Env *env);
void env_clear(Env *env);
EnvEntry *env_lookup_local(Env *env, const char *name);
EnvEntry *env_lookup(Env *env, const char *name);
int env_define(Env *env, const char *name, ZTypeKind type, int is_const, ZValue val,
               Diagnostic *err, const char *file, int line, int col);
int env_assign(Env *env, const char *name, ZValue val,
               Diagnostic *err, const char *file, int line, int col);

#endif /* ZEVQIR_ENV_H */
