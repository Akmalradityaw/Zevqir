#include "ast.h"

#include <stdlib.h>
#include <string.h>

char *ast_strdup(const char *s, size_t len) {
    char *copy = malloc(len + 1);
    if (copy == NULL) {
        return NULL;
    }
    if (len > 0 && s != NULL) {
        memcpy(copy, s, len);
    }
    copy[len] = '\0';
    return copy;
}

AstNode *ast_new(AstKind kind, int line, int col) {
    AstNode *n = calloc(1, sizeof(*n));
    if (n == NULL) {
        return NULL;
    }
    n->kind = kind;
    n->line = line;
    n->col = col;
    return n;
}

int ast_list_push(AstList *list, AstNode *node) {
    if (list == NULL || node == NULL) {
        return -1;
    }
    if (list->count >= list->cap) {
        size_t ncap = (list->cap == 0) ? 8 : list->cap * 2;
        AstNode **tmp = realloc(list->items, ncap * sizeof(*tmp));
        if (tmp == NULL) {
            return -1;
        }
        list->items = tmp;
        list->cap = ncap;
    }
    list->items[list->count++] = node;
    return 0;
}

void ast_list_free(AstList *list) {
    if (list == NULL) {
        return;
    }
    for (size_t i = 0; i < list->count; i++) {
        ast_free(list->items[i]);
    }
    free(list->items);
    list->items = NULL;
    list->count = 0;
    list->cap = 0;
}

static void free_params(AstParam *params, size_t count) {
    for (size_t i = 0; i < count; i++) {
        free(params[i].name);
        free(params[i].type_name);
    }
    free(params);
}

static void free_kvs(AstKv *kvs, size_t count) {
    for (size_t i = 0; i < count; i++) {
        free(kvs[i].key);
        ast_free(kvs[i].val);
    }
    free(kvs);
}

void ast_free(AstNode *node) {
    if (node == NULL) {
        return;
    }
    switch (node->kind) {
        case AST_STRING:
        case AST_IDENT:
            free(node->as.str_val);
            break;
        case AST_UNARY:
            ast_free(node->as.unary.right);
            break;
        case AST_BINARY:
            ast_free(node->as.binary.left);
            ast_free(node->as.binary.right);
            break;
        case AST_TERNARY:
            ast_free(node->as.ternary.cond);
            ast_free(node->as.ternary.then_e);
            ast_free(node->as.ternary.else_e);
            break;
        case AST_CAST:
            ast_free(node->as.cast.expr);
            free(node->as.cast.type_name);
            break;
        case AST_ASSIGN:
            ast_free(node->as.assign.target);
            ast_free(node->as.assign.value);
            break;
        case AST_CALL:
            ast_free(node->as.call.callee);
            ast_list_free(&node->as.call.args);
            break;
        case AST_ARRAY:
            ast_list_free(&node->as.array_items);
            break;
        case AST_MAP:
            free_kvs(node->as.map_items.items, node->as.map_items.count);
            break;
        case AST_INDEX:
            ast_free(node->as.index.object);
            ast_free(node->as.index.index);
            break;
        case AST_MEMBER:
            ast_free(node->as.member.object);
            free(node->as.member.field);
            break;
        case AST_STRUCT_LIT:
            free(node->as.struct_lit.name);
            free_kvs(node->as.struct_lit.fields, node->as.struct_lit.count);
            break;
        case AST_VAR_DECL:
            free(node->as.var_decl.name);
            free(node->as.var_decl.type_name);
            ast_free(node->as.var_decl.init);
            break;
        case AST_EXPR_STMT:
            ast_free(node->as.expr_stmt);
            break;
        case AST_BLOCK:
            ast_list_free(&node->as.block);
            break;
        case AST_IF:
            ast_free(node->as.if_s.cond);
            ast_free(node->as.if_s.then_b);
            ast_free(node->as.if_s.else_b);
            break;
        case AST_SWITCH:
            ast_free(node->as.switch_s.expr);
            for (size_t i = 0; i < node->as.switch_s.case_count; i++) {
                ast_free(node->as.switch_s.cases[i].value);
                ast_list_free(&node->as.switch_s.cases[i].body);
            }
            free(node->as.switch_s.cases);
            ast_list_free(&node->as.switch_s.def_body);
            break;
        case AST_WHILE:
        case AST_DO_WHILE:
            ast_free(node->as.loop.cond);
            ast_free(node->as.loop.body);
            break;
        case AST_FOR:
            ast_free(node->as.for_s.init);
            ast_free(node->as.for_s.cond);
            ast_free(node->as.for_s.update);
            ast_free(node->as.for_s.body);
            break;
        case AST_RETURN:
            ast_free(node->as.ret_expr);
            break;
        case AST_THROW:
            ast_free(node->as.throw_expr);
            break;
        case AST_TRY:
            ast_free(node->as.try_s.try_b);
            free(node->as.try_s.catch_var);
            ast_free(node->as.try_s.catch_b);
            ast_free(node->as.try_s.finally_b);
            break;
        case AST_FN_DECL:
        case AST_FN_EXPR:
            free(node->as.fn_decl.name);
            free_params(node->as.fn_decl.params, node->as.fn_decl.pcount);
            free(node->as.fn_decl.ret_type);
            ast_free(node->as.fn_decl.body);
            break;
        case AST_STRUCT_DECL:
            free(node->as.struct_decl.name);
            free_params(node->as.struct_decl.fields, node->as.struct_decl.fcount);
            ast_list_free(&node->as.struct_decl.methods);
            break;
        case AST_IMPORT:
            free(node->as.import_path);
            break;
        default:
            break;
    }
    free(node);
}

