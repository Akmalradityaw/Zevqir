#include "eval.h"

int eval_block(EvalContext *ctx, const AstList *stmts, Env *scope_env, Diagnostic *err) {
    Env *saved = ctx->env;
    ctx->env = scope_env;
    int rc = 0;
    for (size_t i = 0; i < stmts->count; i++) {
        rc = eval_stmt(ctx, stmts->items[i], err);
        if (rc != 0 || ctx->ctrl != CTRL_NONE) break;
    }
    ctx->env = saved;
    return rc;
}

static int eval_cond_bool(EvalContext *ctx, const AstNode *expr, const char *ctx_name,
                          int *out_bool, Diagnostic *err) {
    ZValue c = value_null();
    if (eval_expr(ctx, expr, &c, err) != 0) return -1;
    if (c.kind != TYPE_BOOL) {
        ZTypeKind k = c.kind;
        value_free(&c);
        diag_set(err, DIAG_TYPE, ctx->current_file, expr->line, expr->col,
                 "condition in '%s' must be bool, got %s", ctx_name, type_name(k));
        return -1;
    }
    *out_bool = c.as.bool_val;
    return 0;
}

static int is_discrete_switch_type(ZTypeKind k) {
    return k == TYPE_INT || k == TYPE_CHAR || k == TYPE_STRING || k == TYPE_BOOL;
}

