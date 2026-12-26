#include "lsp.h"
#include "diag.h"
#include "fmt.h"
#include "json.h"
#include "lexer.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char *data;
    size_t len;
    size_t cap;
} LspBuf;

static int lsp_buf_init(LspBuf *b, size_t initial) {
    b->data = malloc(initial ? initial : 256);
    if (!b->data) return -1;
    b->data[0] = '\0';
    b->len = 0;
    b->cap = initial ? initial : 256;
    return 0;
}

static int lsp_buf_appendf(LspBuf *b, const char *fmt, ...) {
    va_list ap, ap2;
    va_start(ap, fmt);
    va_copy(ap2, ap);
    int need = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (need < 0) { va_end(ap2); return -1; }
    if (b->len + (size_t)need + 1 > b->cap) {
        size_t ncap = b->cap * 2;
        while (ncap < b->len + (size_t)need + 1) ncap *= 2;
        char *tmp = realloc(b->data, ncap);
        if (!tmp) { va_end(ap2); return -1; }
        b->data = tmp;
        b->cap = ncap;
    }
    vsnprintf(b->data + b->len, b->cap - b->len, fmt, ap2);
    va_end(ap2);
    b->len += (size_t)need;
    return 0;
}

static void lsp_buf_free(LspBuf *b) {
    free(b->data);
    b->data = NULL;
    b->len = 0;
    b->cap = 0;
}

static char *id_to_json(const ZValue *id_val) {
    char *id_json = NULL;
    Diagnostic err;
    diag_clear(&err);
    json_stringify(id_val, &id_json, NULL, &err);
    if (!id_json) { id_json = malloc(5); if (id_json) memcpy(id_json, "null", 5); }
    return id_json;
}

static int valid_ident(const char *s) {
    if (!s || (!isalpha((unsigned char)s[0]) && s[0] != '_')) return 0;
    for (const unsigned char *p = (const unsigned char *)s + 1; *p; p++) {
        if (!isalnum(*p) && *p != '_') return 0;
    }
    return 1;
}

void lsp_send_doc_symbols(const ZValue *id_val, const LspDoc *doc) {
    char *id_json = id_to_json(id_val);
    LspBuf b;
    if (lsp_buf_init(&b, 1024) != 0) { free(id_json); return; }
    lsp_buf_appendf(&b, "{\"jsonrpc\":\"2.0\",\"id\":%s,\"result\":[", id_json);
    free(id_json);
    int first = 1;
    if (doc->text) {
        Lexer lx; lexer_init(&lx, doc->text);
        Token prev = {0};
        for (;;) {
            Token t = lexer_next(&lx);
            if (t.type == TOKEN_EOF || t.type == TOKEN_ERROR) break;
            if (t.type == TOKEN_IDENT &&
                (prev.type == TOKEN_FN || prev.type == TOKEN_STRUCT || prev.type == TOKEN_LET || prev.type == TOKEN_CONST)) {
                int kind = (prev.type == TOKEN_FN) ? 12 : (prev.type == TOKEN_STRUCT ? 23 : (prev.type == TOKEN_CONST ? 14 : 13));
                int ln = t.line - 1, col = t.col - 1;
                lsp_buf_appendf(&b,
                    "%s{\"name\":\"%.*s\",\"kind\":%d,\"range\":{\"start\":{\"line\":%d,\"character\":%d},"
                    "\"end\":{\"line\":%d,\"character\":%d}},\"selectionRange\":{\"start\":{\"line\":%d,\"character\":%d},"
                    "\"end\":{\"line\":%d,\"character\":%d}}}",
                    first ? "" : ",", (int)t.length, t.start, kind,
                    ln, col, ln, col + (int)t.length, ln, col, ln, col + (int)t.length);
                first = 0;
            }
            prev = t;
        }
    }
    lsp_buf_appendf(&b, "]}");
    lsp_send_raw(b.data);
    lsp_buf_free(&b);
}

void lsp_send_formatting(const ZValue *id_val, const LspDoc *doc) {
    char *id_json = id_to_json(id_val);
    if (!doc->text) {
        char out[128];
        snprintf(out, sizeof(out), "{\"jsonrpc\":\"2.0\",\"id\":%s,\"result\":[]}", id_json);
        free(id_json); lsp_send_raw(out); return;
    }
    FILE *tmp = tmpfile();
    Diagnostic err; diag_clear(&err);
    if (!tmp || fmt_source(doc->text, doc->uri ? doc->uri : "<lsp>", tmp, &err) != 0) {
        if (tmp) fclose(tmp);
        char out[128];
        snprintf(out, sizeof(out), "{\"jsonrpc\":\"2.0\",\"id\":%s,\"result\":[]}", id_json);
        free(id_json); lsp_send_raw(out); return;
    }
    fseek(tmp, 0, SEEK_END); long sz = ftell(tmp); fseek(tmp, 0, SEEK_SET);
    char *fmt = malloc((size_t)sz + 1);
    if (!fmt) { fclose(tmp); free(id_json); return; }
    size_t got = fread(fmt, 1, (size_t)sz, tmp); fmt[got] = '\0'; fclose(tmp);
    int lines = 1;
    for (const char *p = doc->text; *p; p++) if (*p == '\n') lines++;
    char *esc = NULL; json_escape_str(fmt, got, &esc, NULL); free(fmt);
    size_t cap = (esc ? strlen(esc) : 2) + 256;
    char *out = malloc(cap);
    if (out) {
        snprintf(out, cap,
                 "{\"jsonrpc\":\"2.0\",\"id\":%s,\"result\":[{\"range\":{\"start\":{\"line\":0,\"character\":0},"
                 "\"end\":{\"line\":%d,\"character\":0}},\"newText\":%s}]}",
                 id_json, lines + 1, esc ? esc : "\"\"");
        lsp_send_raw(out); free(out);
    }
    free(esc); free(id_json);
}

