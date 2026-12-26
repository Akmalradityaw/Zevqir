#include "lsp.h"
#include "array.h"
#include "ast.h"
#include "diag.h"
#include "json.h"
#include "lexer.h"
#include "map.h"
#include "parser.h"
#include "value.h"

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void lsp_send_raw(const char *json) {
    size_t n = strlen(json);
    fprintf(stdout, "Content-Length: %zu\r\n\r\n%s", n, json);
    fflush(stdout);
}

static char *lsp_read_msg(void) {
    char line[256];
    size_t cl = 0;
    while (fgets(line, sizeof(line), stdin) != NULL) {
        if (strcmp(line, "\r\n") == 0 || strcmp(line, "\n") == 0) break;
        if (strncmp(line, "Content-Length:", 15) == 0) {
            cl = (size_t)strtoul(line + 15, NULL, 10);
        }
    }
    if (cl == 0 || cl > (4U * 1024U * 1024U)) return NULL;
    char *buf = malloc(cl + 1);
    if (!buf) return NULL;
    size_t got = fread(buf, 1, cl, stdin);
    if (got != cl) { free(buf); return NULL; }
    buf[cl] = '\0';
    return buf;
}

static void lsp_publish_diag(const char *uri, const Diagnostic *err) {
    char *uesc = NULL;
    json_escape_str(uri ? uri : "", uri ? strlen(uri) : 0, &uesc, NULL);
    char out[2048];
    if (err && err->kind != DIAG_NONE) {
        int ln = err->line > 0 ? err->line - 1 : 0;
        int col = err->col > 0 ? err->col - 1 : 0;
        char *mesc = NULL;
        json_escape_str(err->message, strlen(err->message), &mesc, NULL);
        snprintf(out, sizeof(out),
                 "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/publishDiagnostics\","
                 "\"params\":{\"uri\":%s,\"diagnostics\":[{\"range\":{\"start\":{\"line\":%d,\"character\":%d},"
                 "\"end\":{\"line\":%d,\"character\":%d}},\"severity\":1,\"source\":\"zevqir\",\"message\":%s}]}}",
                 uesc ? uesc : "\"\"", ln, col, ln, col + 1, mesc ? mesc : "\"error\"");
        free(mesc);
    } else {
        snprintf(out, sizeof(out),
                 "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/publishDiagnostics\","
                 "\"params\":{\"uri\":%s,\"diagnostics\":[]}}",
                 uesc ? uesc : "\"\"");
    }
    free(uesc);
    lsp_send_raw(out);
}

int lsp_word_at_pos(const char *text, int line0, int col0, char *out, size_t out_sz) {
    if (!text || out_sz == 0) return 0;
    const char *p = text;
    for (int l = 0; l < line0 && *p; ) { if (*p++ == '\n') l++; }
    for (int c = 0; c < col0 && *p && *p != '\n'; c++) p++;
    const char *s = p;
    while (s > text && (isalnum((unsigned char)s[-1]) || s[-1] == '_')) s--;
    const char *e = p;
    while (*e && (isalnum((unsigned char)*e) || *e == '_')) e++;
    size_t n = (size_t)(e - s);
    if (n == 0 || n >= out_sz) return 0;
    memcpy(out, s, n);
    out[n] = '\0';
    return 1;
}

static int find_decl_pos(const char *text, const char *word, int *out_line0, int *out_col0, char *detail, size_t dsz) {
    Lexer lx;
    lexer_init(&lx, text ? text : "");
    Token prev = {0};
    for (;;) {
        Token t = lexer_next(&lx);
        if (t.type == TOKEN_EOF || t.type == TOKEN_ERROR) break;
        if (t.type == TOKEN_IDENT && strlen(word) == t.length && memcmp(t.start, word, t.length) == 0 &&
            (prev.type == TOKEN_LET || prev.type == TOKEN_CONST || prev.type == TOKEN_FN || prev.type == TOKEN_STRUCT)) {
            *out_line0 = t.line - 1;
            *out_col0 = t.col - 1;
            snprintf(detail, dsz, "%.*s %s", (int)prev.length, prev.start, word);
            return 1;
        }
        prev = t;
    }
    return 0;
}

