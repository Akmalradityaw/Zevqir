#define _XOPEN_SOURCE 700
#include "eval.h"
#include "builtins.h"
#include "closure.h"
#include "map.h"
#include "parser.h"
#include "pkg.h"

#ifdef _WIN32
#define Z_PATH_MAX _MAX_PATH
#else
#include <limits.h>
#define Z_PATH_MAX PATH_MAX
#endif
#include <stdlib.h>
#include <string.h>

static char *dup_cstr(const char *s) {
    size_t n = strlen(s);
    char *c = malloc(n + 1);
    if (!c) return NULL;
    memcpy(c, s, n + 1);
    return c;
}

int eval_func_define(FuncTable *t, const char *name, const AstNode *decl) {
    for (size_t i = 0; i < t->count; i++) {
        if (strcmp(t->items[i].name, name) == 0) {
            t->items[i].decl = decl;
            return 0;
        }
    }
    if (t->count >= t->cap) {
        size_t ncap = (t->cap == 0) ? 8 : t->cap * 2;
        ZFunc *tmp = realloc(t->items, ncap * sizeof(*tmp));
        if (!tmp) return -1;
        t->items = tmp;
        t->cap = ncap;
    }
    char *copy = dup_cstr(name);
    if (!copy) return -1;
    t->items[t->count].name = copy;
    t->items[t->count].decl = decl;
    t->count++;
    return 0;
}

const ZFunc *eval_func_lookup(const FuncTable *t, const char *name) {
    if (!t || !name) return NULL;
    for (size_t i = 0; i < t->count; i++) {
        if (strcmp(t->items[i].name, name) == 0) return &t->items[i];
    }
    return NULL;
}

int eval_call_fn(EvalContext *ctx, const AstNode *decl, ZInstance *self_inst,
                 const ZValue *args, size_t argc, ZValue *out, Diagnostic *err,
                 int call_line, int call_col) {
    const char *fname = decl->as.fn_decl.name;
    size_t expected = decl->as.fn_decl.pcount;
    size_t offset = 0;
    if (self_inst != NULL && expected > 0 && strcmp(decl->as.fn_decl.params[0].name, "self") == 0) {
        offset = 1;
    }
    if (argc != expected - offset) {
        diag_set(err, DIAG_TYPE, ctx->current_file, call_line, call_col,
                 "function '%s' expects %zu args, got %zu", fname, expected - offset, argc);
        return -1;
    }
    if (ctx->call_depth >= ZEVQIR_MAX_CALL_DEPTH) {
        diag_set(err, DIAG_RUNTIME, ctx->current_file, call_line, call_col,
                 "stack overflow (max depth %d)", ZEVQIR_MAX_CALL_DEPTH);
        return -1;
    }
    ctx->frames[ctx->call_depth].name = fname;
    ctx->frames[ctx->call_depth].file = ctx->current_file;
    ctx->frames[ctx->call_depth].line = call_line;
    ctx->call_depth++;

    Env local;
    env_init(&local, &ctx->root_env);
    if (offset == 1) {
        if (env_define(&local, "self", TYPE_STRUCT, 0, value_instance(instance_clone(self_inst)),
                       err, ctx->current_file, call_line, call_col) != 0) {
            env_free(&local); ctx->call_depth--; return -1;
        }
    }
    for (size_t i = 0; i < argc; i++) {
        const AstParam *pm = &decl->as.fn_decl.params[i + offset];
        ZTypeKind pt = pm->type_name ? type_from_name(pm->type_name) : TYPE_ANY;
        if (env_define(&local, pm->name, pt, 0, value_clone(&args[i]),
                       err, ctx->current_file, call_line, call_col) != 0) {
            env_free(&local); ctx->call_depth--; return -1;
        }
    }

    Env *saved_env = ctx->env;
    ControlSignal saved_ctrl = ctx->ctrl;
    ZValue saved_ret = ctx->ret_val;
    ctx->env = &local;
    ctx->ctrl = CTRL_NONE;
    ctx->ret_val = value_void();

    int rc = eval_block(ctx, &decl->as.fn_decl.body->as.block, &local, err);
    ControlSignal sig = ctx->ctrl;
    ZValue res = ctx->ret_val;

    /* Propagate mutations to self back to caller's instance */
    if (offset == 1 && rc == 0) {
        EnvEntry *se = env_lookup_local(&local, "self");
        ZValue *sp = se ? env_entry_ptr(se) : NULL;
        if (sp && sp->kind == TYPE_STRUCT && sp->as.inst) {
            map_free(self_inst->fields);
            self_inst->fields = map_clone(sp->as.inst->fields);
        }
    }

    ctx->env = saved_env;
    ctx->ctrl = saved_ctrl;
    ctx->ret_val = saved_ret;
    env_free(&local);
    ctx->call_depth--;

    if (rc != 0) {
        value_free(&res);
        if (sig == CTRL_THROW) ctx->ctrl = CTRL_THROW;
        return -1;
    }

    ZTypeKind expected_ret = decl->as.fn_decl.ret_type ? type_from_name(decl->as.fn_decl.ret_type) : TYPE_ANY;
    if (sig == CTRL_RETURN) {
        if (expected_ret == TYPE_VOID && res.kind != TYPE_VOID) {
            value_free(&res);
            diag_set(err, DIAG_TYPE, ctx->current_file, call_line, call_col,
                     "void function '%s' cannot return a value", fname);
            return -1;
        }
        if (expected_ret != TYPE_VOID && expected_ret != TYPE_ANY && !type_is_compatible(expected_ret, res.kind)) {
            ZTypeKind actual = res.kind;
            value_free(&res);
            diag_set(err, DIAG_TYPE, ctx->current_file, call_line, call_col,
                     "function '%s' must return %s, got %s", fname, type_name(expected_ret), type_name(actual));
            return -1;
        }
        *out = res;
        return 0;
    }
    value_free(&res);
    if (decl->as.fn_decl.ret_type && expected_ret != TYPE_VOID && expected_ret != TYPE_ANY) {
        diag_set(err, DIAG_RUNTIME, ctx->current_file, call_line, call_col,
                 "function '%s' finished without returning %s", fname, type_name(expected_ret));
        return -1;
    }
    *out = value_null();
    return 0;
}