void lsp_send_rename(const ZValue *id_val, const LspDoc *doc, const ZMap *params) {
    char *id_json = id_to_json(id_val);
    int line0 = 0, col0 = 0;
    ZValue pos = value_null(), nw = value_null();
    if (params && map_get(params, "position", &pos) && pos.kind == TYPE_MAP) {
        ZValue lv = value_int(0), cv = value_int(0);
        if (map_get(pos.as.map, "line", &lv) && lv.kind == TYPE_INT) line0 = (int)lv.as.int_val;
        if (map_get(pos.as.map, "character", &cv) && cv.kind == TYPE_INT) col0 = (int)cv.as.int_val;
        value_free(&lv); value_free(&cv);
    }
    if (params) map_get(params, "newName", &nw);
    char word[128];
    const char *new_name = (nw.kind == TYPE_STRING && nw.as.str) ? nw.as.str->data : "";
    if (!doc->text || !lsp_word_at_pos(doc->text, line0, col0, word, sizeof(word)) || !valid_ident(new_name)) {
        char out[128];
        snprintf(out, sizeof(out), "{\"jsonrpc\":\"2.0\",\"id\":%s,\"result\":null}", id_json);
        lsp_send_raw(out);
    } else {
        char *uesc = NULL, *nesc = NULL;
        json_escape_str(doc->uri ? doc->uri : "", doc->uri ? strlen(doc->uri) : 0, &uesc, NULL);
        json_escape_str(new_name, strlen(new_name), &nesc, NULL);
        LspBuf b;
        if (lsp_buf_init(&b, 1024) == 0) {
            lsp_buf_appendf(&b, "{\"jsonrpc\":\"2.0\",\"id\":%s,\"result\":{\"changes\":{%s:[",
                            id_json, uesc ? uesc : "\"\"");
            int first = 1;
            size_t wlen = strlen(word);
            Lexer lx; lexer_init(&lx, doc->text);
            for (;;) {
                Token t = lexer_next(&lx);
                if (t.type == TOKEN_EOF || t.type == TOKEN_ERROR) break;
                if (t.type == TOKEN_IDENT && t.length == wlen && memcmp(t.start, word, t.length) == 0) {
                    int ln = t.line - 1, col = t.col - 1;
                    lsp_buf_appendf(&b,
                        "%s{\"range\":{\"start\":{\"line\":%d,\"character\":%d},"
                        "\"end\":{\"line\":%d,\"character\":%d}},\"newText\":%s}",
                        first ? "" : ",", ln, col, ln, col + (int)t.length, nesc ? nesc : "\"\"");
                    first = 0;
                }
            }
            lsp_buf_appendf(&b, "]}}}");
            lsp_send_raw(b.data);
            lsp_buf_free(&b);
        }
        free(uesc); free(nesc);
    }
    value_free(&pos); value_free(&nw); free(id_json);
}

void lsp_send_semantic_tokens(const ZValue *id_val, const LspDoc *doc) {
    char *id_json = id_to_json(id_val);
    LspBuf b;
    if (lsp_buf_init(&b, 1024) != 0) { free(id_json); return; }
    lsp_buf_appendf(&b, "{\"jsonrpc\":\"2.0\",\"id\":%s,\"result\":{\"data\":[", id_json);
    free(id_json);
    int prev_line = 0, prev_col = 0, first = 1;
    if (doc->text) {
        Lexer lx; lexer_init(&lx, doc->text);
        for (;;) {
            Token t = lexer_next(&lx);
            if (t.type == TOKEN_EOF || t.type == TOKEN_ERROR) break;
            int tk = -1;
            if (t.type == TOKEN_LET || t.type == TOKEN_CONST || t.type == TOKEN_FN ||
                t.type == TOKEN_IF || t.type == TOKEN_ELSE || t.type == TOKEN_RETURN ||
                t.type == TOKEN_WHILE || t.type == TOKEN_FOR || t.type == TOKEN_SWITCH) tk = 0;
            else if (t.type == TOKEN_STRING || t.type == TOKEN_CHAR) tk = 1;
            else if (t.type == TOKEN_INT || t.type == TOKEN_FLOAT) tk = 2;
            if (tk >= 0) {
                int ln = t.line - 1, col = t.col - 1;
                int dl = ln - prev_line;
                int dc = (dl == 0) ? (col - prev_col) : col;
                lsp_buf_appendf(&b, "%s%d,%d,%zu,%d,0", first ? "" : ",", dl, dc, t.length, tk);
                first = 0; prev_line = ln; prev_col = col;
            }
        }
    }
    lsp_buf_appendf(&b, "]}}");
    lsp_send_raw(b.data);
    lsp_buf_free(&b);
}