static void lsp_send_completion(const ZValue *id_val, const char *text) {
    static const char *const builtins[] = {
        "print", "println", "assert", "readLine", "readInt", "readFloat", "readBool",
        "len", "push", "pop", "has", "keys", "remove",
        "str_len", "str_upper", "str_lower", "str_trim", "str_contains", "str_split",
        "math_abs", "math_sqrt", "math_pow", "math_floor", "math_ceil",
        "to_string", "to_int", "to_float", "json_parse", "json_stringify",
        "env_load", "env_get", "fs_read", "fs_write", "fs_append", "fs_exists",
        "http_route", "http_serve", NULL
    };
    static const char *const types[] = {
        "int", "float", "bool", "char", "string", "void", "array", "map", "any",
        "let", "const", "fn", "struct", "if", "else", "switch", "case", "default",
        "for", "while", "do", "break", "continue", "try", "catch", "finally", "throw",
        "return", "import", "true", "false", "null", NULL
    };
    char *id_json = NULL;
    Diagnostic err;
    diag_clear(&err);
    json_stringify(id_val, &id_json, NULL, &err);

    size_t cap = 8192, len = 0;
    char *buf = malloc(cap);
    if (!buf) { free(id_json); return; }
    len += (size_t)snprintf(buf + len, cap - len,
                            "{\"jsonrpc\":\"2.0\",\"id\":%s,\"result\":[", id_json ? id_json : "null");
    free(id_json);
    int first = 1;
    /* Emit symbols declared in the active document (let/const/fn/struct) */
    if (text) {
        Lexer lx;
        lexer_init(&lx, text);
        Token prev = {0};
        for (;;) {
            Token t = lexer_next(&lx);
            if (t.type == TOKEN_EOF || t.type == TOKEN_ERROR) break;
            if (t.type == TOKEN_IDENT &&
                (prev.type == TOKEN_LET || prev.type == TOKEN_CONST || prev.type == TOKEN_FN || prev.type == TOKEN_STRUCT)) {
                int kind = (prev.type == TOKEN_FN) ? 3 : (prev.type == TOKEN_STRUCT ? 22 : (prev.type == TOKEN_CONST ? 21 : 6));
                char name[128];
                size_t nl = t.length < sizeof(name) - 1 ? t.length : sizeof(name) - 1;
                memcpy(name, t.start, nl); name[nl] = '\0';
                if (len + 160 < cap) {
                    len += (size_t)snprintf(buf + len, cap - len,
                                            "%s{\"label\":\"%s\",\"kind\":%d,\"detail\":\"%.*s %s\"}",
                                            first ? "" : ",", name, kind, (int)prev.length, prev.start, name);
                    first = 0;
                }
            }
            prev = t;
        }
    }
    for (int i = 0; builtins[i] && len + 128 < cap; i++) {
        len += (size_t)snprintf(buf + len, cap - len,
                                "%s{\"label\":\"%s\",\"kind\":3,\"detail\":\"builtin\"}",
                                first ? "" : ",", builtins[i]);
        first = 0;
    }
    for (int i = 0; types[i] && len + 128 < cap; i++) {
        len += (size_t)snprintf(buf + len, cap - len,
                                "%s{\"label\":\"%s\",\"kind\":14}",
                                first ? "" : ",", types[i]);
        first = 0;
    }
    snprintf(buf + len, cap - len, "]}");
    lsp_send_raw(buf);
    free(buf);
}