int eval_call_closure(EvalContext *ctx, ZClosure *cl, const ZValue *args, size_t argc,
                      ZValue *out, Diagnostic *err, int call_line, int call_col) {
    if (!cl || !cl->decl) {
        diag_set(err, DIAG_RUNTIME, ctx->current_file, call_line, call_col, "invalid closure");
        return -1;
    }
    const AstNode *decl = cl->decl;
    if (argc != decl->as.fn_decl.pcount) {
        diag_set(err, DIAG_TYPE, ctx->current_file, call_line, call_col,
                 "closure expects %zu args, got %zu", decl->as.fn_decl.pcount, argc);
        return -1;
    }
    if (ctx->call_depth >= ZEVQIR_MAX_CALL_DEPTH) {
        diag_set(err, DIAG_RUNTIME, ctx->current_file, call_line, call_col,
                 "stack overflow (max depth %d)", ZEVQIR_MAX_CALL_DEPTH);
        return -1;
    }
    ctx->frames[ctx->call_depth].name = decl->as.fn_decl.name ? decl->as.fn_decl.name : "<anon>";
    ctx->frames[ctx->call_depth].file = ctx->current_file;
    ctx->frames[ctx->call_depth].line = call_line;
    ctx->call_depth++;

    Env cap_env;
    env_init(&cap_env, &ctx->root_env);
    for (size_t i = 0; i < cl->cap_count; i++) {
        env_define_cell(&cap_env, cl->caps[i].name, cl->caps[i].declared_type,
                        cl->caps[i].is_const, cl->caps[i].cell);
    }
    Env local;
    env_init(&local, &cap_env);
    for (size_t i = 0; i < argc; i++) {
        const AstParam *pm = &decl->as.fn_decl.params[i];
        ZTypeKind pt = pm->type_name ? type_from_name(pm->type_name) : TYPE_ANY;
        if (env_define(&local, pm->name, pt, 0, value_clone(&args[i]),
                       err, ctx->current_file, call_line, call_col) != 0) {
            env_free(&local); env_free(&cap_env); ctx->call_depth--; return -1;
        }
    }
    Env *saved_env = ctx->env;
    ControlSignal saved_ctrl = ctx->ctrl;
    ZValue saved_ret = ctx->ret_val;
    ctx->env = &local;
    ctx->ctrl = CTRL_NONE;
    ctx->ret_val = value_void();
    int rc = eval_block(ctx, &decl->as.fn_decl.body->as.block, &local, err);
    ControlSignal sig = ctx->ctrl;
    ZValue res = ctx->ret_val;
    ctx->env = saved_env;
    ctx->ctrl = saved_ctrl;
    ctx->ret_val = saved_ret;
    env_free(&local);
    env_free(&cap_env);
    ctx->call_depth--;
    if (rc != 0) {
        value_free(&res);
        if (sig == CTRL_THROW) ctx->ctrl = CTRL_THROW;
        return -1;
    }
    if (sig == CTRL_RETURN) { *out = res; return 0; }
    value_free(&res);
    *out = value_null();
    return 0;
}