void ast_program_free(AstProgram *prog) {
    if (prog == NULL) {
        return;
    }
    ast_list_free(&prog->stmts);
}

static void indent(FILE *out, int depth) {
    for (int i = 0; i < depth; i++) {
        fputs("  ", out);
    }
}

static void dump_node(FILE *out, const AstNode *n, int d) {
    if (n == NULL) return;
    indent(out, d);
    switch (n->kind) {
        case AST_INT: fprintf(out, "Int(%lld)\n", (long long)n->as.int_val); break;
        case AST_FLOAT: fprintf(out, "Float(%g)\n", n->as.float_val); break;
        case AST_STRING: fprintf(out, "String(\"%s\")\n", n->as.str_val); break;
        case AST_CHAR: fprintf(out, "Char('%c')\n", n->as.char_val); break;
        case AST_BOOL: fprintf(out, "Bool(%s)\n", n->as.bool_val ? "true" : "false"); break;
        case AST_NULL: fprintf(out, "Null\n"); break;
        case AST_IDENT: fprintf(out, "Ident(%s)\n", n->as.str_val); break;
        case AST_UNARY:
            fprintf(out, "Unary(%s)\n", token_type_name(n->as.unary.op));
            dump_node(out, n->as.unary.right, d + 1);
            break;
        case AST_BINARY:
            fprintf(out, "Binary(%s)\n", token_type_name(n->as.binary.op));
            dump_node(out, n->as.binary.left, d + 1);
            dump_node(out, n->as.binary.right, d + 1);
            break;
        case AST_TERNARY:
            fprintf(out, "Ternary\n");
            dump_node(out, n->as.ternary.cond, d + 1);
            dump_node(out, n->as.ternary.then_e, d + 1);
            dump_node(out, n->as.ternary.else_e, d + 1);
            break;
        case AST_CAST:
            fprintf(out, "Cast(%s)\n", n->as.cast.type_name);
            dump_node(out, n->as.cast.expr, d + 1);
            break;
        case AST_ASSIGN:
            fprintf(out, "Assign(%s)\n", token_type_name(n->as.assign.op));
            dump_node(out, n->as.assign.target, d + 1);
            dump_node(out, n->as.assign.value, d + 1);
            break;
        case AST_CALL:
            fprintf(out, "Call\n");
            dump_node(out, n->as.call.callee, d + 1);
            for (size_t i = 0; i < n->as.call.args.count; i++)
                dump_node(out, n->as.call.args.items[i], d + 1);
            break;
        case AST_ARRAY:
            fprintf(out, "Array[%zu]\n", n->as.array_items.count);
            for (size_t i = 0; i < n->as.array_items.count; i++)
                dump_node(out, n->as.array_items.items[i], d + 1);
            break;
        case AST_MAP:
            fprintf(out, "Map[%zu]\n", n->as.map_items.count);
            for (size_t i = 0; i < n->as.map_items.count; i++) {
                indent(out, d + 1);
                fprintf(out, "Key(\"%s\")\n", n->as.map_items.items[i].key);
                dump_node(out, n->as.map_items.items[i].val, d + 2);
            }
            break;
        case AST_INDEX:
            fprintf(out, "Index\n");
            dump_node(out, n->as.index.object, d + 1);
            dump_node(out, n->as.index.index, d + 1);
            break;
        case AST_MEMBER:
            fprintf(out, "Member(.%s)\n", n->as.member.field);
            dump_node(out, n->as.member.object, d + 1);
            break;
        case AST_STRUCT_LIT:
            fprintf(out, "StructLit(%s)\n", n->as.struct_lit.name);
            break;
        case AST_VAR_DECL:
            fprintf(out, "VarDecl %s %s%s%s\n",
                    n->as.var_decl.is_const ? "const" : "let", n->as.var_decl.name,
                    n->as.var_decl.type_name ? " : " : "",
                    n->as.var_decl.type_name ? n->as.var_decl.type_name : "");
            dump_node(out, n->as.var_decl.init, d + 1);
            break;
        case AST_EXPR_STMT:
            fprintf(out, "ExprStmt\n");
            dump_node(out, n->as.expr_stmt, d + 1);
            break;
        case AST_BLOCK:
            fprintf(out, "Block\n");
            for (size_t i = 0; i < n->as.block.count; i++)
                dump_node(out, n->as.block.items[i], d + 1);
            break;
        case AST_IF:
            fprintf(out, "If\n");
            dump_node(out, n->as.if_s.cond, d + 1);
            dump_node(out, n->as.if_s.then_b, d + 1);
            if (n->as.if_s.else_b) dump_node(out, n->as.if_s.else_b, d + 1);
            break;
        case AST_SWITCH:
            fprintf(out, "Switch\n");
            dump_node(out, n->as.switch_s.expr, d + 1);
            break;
        case AST_WHILE:
            fprintf(out, "While\n");
            dump_node(out, n->as.loop.cond, d + 1);
            dump_node(out, n->as.loop.body, d + 1);
            break;
        case AST_DO_WHILE:
            fprintf(out, "DoWhile\n");
            dump_node(out, n->as.loop.body, d + 1);
            dump_node(out, n->as.loop.cond, d + 1);
            break;
        case AST_FOR:
            fprintf(out, "For\n");
            dump_node(out, n->as.for_s.body, d + 1);
            break;
        case AST_BREAK: fprintf(out, "Break\n"); break;
        case AST_CONTINUE: fprintf(out, "Continue\n"); break;
        case AST_RETURN:
            fprintf(out, "Return\n");
            if (n->as.ret_expr) dump_node(out, n->as.ret_expr, d + 1);
            break;
        case AST_THROW:
            fprintf(out, "Throw\n");
            dump_node(out, n->as.throw_expr, d + 1);
            break;
        case AST_TRY:
            fprintf(out, "Try\n");
            dump_node(out, n->as.try_s.try_b, d + 1);
            break;
        case AST_FN_DECL:
            fprintf(out, "FnDecl(%s)\n", n->as.fn_decl.name);
            dump_node(out, n->as.fn_decl.body, d + 1);
            break;
        case AST_FN_EXPR:
            fprintf(out, "FnExpr\n");
            dump_node(out, n->as.fn_decl.body, d + 1);
            break;
        case AST_STRUCT_DECL:
            fprintf(out, "StructDecl(%s)\n", n->as.struct_decl.name);
            break;
        case AST_IMPORT:
            fprintf(out, "Import(\"%s\")\n", n->as.import_path);
            break;
    }
}

void ast_dump(FILE *out, const AstProgram *prog) {
    if (out == NULL || prog == NULL) return;
    fprintf(out, "Program\n");
    for (size_t i = 0; i < prog->stmts.count; i++) {
        dump_node(out, prog->stmts.items[i], 1);
    }
}