static void lsp_send_hover_or_def(const ZValue *id_val, const LspDoc *doc, const ZMap *params, int is_def) {
    char *id_json = NULL;
    Diagnostic err;
    diag_clear(&err);
    json_stringify(id_val, &id_json, NULL, &err);
    int line0 = 0, col0 = 0;
    ZValue pos = value_null();
    if (params && map_get(params, "position", &pos) && pos.kind == TYPE_MAP) {
        ZValue lv = value_int(0), cv = value_int(0);
        if (map_get(pos.as.map, "line", &lv) && lv.kind == TYPE_INT) line0 = (int)lv.as.int_val;
        if (map_get(pos.as.map, "character", &cv) && cv.kind == TYPE_INT) col0 = (int)cv.as.int_val;
        value_free(&lv); value_free(&cv);
    }
    value_free(&pos);

    char word[128], detail[256], out[1024];
    int dl = 0, dc = 0;
    if (doc->text && lsp_word_at_pos(doc->text, line0, col0, word, sizeof(word)) &&
        find_decl_pos(doc->text, word, &dl, &dc, detail, sizeof(detail))) {
        if (is_def) {
            char *uesc = NULL;
            json_escape_str(doc->uri ? doc->uri : "", doc->uri ? strlen(doc->uri) : 0, &uesc, NULL);
            snprintf(out, sizeof(out),
                     "{\"jsonrpc\":\"2.0\",\"id\":%s,\"result\":{\"uri\":%s,"
                     "\"range\":{\"start\":{\"line\":%d,\"character\":%d},\"end\":{\"line\":%d,\"character\":%d}}}}",
                     id_json ? id_json : "null", uesc ? uesc : "\"\"", dl, dc, dl, dc + (int)strlen(word));
            free(uesc);
        } else {
            snprintf(out, sizeof(out),
                     "{\"jsonrpc\":\"2.0\",\"id\":%s,\"result\":{\"contents\":{\"kind\":\"plaintext\",\"value\":\"%s (line %d)\"}}}",
                     id_json ? id_json : "null", detail, dl + 1);
        }
    } else {
        snprintf(out, sizeof(out), "{\"jsonrpc\":\"2.0\",\"id\":%s,\"result\":null}", id_json ? id_json : "null");
    }
    free(id_json);
    lsp_send_raw(out);
}

static void doc_set(LspDoc *doc, const char *uri, const char *text) {
    if (uri) { free(doc->uri); doc->uri = malloc(strlen(uri) + 1); if (doc->uri) strcpy(doc->uri, uri); }
    if (text) { free(doc->text); doc->text = malloc(strlen(text) + 1); if (doc->text) strcpy(doc->text, text); }
}

static void check_and_publish(const LspDoc *doc) {
    AstProgram prog;
    Diagnostic err;
    diag_clear(&err);
    if (parser_parse_program(doc->text ? doc->text : "", doc->uri ? doc->uri : "<lsp>", &prog, &err) != 0) {
        lsp_publish_diag(doc->uri, &err);
    } else {
        lsp_publish_diag(doc->uri, NULL);
        ast_program_free(&prog);
    }
}

