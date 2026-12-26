#include "eval.h"
#include "array.h"
#include "cast.h"
#include "closure.h"
#include "map.h"

#include <stdlib.h>
#include <string.h>

void eval_ctx_init(EvalContext *ctx, const char *file) {
    memset(ctx, 0, sizeof(*ctx));
    env_init(&ctx->root_env, NULL);
    ctx->env = &ctx->root_env;
    ctx->current_file = file ? file : "<input>";
    ctx->ret_val = value_void();
    ctx->pending_err = value_null();
}

void eval_ctx_free(EvalContext *ctx) {
    if (!ctx) return;
    value_free(&ctx->ret_val);
    value_free(&ctx->pending_err);
    for (size_t i = 0; i < ctx->funcs.count; i++) free(ctx->funcs.items[i].name);
    free(ctx->funcs.items);
    struct_table_free(&ctx->structs);
    for (size_t i = 0; i < ctx->modules.count; i++) {
        ast_program_free(&ctx->modules.items[i].prog);
        file_free(&ctx->modules.items[i].source);
        free(ctx->modules.items[i].abs_path);
    }
    free(ctx->modules.items);
    env_free(&ctx->root_env);
    memset(ctx, 0, sizeof(*ctx));
}

void eval_print_stacktrace(FILE *stream, const EvalContext *ctx) {
    if (!stream || !ctx || ctx->call_depth <= 0) return;
    fprintf(stream, "Call stack:\n");
    int shown = 0;
    for (int i = ctx->call_depth - 1; i >= 0 && shown < 16; i--, shown++) {
        fprintf(stream, "  at %s (%s:%d)\n", ctx->frames[i].name, ctx->frames[i].file, ctx->frames[i].line);
    }
}

void eval_raise_diag(EvalContext *ctx, const Diagnostic *err) {
    value_free(&ctx->pending_err);
    ZMap *m = map_new();
    if (m) {
        map_set(m, "kind", value_string_cstr(diag_kind_name(err->kind)));
        map_set(m, "message", value_string_cstr(err->message));
        map_set(m, "line", value_int(err->line));
        ctx->pending_err = value_map(m);
    } else {
        ctx->pending_err = value_string_cstr(err->message);
    }
    ctx->ctrl = CTRL_THROW;
}

int eval_to_diag(const EvalContext *ctx, Diagnostic *out) {
    if (!out || ctx->ctrl != CTRL_THROW) return 0;
    if (ctx->pending_err.kind == TYPE_MAP && ctx->pending_err.as.map) {
        ZValue kind = value_null(), msg = value_null(), line = value_int(0);
        map_get(ctx->pending_err.as.map, "kind", &kind);
        map_get(ctx->pending_err.as.map, "message", &msg);
        map_get(ctx->pending_err.as.map, "line", &line);
        DiagKind dk = DIAG_RUNTIME;
        if (kind.kind == TYPE_STRING && kind.as.str) {
            if (strcmp(kind.as.str->data, "TYPE") == 0) dk = DIAG_TYPE;
            else if (strcmp(kind.as.str->data, "IO") == 0) dk = DIAG_IO;
        }
        diag_set(out, dk, ctx->current_file, (int)line.as.int_val, 0, "%s",
                 (msg.kind == TYPE_STRING && msg.as.str) ? msg.as.str->data : "thrown error");
        value_free(&kind); value_free(&msg); value_free(&line);
    } else {
        char *s = value_to_cstr(&ctx->pending_err);
        diag_set(out, DIAG_RUNTIME, ctx->current_file, 0, 0, "%s", s ? s : "thrown error");
        free(s);
    }
    return 1;
}

static int step_guard(EvalContext *ctx, int line, int col, Diagnostic *err) {
    ctx->steps++;
    if (ctx->max_steps > 0 && ctx->steps > ctx->max_steps) {
        diag_set(err, DIAG_RUNTIME, ctx->current_file, line, col,
                 "exceeded max execution steps (%llu)", (unsigned long long)ctx->max_steps);
        return -1;
    }
    return 0;
}