int eval_call_by_name(EvalContext *ctx, const char *name, const ZValue *args, size_t argc,
                      ZValue *out, Diagnostic *err, int line, int col) {
    const ZFunc *fn = eval_func_lookup(&ctx->funcs, name);
    if (fn) {
        return eval_call_fn(ctx, fn->decl, NULL, args, argc, out, err, line, col);
    }
    return builtin_dispatch(ctx, name, args, argc, out, err, line, col);
}

static char *dirname_dup(const char *path) {
    const char *slash = strrchr(path, '/');
#ifdef _WIN32
    const char *bslash = strrchr(path, '\\');
    if (bslash && (!slash || bslash > slash)) slash = bslash;
#endif
    if (!slash) return dup_cstr(".");
    size_t n = (size_t)(slash - path);
    if (n == 0) return dup_cstr("/");
    char *c = malloc(n + 1);
    if (!c) return NULL;
    memcpy(c, path, n);
    c[n] = '\0';
    return c;
}

static int is_abs_path(const char *p) {
    if (p[0] == '/') return 1;
#ifdef _WIN32
    if (p[0] == '\\') return 1;
    if (((p[0] >= 'A' && p[0] <= 'Z') || (p[0] >= 'a' && p[0] <= 'z')) && p[1] == ':') return 1;
#endif
    return 0;
}

int eval_import(EvalContext *ctx, const char *rel_path, int line, int col, Diagnostic *err) {
    if (!rel_path || rel_path[0] == '\0') {
        diag_set(err, DIAG_IO, ctx->current_file, line, col, "empty import path");
        return -1;
    }
    char *joined = NULL;
    if (strncmp(rel_path, "pkg:", 4) == 0) {
        char pkg_file[512];
        if (pkg_resolve_import(ctx->current_file, rel_path + 4, pkg_file, sizeof(pkg_file), err) != 0) return -1;
        joined = dup_cstr(pkg_file);
    } else if (is_abs_path(rel_path)) {
        joined = dup_cstr(rel_path);
    } else {
        char *dir = dirname_dup(ctx->current_file ? ctx->current_file : ".");
        if (!dir) return -1;
        size_t n = strlen(dir) + 1 + strlen(rel_path) + 1;
        joined = malloc(n);
        if (!joined) { free(dir); return -1; }
        snprintf(joined, n, "%s/%s", dir, rel_path);
        free(dir);
    }
    char resolved[Z_PATH_MAX];
#ifdef _WIN32
    const char *key = _fullpath(resolved, joined, Z_PATH_MAX) ? resolved : joined;
#else
    const char *key = realpath(joined, resolved) ? resolved : joined;
#endif
    for (size_t i = 0; i < ctx->modules.count; i++) {
        if (strcmp(ctx->modules.items[i].abs_path, key) == 0) {
            free(joined);
            if (ctx->modules.items[i].state == MOD_LOADING) {
                diag_set(err, DIAG_RUNTIME, ctx->current_file, line, col,
                         "circular import detected: %s", rel_path);
                return -1;
            }
            return 0;
        }
    }
    SourceBuffer buf;
    if (file_load(joined, &buf, err) != 0) {
        free(joined);
        return -1;
    }
    free(joined);

    if (ctx->modules.count >= ctx->modules.cap) {
        size_t ncap = (ctx->modules.cap == 0) ? 8 : ctx->modules.cap * 2;
        ModuleEntry *tmp = realloc(ctx->modules.items, ncap * sizeof(*tmp));
        if (!tmp) { file_free(&buf); return -1; }
        ctx->modules.items = tmp;
        ctx->modules.cap = ncap;
    }
    size_t idx = ctx->modules.count++;
    ModuleEntry *me = &ctx->modules.items[idx];
    memset(me, 0, sizeof(*me));
    me->abs_path = dup_cstr(key);
    me->source = buf;
    me->state = MOD_LOADING;

    if (parser_parse_program(me->source.data, me->source.path, &me->prog, err) != 0) {
        me->state = MOD_LOADED;
        return -1;
    }
    const char *prev_file = ctx->current_file;
    ctx->current_file = ctx->modules.items[idx].source.path;
    int rc = eval_program(ctx, &ctx->modules.items[idx].prog, err);
    ctx->current_file = prev_file;
    ctx->modules.items[idx].state = MOD_LOADED;
    return rc;
}