int lsp_run(void) {
#ifdef _WIN32
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    LspDoc doc = {0};
    int shutdown_req = 0;
    for (;;) {
        char *raw = lsp_read_msg();
        if (!raw) break;
        ZValue msg = value_null();
        Diagnostic perr;
        diag_clear(&perr);
        int rc = json_parse(raw, strlen(raw), &msg, &perr);
        free(raw);
        if (rc != 0 || msg.kind != TYPE_MAP || !msg.as.map) { value_free(&msg); continue; }

        ZValue mval = value_null(), id_val = value_null(), pval = value_null();
        int has_m = map_get(msg.as.map, "method", &mval);
        int has_id = map_get(msg.as.map, "id", &id_val);
        map_get(msg.as.map, "params", &pval);
        const char *method = (has_m && mval.kind == TYPE_STRING && mval.as.str) ? mval.as.str->data : "";
        const ZMap *params = (pval.kind == TYPE_MAP) ? pval.as.map : NULL;

        if (strcmp(method, "initialize") == 0 && has_id) {
            char *idj = NULL; json_stringify(&id_val, &idj, NULL, &perr);
            char res[1024];
            snprintf(res, sizeof(res),
                     "{\"jsonrpc\":\"2.0\",\"id\":%s,\"result\":{\"capabilities\":{"
                     "\"textDocumentSync\":1,\"completionProvider\":{\"triggerCharacters\":[\".\"]},"
                     "\"hoverProvider\":true,\"definitionProvider\":true,"
                     "\"documentSymbolProvider\":true,\"documentFormattingProvider\":true,"
                     "\"renameProvider\":true,"
                     "\"semanticTokensProvider\":{\"legend\":{\"tokenTypes\":[\"keyword\",\"string\",\"number\"],\"tokenModifiers\":[]},\"full\":true}}}}",
                     idj ? idj : "null");
            free(idj);
            lsp_send_raw(res);
        } else if (strcmp(method, "textDocument/didOpen") == 0 && params) {
            ZValue td = value_null(), u = value_null(), t = value_null();
            if (map_get(params, "textDocument", &td) && td.kind == TYPE_MAP) {
                map_get(td.as.map, "uri", &u); map_get(td.as.map, "text", &t);
                doc_set(&doc, u.kind == TYPE_STRING ? u.as.str->data : NULL, t.kind == TYPE_STRING ? t.as.str->data : NULL);
                check_and_publish(&doc);
            }
            value_free(&td); value_free(&u); value_free(&t);
        } else if (strcmp(method, "textDocument/didChange") == 0 && params) {
            ZValue chs = value_null();
            if (map_get(params, "contentChanges", &chs) && chs.kind == TYPE_ARRAY && chs.as.arr->len > 0) {
                ZValue *last = &chs.as.arr->items[chs.as.arr->len - 1];
                ZValue t = value_null();
                if (last->kind == TYPE_MAP && map_get(last->as.map, "text", &t) && t.kind == TYPE_STRING) {
                    doc_set(&doc, NULL, t.as.str->data);
                    check_and_publish(&doc);
                }
                value_free(&t);
            }
            value_free(&chs);
        } else if (strcmp(method, "textDocument/didClose") == 0) {
            lsp_publish_diag(doc.uri, NULL);
        } else if (strcmp(method, "textDocument/completion") == 0 && has_id) {
            lsp_send_completion(&id_val, doc.text);
        } else if (strcmp(method, "textDocument/hover") == 0 && has_id) {
            lsp_send_hover_or_def(&id_val, &doc, params, 0);
        } else if (strcmp(method, "textDocument/definition") == 0 && has_id) {
            lsp_send_hover_or_def(&id_val, &doc, params, 1);
        } else if (strcmp(method, "textDocument/documentSymbol") == 0 && has_id) {
            lsp_send_doc_symbols(&id_val, &doc);
        } else if (strcmp(method, "textDocument/formatting") == 0 && has_id) {
            lsp_send_formatting(&id_val, &doc);
        } else if (strcmp(method, "textDocument/rename") == 0 && has_id) {
            lsp_send_rename(&id_val, &doc, params);
        } else if (strcmp(method, "textDocument/semanticTokens/full") == 0 && has_id) {
            lsp_send_semantic_tokens(&id_val, &doc);
        } else if (strcmp(method, "shutdown") == 0 && has_id) {
            shutdown_req = 1;
            char *idj = NULL; json_stringify(&id_val, &idj, NULL, &perr);
            char res[128];
            snprintf(res, sizeof(res), "{\"jsonrpc\":\"2.0\",\"id\":%s,\"result\":null}", idj ? idj : "null");
            free(idj);
            lsp_send_raw(res);
        } else if (strcmp(method, "exit") == 0) {
            value_free(&mval); value_free(&id_val); value_free(&pval); value_free(&msg);
            break;
        }
        value_free(&mval); value_free(&id_val); value_free(&pval); value_free(&msg);
    }
    free(doc.uri);
    free(doc.text);
    return shutdown_req ? 0 : 0;
}