int eval_stmt(EvalContext *ctx, const AstNode *node, Diagnostic *err) {
    if (!node) return 0;
    switch (node->kind) {
        case AST_VAR_DECL: {
            ZValue v = value_null();
            if (eval_expr(ctx, node->as.var_decl.init, &v, err) != 0) return -1;
            ZTypeKind tk = node->as.var_decl.type_name ? type_from_name(node->as.var_decl.type_name) : TYPE_UNKNOWN;
            return env_define(ctx->env, node->as.var_decl.name, tk, node->as.var_decl.is_const,
                              v, err, ctx->current_file, node->line, node->col);
        }
        case AST_EXPR_STMT: {
            ZValue v = value_null();
            int rc = eval_expr(ctx, node->as.expr_stmt, &v, err);
            value_free(&v);
            return rc;
        }
        case AST_BLOCK: {
            Env child;
            env_init(&child, ctx->env);
            int rc = eval_block(ctx, &node->as.block, &child, err);
            env_free(&child);
            return rc;
        }
        case AST_IF: {
            int ok = 0;
            if (eval_cond_bool(ctx, node->as.if_s.cond, "if", &ok, err) != 0) return -1;
            if (ok) return eval_stmt(ctx, node->as.if_s.then_b, err);
            if (node->as.if_s.else_b) return eval_stmt(ctx, node->as.if_s.else_b, err);
            return 0;
        }
        case AST_SWITCH: {
            ZValue target = value_null();
            if (eval_expr(ctx, node->as.switch_s.expr, &target, err) != 0) return -1;
            if (!is_discrete_switch_type(target.kind)) {
                ZTypeKind k = target.kind;
                value_free(&target);
                diag_set(err, DIAG_TYPE, ctx->current_file, node->line, node->col,
                         "switch expression type %s is not allowed", type_name(k));
                return -1;
            }
            int matched = 0;
            size_t match_idx = 0;
            for (size_t i = 0; i < node->as.switch_s.case_count; i++) {
                ZValue cv = value_null();
                if (eval_expr(ctx, node->as.switch_s.cases[i].value, &cv, err) != 0) {
                    value_free(&target); return -1;
                }
                if (cv.kind != target.kind) {
                    value_free(&cv); value_free(&target);
                    diag_set(err, DIAG_TYPE, ctx->current_file, node->line, node->col,
                             "switch case type mismatch");
                    return -1;
                }
                int eq = value_equals(&target, &cv);
                value_free(&cv);
                if (eq) { matched = 1; match_idx = i; break; }
            }
            value_free(&target);
            int rc = 0;
            if (matched) {
                /* Group empty fallthrough case labels onto the next non-empty body */
                while (match_idx < node->as.switch_s.case_count &&
                       node->as.switch_s.cases[match_idx].body.count == 0) {
                    match_idx++;
                }
                if (match_idx < node->as.switch_s.case_count) {
                    Env child;
                    env_init(&child, ctx->env);
                    rc = eval_block(ctx, &node->as.switch_s.cases[match_idx].body, &child, err);
                    env_free(&child);
                }
            } else if (node->as.switch_s.has_def) {
                Env child;
                env_init(&child, ctx->env);
                rc = eval_block(ctx, &node->as.switch_s.def_body, &child, err);
                env_free(&child);
            }
            if (ctx->ctrl == CTRL_BREAK) ctx->ctrl = CTRL_NONE;
            return rc;
        }
        case AST_WHILE: {
            for (;;) {
                int ok = 0;
                if (eval_cond_bool(ctx, node->as.loop.cond, "while", &ok, err) != 0) return -1;
                if (!ok) break;
                int rc = eval_stmt(ctx, node->as.loop.body, err);
                if (rc != 0) return rc;
                if (ctx->ctrl == CTRL_BREAK) { ctx->ctrl = CTRL_NONE; break; }
                if (ctx->ctrl == CTRL_CONTINUE) { ctx->ctrl = CTRL_NONE; continue; }
                if (ctx->ctrl != CTRL_NONE) break;
            }
            return 0;
        }
        case AST_DO_WHILE: {
            for (;;) {
                int rc = eval_stmt(ctx, node->as.loop.body, err);
                if (rc != 0) return rc;
                if (ctx->ctrl == CTRL_BREAK) { ctx->ctrl = CTRL_NONE; break; }
                if (ctx->ctrl == CTRL_CONTINUE) { ctx->ctrl = CTRL_NONE; }
                else if (ctx->ctrl != CTRL_NONE) break;
                int ok = 0;
                if (eval_cond_bool(ctx, node->as.loop.cond, "do-while", &ok, err) != 0) return -1;
                if (!ok) break;
            }
            return 0;
        }
        case AST_FOR: {
            Env loop_env;
            env_init(&loop_env, ctx->env);
            Env *saved = ctx->env;
            ctx->env = &loop_env;
            int rc = 0;
            if (node->as.for_s.init) rc = eval_stmt(ctx, node->as.for_s.init, err);
            while (rc == 0) {
                if (node->as.for_s.cond) {
                    int ok = 0;
                    if (eval_cond_bool(ctx, node->as.for_s.cond, "for", &ok, err) != 0) { rc = -1; break; }
                    if (!ok) break;
                }
                rc = eval_stmt(ctx, node->as.for_s.body, err);
                if (rc != 0) break;
                if (ctx->ctrl == CTRL_BREAK) { ctx->ctrl = CTRL_NONE; break; }
                if (ctx->ctrl == CTRL_CONTINUE) { ctx->ctrl = CTRL_NONE; }
                else if (ctx->ctrl != CTRL_NONE) break;
                if (node->as.for_s.update) {
                    ZValue uv = value_null();
                    rc = eval_expr(ctx, node->as.for_s.update, &uv, err);
                    value_free(&uv);
                }
            }
            ctx->env = saved;
            env_free(&loop_env);
            return rc;
        }
        case AST_BREAK: ctx->ctrl = CTRL_BREAK; return 0;
        case AST_CONTINUE: ctx->ctrl = CTRL_CONTINUE; return 0;
        case AST_RETURN: {
            ZValue rv = value_void();
            if (node->as.ret_expr && eval_expr(ctx, node->as.ret_expr, &rv, err) != 0) return -1;
            value_free(&ctx->ret_val);
            ctx->ret_val = rv;
            ctx->ctrl = CTRL_RETURN;
            return 0;
        }
        case AST_THROW: {
            ZValue ev = value_null();
            if (eval_expr(ctx, node->as.throw_expr, &ev, err) != 0) return -1;
            Diagnostic tmp;
            diag_clear(&tmp);
            value_free(&ctx->pending_err);
            ctx->pending_err = ev;
            ctx->ctrl = CTRL_THROW;
            return 0;
        }
        case AST_TRY: {
            Diagnostic inner_err;
            diag_clear(&inner_err);
            int rc = eval_stmt(ctx, node->as.try_s.try_b, &inner_err);
            if (rc != 0 && inner_err.kind != DIAG_NONE) {
                eval_raise_diag(ctx, &inner_err);
                rc = 0;
            }
            if (ctx->ctrl == CTRL_THROW && node->as.try_s.catch_b) {
                ZValue caught = ctx->pending_err;
                ctx->pending_err = value_null();
                ctx->ctrl = CTRL_NONE;
                Env cenv;
                env_init(&cenv, ctx->env);
                env_define(&cenv, node->as.try_s.catch_var, TYPE_ANY, 0, caught,
                           err, ctx->current_file, node->line, node->col);
                Diagnostic c_err;
                diag_clear(&c_err);
                rc = eval_block(ctx, &node->as.try_s.catch_b->as.block, &cenv, &c_err);
                env_free(&cenv);
                if (rc != 0 && c_err.kind != DIAG_NONE) {
                    *err = c_err;
                }
            }
            if (node->as.try_s.finally_b) {
                ControlSignal saved_ctrl = ctx->ctrl;
                ZValue saved_ret = value_clone(&ctx->ret_val);
                ZValue saved_pe = value_clone(&ctx->pending_err);
                ctx->ctrl = CTRL_NONE;
                Diagnostic f_err;
                diag_clear(&f_err);
                int frc = eval_stmt(ctx, node->as.try_s.finally_b, &f_err);
                if (frc != 0 || ctx->ctrl == CTRL_THROW) {
                    value_free(&saved_ret);
                    value_free(&saved_pe);
                    if (frc != 0) *err = f_err;
                    return frc;
                }
                if (ctx->ctrl == CTRL_NONE) {
                    ctx->ctrl = saved_ctrl;
                    value_free(&ctx->ret_val); ctx->ret_val = saved_ret;
                    value_free(&ctx->pending_err); ctx->pending_err = saved_pe;
                } else {
                    value_free(&saved_ret);
                    value_free(&saved_pe);
                }
            }
            if (ctx->ctrl == CTRL_THROW && err && err->kind == DIAG_NONE) {
                eval_to_diag(ctx, err);
                return -1;
            }
            return rc;
        }
        case AST_FN_DECL:
            return eval_func_define(&ctx->funcs, node->as.fn_decl.name, node);
        case AST_STRUCT_DECL:
            return struct_table_define(&ctx->structs, node->as.struct_decl.name, node);
        case AST_IMPORT:
            return eval_import(ctx, node->as.import_path, node->line, node->col, err);
        default:
            return 0;
    }
    return 0;
}

int eval_program(EvalContext *ctx, const AstProgram *prog, Diagnostic *err) {
    for (size_t i = 0; i < prog->stmts.count; i++) {
        int rc = eval_stmt(ctx, prog->stmts.items[i], err);
        if (rc != 0) return -1;
        if (ctx->ctrl == CTRL_THROW) {
            eval_to_diag(ctx, err);
            return -1;
        }
    }
    return 0;
}