static int eval_assign(EvalContext *ctx, const AstNode *node, ZValue *out, Diagnostic *err) {
    const AstNode *tgt = node->as.assign.target;
    ZValue rhs = value_null();
    if (eval_expr(ctx, node->as.assign.value, &rhs, err) != 0) return -1;

    TokenType op = node->as.assign.op;
    TokenType bin_op = TOKEN_EOF;
    if (op == TOKEN_PLUS_EQ) bin_op = TOKEN_PLUS;
    else if (op == TOKEN_MINUS_EQ) bin_op = TOKEN_MINUS;
    else if (op == TOKEN_STAR_EQ) bin_op = TOKEN_STAR;
    else if (op == TOKEN_SLASH_EQ) bin_op = TOKEN_SLASH;
    else if (op == TOKEN_PERCENT_EQ) bin_op = TOKEN_PERCENT;

    if (tgt->kind == AST_IDENT) {
        if (bin_op != TOKEN_EOF) {
            EnvEntry *e = env_lookup(ctx->env, tgt->as.str_val);
            if (!e) { value_free(&rhs); diag_set(err, DIAG_RUNTIME, ctx->current_file, tgt->line, tgt->col, "undefined variable '%s'", tgt->as.str_val); return -1; }
            ZValue res = value_null();
            if (eval_binary(node, bin_op, env_entry_ptr(e), &rhs, &res, err, ctx->current_file) != 0) { value_free(&rhs); return -1; }
            value_free(&rhs);
            rhs = res;
        }
        ZValue ret = value_clone(&rhs);
        if (env_assign(ctx->env, tgt->as.str_val, rhs, err, ctx->current_file, tgt->line, tgt->col) != 0) { value_free(&ret); return -1; }
        *out = ret;
        return 0;
    }
    if (tgt->kind == AST_INDEX) {
        ZValue obj = value_null(), idx = value_null();
        if (eval_expr(ctx, tgt->as.index.object, &obj, err) != 0 ||
            eval_expr(ctx, tgt->as.index.index, &idx, err) != 0) {
            value_free(&obj); value_free(&idx); value_free(&rhs); return -1;
        }
        int rc = -1;
        if (tgt->as.index.object->kind == AST_IDENT) {
            EnvEntry *e = env_lookup(ctx->env, tgt->as.index.object->as.str_val);
            ZValue *ep = e ? env_entry_ptr(e) : NULL;
            if (ep && ep->kind == TYPE_ARRAY && idx.kind == TYPE_INT) {
                rc = array_set(ep->as.arr, idx.as.int_val, value_clone(&rhs), err, ctx->current_file, tgt->line, tgt->col);
            } else if (ep && ep->kind == TYPE_MAP && idx.kind == TYPE_STRING && idx.as.str) {
                rc = map_set(ep->as.map, idx.as.str->data, value_clone(&rhs));
            } else {
                diag_set(err, DIAG_TYPE, ctx->current_file, tgt->line, tgt->col, "invalid index assignment");
            }
        } else {
            diag_set(err, DIAG_TYPE, ctx->current_file, tgt->line, tgt->col, "invalid index assignment target");
        }
        value_free(&obj); value_free(&idx);
        if (rc != 0) { value_free(&rhs); return -1; }
        *out = rhs;
        return 0;
    }
    if (tgt->kind == AST_MEMBER && tgt->as.member.object->kind == AST_IDENT) {
        EnvEntry *e = env_lookup(ctx->env, tgt->as.member.object->as.str_val);
        ZValue *ep = e ? env_entry_ptr(e) : NULL;
        if (!ep || ep->kind != TYPE_STRUCT || !ep->as.inst) {
            value_free(&rhs);
            diag_set(err, DIAG_TYPE, ctx->current_file, tgt->line, tgt->col, "member assignment requires struct instance");
            return -1;
        }
        if (bin_op != TOKEN_EOF) {
            ZValue cur = value_null(), res = value_null();
            if (map_get_checked(ep->as.inst->fields, tgt->as.member.field, &cur, err, ctx->current_file, tgt->line, tgt->col) != 0) {
                value_free(&rhs); return -1;
            }
            if (eval_binary(node, bin_op, &cur, &rhs, &res, err, ctx->current_file) != 0) {
                value_free(&cur); value_free(&rhs); return -1;
            }
            value_free(&cur); value_free(&rhs); rhs = res;
        }
        map_set(ep->as.inst->fields, tgt->as.member.field, value_clone(&rhs));
        *out = rhs;
        return 0;
    }
    value_free(&rhs);
    diag_set(err, DIAG_TYPE, ctx->current_file, node->line, node->col, "invalid assignment target");
    return -1;
}

