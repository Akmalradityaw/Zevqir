#include "builtins.h"
#include "array.h"
#include "map.h"

#include <string.h>

#ifdef ZEVQIR_WITH_SQLITE
#include <sqlite3.h>
#define MAX_DBS 16
static sqlite3 *g_dbs[MAX_DBS];

static int db_get_slot(int64_t h) {
    if (h < 1 || h > MAX_DBS || !g_dbs[h - 1]) return -1;
    return (int)(h - 1);
}
#endif

int builtin_db_call(EvalContext *ctx, const char *name, const ZValue *args, size_t argc,
                    int *handled, ZValue *out, Diagnostic *err, int line, int col) {
    int is_db = (strcmp(name, "db_open") == 0 || strcmp(name, "db_exec") == 0 ||
                 strcmp(name, "db_query") == 0 || strcmp(name, "db_close") == 0);
    if (!is_db) return 0;
    *handled = 1;

#ifndef ZEVQIR_WITH_SQLITE
    (void)args; (void)argc; (void)out;
    diag_set(err, DIAG_IO, ctx->current_file, line, col,
             "SQLite support not enabled (rebuild with make WITH_SQLITE=1)");
    return -1;
#else
    if (strcmp(name, "db_open") == 0) {
        if (argc != 1 || args[0].kind != TYPE_STRING) {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "db_open expects (path: string)"); return -1;
        }
        int slot = -1;
        for (int i = 0; i < MAX_DBS; i++) if (!g_dbs[i]) { slot = i; break; }
        if (slot < 0) { diag_set(err, DIAG_RUNTIME, ctx->current_file, line, col, "max SQLite handles reached"); return -1; }
        if (sqlite3_open(args[0].as.str->data, &g_dbs[slot]) != SQLITE_OK) {
            diag_set(err, DIAG_IO, ctx->current_file, line, col, "sqlite open failed: %s", sqlite3_errmsg(g_dbs[slot]));
            sqlite3_close(g_dbs[slot]); g_dbs[slot] = NULL; return -1;
        }
        *out = value_int((int64_t)(slot + 1));
        return 0;
    }
    if (strcmp(name, "db_close") == 0) {
        if (argc != 1 || args[0].kind != TYPE_INT) {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "db_close expects (handle: int)"); return -1;
        }
        int slot = db_get_slot(args[0].as.int_val);
        if (slot >= 0) { sqlite3_close(g_dbs[slot]); g_dbs[slot] = NULL; }
        *out = value_bool(slot >= 0);
        return 0;
    }
    if (strcmp(name, "db_exec") == 0 || strcmp(name, "db_query") == 0) {
        if (argc < 2 || argc > 3 || args[0].kind != TYPE_INT || args[1].kind != TYPE_STRING) {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "%s expects (handle, sql[, params])", name); return -1;
        }
        int slot = db_get_slot(args[0].as.int_val);
        if (slot < 0) { diag_set(err, DIAG_RUNTIME, ctx->current_file, line, col, "invalid db handle"); return -1; }
        sqlite3_stmt *st = NULL;
        if (sqlite3_prepare_v2(g_dbs[slot], args[1].as.str->data, -1, &st, NULL) != SQLITE_OK) {
            diag_set(err, DIAG_RUNTIME, ctx->current_file, line, col, "SQL prepare failed: %s", sqlite3_errmsg(g_dbs[slot]));
            return -1;
        }
        if (argc == 3 && args[2].kind == TYPE_ARRAY && args[2].as.arr) {
            for (size_t i = 0; i < args[2].as.arr->len; i++) {
                const ZValue *p = &args[2].as.arr->items[i];
                int idx = (int)i + 1;
                if (p->kind == TYPE_INT) sqlite3_bind_int64(st, idx, p->as.int_val);
                else if (p->kind == TYPE_FLOAT) sqlite3_bind_double(st, idx, p->as.float_val);
                else if (p->kind == TYPE_STRING && p->as.str) sqlite3_bind_text(st, idx, p->as.str->data, (int)p->as.str->len, SQLITE_TRANSIENT);
                else if (p->kind == TYPE_BOOL) sqlite3_bind_int(st, idx, p->as.bool_val);
                else sqlite3_bind_null(st, idx);
            }
        }
        if (strcmp(name, "db_exec") == 0) {
            int sr = sqlite3_step(st);
            sqlite3_finalize(st);
            if (sr != SQLITE_DONE && sr != SQLITE_ROW) {
                diag_set(err, DIAG_RUNTIME, ctx->current_file, line, col, "SQL exec failed: %s", sqlite3_errmsg(g_dbs[slot]));
                return -1;
            }
            *out = value_int((int64_t)sqlite3_changes(g_dbs[slot]));
            return 0;
        }
        ZArray *rows = array_new();
        int cols = sqlite3_column_count(st);
        while (sqlite3_step(st) == SQLITE_ROW) {
            ZMap *rm = map_new();
            for (int c = 0; c < cols; c++) {
                const char *cn = sqlite3_column_name(st, c);
                int ct = sqlite3_column_type(st, c);
                if (ct == SQLITE_INTEGER) map_set(rm, cn, value_int(sqlite3_column_int64(st, c)));
                else if (ct == SQLITE_FLOAT) map_set(rm, cn, value_float(sqlite3_column_double(st, c)));
                else if (ct == SQLITE_TEXT) map_set(rm, cn, value_string_cstr((const char *)sqlite3_column_text(st, c)));
                else map_set(rm, cn, value_null());
            }
            array_push(rows, value_map(rm));
        }
        sqlite3_finalize(st);
        *out = value_array(rows);
        return 0;
    }
    return 0;
#endif
}