int eval_expr(EvalContext *ctx, const AstNode *node, ZValue *out, Diagnostic *err) {
    *out = value_null();
    if (!node) return 0;
    if (step_guard(ctx, node->line, node->col, err) != 0) return -1;
    switch (node->kind) {
        case AST_INT: *out = value_int(node->as.int_val); return 0;
        case AST_FLOAT: *out = value_float(node->as.float_val); return 0;
        case AST_BOOL: *out = value_bool(node->as.bool_val); return 0;
        case AST_CHAR: *out = value_char(node->as.char_val); return 0;
        case AST_STRING: *out = value_string_cstr(node->as.str_val); return 0;
        case AST_NULL: *out = value_null(); return 0;
        case AST_IDENT: {
            EnvEntry *e = env_lookup(ctx->env, node->as.str_val);
            if (!e) { diag_set(err, DIAG_RUNTIME, ctx->current_file, node->line, node->col, "undefined variable '%s'", node->as.str_val); return -1; }
            *out = value_clone(env_entry_ptr(e));
            return 0;
        }
        case AST_FN_EXPR: {
            ZClosure *cl = zclosure_new_ast(node);
            if (!cl) return -1;
            for (Env *sc = ctx->env; sc && sc != &ctx->root_env; sc = sc->parent) {
                for (size_t i = 0; i < sc->count; i++) {
                    ZCell *cell = env_entry_promote(&sc->items[i]);
                    if (cell) zclosure_add_cap(cl, sc->items[i].name, sc->items[i].declared_type, sc->items[i].is_const, cell);
                }
            }
            *out = value_func(cl);
            return 0;
        }
        case AST_UNARY: {
            ZValue r = value_null();
            if (eval_expr(ctx, node->as.unary.right, &r, err) != 0) return -1;
            int rc = eval_unary(node, node->as.unary.op, &r, out, err, ctx->current_file);
            value_free(&r);
            return rc;
        }
        case AST_BINARY: {
            ZValue l = value_null(), r = value_null();
            if (eval_expr(ctx, node->as.binary.left, &l, err) != 0) return -1;
            if (node->as.binary.op == TOKEN_AND || node->as.binary.op == TOKEN_OR) {
                if (l.kind != TYPE_BOOL) {
                    diag_set(err, DIAG_TYPE, ctx->current_file, node->line, node->col, "logical operator requires bool");
                    value_free(&l); return -1;
                }
                if (node->as.binary.op == TOKEN_AND && !l.as.bool_val) { *out = value_bool(0); return 0; }
                if (node->as.binary.op == TOKEN_OR && l.as.bool_val) { *out = value_bool(1); return 0; }
                if (eval_expr(ctx, node->as.binary.right, &r, err) != 0) return -1;
                if (r.kind != TYPE_BOOL) {
                    diag_set(err, DIAG_TYPE, ctx->current_file, node->line, node->col, "logical operator requires bool");
                    value_free(&r); return -1;
                }
                *out = value_bool(r.as.bool_val);
                return 0;
            }
            if (eval_expr(ctx, node->as.binary.right, &r, err) != 0) { value_free(&l); return -1; }
            int rc = eval_binary(node, node->as.binary.op, &l, &r, out, err, ctx->current_file);
            value_free(&l); value_free(&r);
            return rc;
        }
        case AST_TERNARY: {
            ZValue c = value_null();
            if (eval_expr(ctx, node->as.ternary.cond, &c, err) != 0) return -1;
            if (c.kind != TYPE_BOOL) { value_free(&c); diag_set(err, DIAG_TYPE, ctx->current_file, node->line, node->col, "ternary condition must be bool"); return -1; }
            int truth = c.as.bool_val;
            return eval_expr(ctx, truth ? node->as.ternary.then_e : node->as.ternary.else_e, out, err);
        }
        case AST_CAST: {
            ZValue v = value_null();
            if (eval_expr(ctx, node->as.cast.expr, &v, err) != 0) return -1;
            ZTypeKind tk = type_from_name(node->as.cast.type_name);
            int rc = value_cast(&v, tk, out, err, ctx->current_file, node->line, node->col);
            value_free(&v);
            return rc;
        }
        case AST_ASSIGN: return eval_assign(ctx, node, out, err);
        case AST_ARRAY: {
            ZArray *arr = array_new();
            for (size_t i = 0; i < node->as.array_items.count; i++) {
                ZValue el = value_null();
                if (eval_expr(ctx, node->as.array_items.items[i], &el, err) != 0) { array_free(arr); return -1; }
                array_push(arr, el);
            }
            *out = value_array(arr);
            return 0;
        }
        case AST_MAP: {
            ZMap *m = map_new();
            for (size_t i = 0; i < node->as.map_items.count; i++) {
                ZValue v = value_null();
                if (eval_expr(ctx, node->as.map_items.items[i].val, &v, err) != 0) { map_free(m); return -1; }
                map_set(m, node->as.map_items.items[i].key, v);
            }
            *out = value_map(m);
            return 0;
        }
        case AST_INDEX: {
            ZValue obj = value_null(), idx = value_null();
            if (eval_expr(ctx, node->as.index.object, &obj, err) != 0 || eval_expr(ctx, node->as.index.index, &idx, err) != 0) {
                value_free(&obj); value_free(&idx); return -1;
            }
            int rc = -1;
            if (obj.kind == TYPE_ARRAY && idx.kind == TYPE_INT) {
                rc = array_get(obj.as.arr, idx.as.int_val, out, err, ctx->current_file, node->line, node->col);
            } else if (obj.kind == TYPE_MAP && idx.kind == TYPE_STRING && idx.as.str) {
                rc = map_get_checked(obj.as.map, idx.as.str->data, out, err, ctx->current_file, node->line, node->col);
            } else if (obj.kind == TYPE_STRING && idx.kind == TYPE_INT && obj.as.str) {
                if (idx.as.int_val < 0 || (size_t)idx.as.int_val >= obj.as.str->len) {
                    diag_set(err, DIAG_RUNTIME, ctx->current_file, node->line, node->col, "string index out of bounds");
                } else { *out = value_char(obj.as.str->data[idx.as.int_val]); rc = 0; }
            } else {
                diag_set(err, DIAG_TYPE, ctx->current_file, node->line, node->col, "invalid index operation");
            }
            value_free(&obj); value_free(&idx);
            return rc;
        }
        case AST_MEMBER: {
            ZValue obj = value_null();
            if (eval_expr(ctx, node->as.member.object, &obj, err) != 0) return -1;
            int rc = -1;
            if (obj.kind == TYPE_STRUCT && obj.as.inst) {
                rc = map_get_checked(obj.as.inst->fields, node->as.member.field, out, err, ctx->current_file, node->line, node->col);
            } else if (obj.kind == TYPE_MAP && obj.as.map) {
                rc = map_get_checked(obj.as.map, node->as.member.field, out, err, ctx->current_file, node->line, node->col);
            } else {
                diag_set(err, DIAG_TYPE, ctx->current_file, node->line, node->col, "cannot access '.%s' on %s", node->as.member.field, type_name(obj.kind));
            }
            value_free(&obj);
            return rc;
        }
        case AST_STRUCT_LIT: {
            const ZStructDef *def = struct_table_lookup(&ctx->structs, node->as.struct_lit.name);
            if (!def) { diag_set(err, DIAG_TYPE, ctx->current_file, node->line, node->col, "unknown struct '%s'", node->as.struct_lit.name); return -1; }
            ZInstance *inst = instance_new(def->name);
            for (size_t i = 0; i < node->as.struct_lit.count; i++) {
                ZValue fv = value_null();
                if (eval_expr(ctx, node->as.struct_lit.fields[i].val, &fv, err) != 0) { instance_free(inst); return -1; }
                map_set(inst->fields, node->as.struct_lit.fields[i].key, fv);
            }
            for (size_t i = 0; i < def->decl->as.struct_decl.fcount; i++) {
                const AstParam *fp = &def->decl->as.struct_decl.fields[i];
                ZValue fv = value_null();
                if (!map_get(inst->fields, fp->name, &fv)) {
                    instance_free(inst);
                    diag_set(err, DIAG_TYPE, ctx->current_file, node->line, node->col, "missing struct field '%s'", fp->name);
                    return -1;
                }
                ZTypeKind expected = type_from_name(fp->type_name);
                if (!type_is_compatible(expected, fv.kind)) {
                    ZTypeKind actual = fv.kind;
                    value_free(&fv); instance_free(inst);
                    diag_set(err, DIAG_TYPE, ctx->current_file, node->line, node->col, "field '%s' expects %s, got %s", fp->name, type_name(expected), type_name(actual));
                    return -1;
                }
                value_free(&fv);
            }
            *out = value_instance(inst);
            return 0;
        }
        case AST_CALL: {
            size_t argc = node->as.call.args.count;
            const AstNode *callee = node->as.call.callee;
            /* Mutate array/map variables in place for push/pop/remove */
            if (callee->kind == AST_IDENT && argc >= 1 &&
                node->as.call.args.items[0]->kind == AST_IDENT &&
                (strcmp(callee->as.str_val, "push") == 0 ||
                 strcmp(callee->as.str_val, "pop") == 0 ||
                 strcmp(callee->as.str_val, "remove") == 0)) {
                EnvEntry *target = env_lookup(ctx->env, node->as.call.args.items[0]->as.str_val);
                if (target) {
                    ZValue *tp = env_entry_ptr(target);
                    const char *fn = callee->as.str_val;
                    if (strcmp(fn, "push") == 0 && argc == 2 && tp->kind == TYPE_ARRAY) {
                        ZValue v = value_null();
                        if (eval_expr(ctx, node->as.call.args.items[1], &v, err) != 0) return -1;
                        array_push(tp->as.arr, v);
                        *out = value_int((int64_t)tp->as.arr->len);
                        return 0;
                    }
                    if (strcmp(fn, "pop") == 0 && argc == 1 && tp->kind == TYPE_ARRAY) {
                        return array_pop(tp->as.arr, out, err, ctx->current_file, node->line, node->col);
                    }
                    if (strcmp(fn, "remove") == 0 && argc == 2 && tp->kind == TYPE_MAP) {
                        ZValue k = value_null();
                        if (eval_expr(ctx, node->as.call.args.items[1], &k, err) != 0) return -1;
                        if (k.kind != TYPE_STRING || !k.as.str) {
                            value_free(&k);
                            diag_set(err, DIAG_TYPE, ctx->current_file, node->line, node->col, "remove expects string key");
                            return -1;
                        }
                        *out = value_bool(map_remove(tp->as.map, k.as.str->data));
                        value_free(&k);
                        return 0;
                    }
                }
            }
            ZValue *args = argc ? calloc(argc, sizeof(*args)) : NULL;
            for (size_t i = 0; i < argc; i++) {
                if (eval_expr(ctx, node->as.call.args.items[i], &args[i], err) != 0) {
                    for (size_t j = 0; j < i; j++) value_free(&args[j]);
                    free(args);
                    return -1;
                }
            }
            int rc = -1;
            if (callee->kind == AST_IDENT) {
                EnvEntry *ve = env_lookup(ctx->env, callee->as.str_val);
                if (ve && env_entry_ptr(ve)->kind == TYPE_FUNC && env_entry_ptr(ve)->as.func) {
                    rc = eval_call_closure(ctx, env_entry_ptr(ve)->as.func, args, argc, out, err, node->line, node->col);
                } else {
                    rc = eval_call_by_name(ctx, callee->as.str_val, args, argc, out, err, node->line, node->col);
                }
            } else if (callee->kind == AST_MEMBER && callee->as.member.object->kind == AST_IDENT) {
                EnvEntry *e = env_lookup(ctx->env, callee->as.member.object->as.str_val);
                ZValue *ep = e ? env_entry_ptr(e) : NULL;
                if (ep && ep->kind == TYPE_STRUCT && ep->as.inst) {
                    const ZStructDef *def = struct_table_lookup(&ctx->structs, ep->as.inst->struct_name);
                    const AstNode *m = struct_find_method(def, callee->as.member.field);
                    if (m) rc = eval_call_fn(ctx, m, ep->as.inst, args, argc, out, err, node->line, node->col);
                    else diag_set(err, DIAG_RUNTIME, ctx->current_file, node->line, node->col, "unknown method '%s'", callee->as.member.field);
                } else {
                    diag_set(err, DIAG_TYPE, ctx->current_file, node->line, node->col, "method call requires struct instance");
                }
            } else {
                ZValue cv = value_null();
                if (eval_expr(ctx, callee, &cv, err) == 0 && cv.kind == TYPE_FUNC && cv.as.func) {
                    rc = eval_call_closure(ctx, cv.as.func, args, argc, out, err, node->line, node->col);
                } else {
                    diag_set(err, DIAG_TYPE, ctx->current_file, node->line, node->col, "invalid call target");
                }
                value_free(&cv);
            }
            for (size_t i = 0; i < argc; i++) value_free(&args[i]);
            free(args);
            return rc;
        }
        default:
            diag_set(err, DIAG_RUNTIME, ctx->current_file, node->line, node->col, "unexpected expression node");
            return -1;
    }
}
