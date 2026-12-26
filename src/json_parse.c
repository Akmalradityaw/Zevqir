#include "json.h"
#include "array.h"
#include "map.h"

#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *src;
    size_t len;
    size_t pos;
    int line;
    int col;
    int depth;
    Diagnostic *err;
} JsonParser;

static void jp_adv(JsonParser *p) {
    if (p->pos >= p->len) return;
    if (p->src[p->pos] == '\n') { p->line++; p->col = 1; } else { p->col++; }
    p->pos++;
}

static void jp_ws(JsonParser *p) {
    while (p->pos < p->len) {
        char c = p->src[p->pos];
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') jp_adv(p);
        else break;
    }
}

static int jp_parse_value(JsonParser *p, ZValue *out);

static int jp_parse_string(JsonParser *p, char **out, size_t *out_len) {
    if (p->pos >= p->len || p->src[p->pos] != '"') {
        diag_set(p->err, DIAG_SYNTAX, "<json>", p->line, p->col, "expected '\"'");
        return -1;
    }
    jp_adv(p);
    size_t cap = 32, len = 0;
    char *buf = malloc(cap);
    if (!buf) return -1;
    while (p->pos < p->len) {
        unsigned char c = (unsigned char)p->src[p->pos];
        if (c == '"') {
            jp_adv(p);
            buf[len] = '\0';
            *out = buf;
            if (out_len) *out_len = len;
            return 0;
        }
        if (c < 0x20) {
            free(buf);
            diag_set(p->err, DIAG_SYNTAX, "<json>", p->line, p->col, "unescaped control character in JSON string");
            return -1;
        }
        char ch = (char)c;
        if (c == '\\') {
            jp_adv(p);
            if (p->pos >= p->len) { free(buf); diag_set(p->err, DIAG_SYNTAX, "<json>", p->line, p->col, "unterminated escape"); return -1; }
            char e = p->src[p->pos];
            if (e == '"' || e == '\\' || e == '/') ch = e;
            else if (e == 'b') ch = '\b';
            else if (e == 'f') ch = '\f';
            else if (e == 'n') ch = '\n';
            else if (e == 'r') ch = '\r';
            else if (e == 't') ch = '\t';
            else if (e == 'u') {
                if (p->pos + 4 >= p->len) { free(buf); diag_set(p->err, DIAG_SYNTAX, "<json>", p->line, p->col, "invalid unicode escape"); return -1; }
                char hex[5];
                memcpy(hex, p->src + p->pos + 1, 4);
                hex[4] = '\0';
                char *end = NULL;
                unsigned long cp = strtoul(hex, &end, 16);
                if (!end || *end != '\0') { free(buf); diag_set(p->err, DIAG_SYNTAX, "<json>", p->line, p->col, "invalid hex escape"); return -1; }
                for (int k = 0; k < 4; k++) jp_adv(p);
                ch = (cp < 128) ? (char)cp : '?';
            } else {
                free(buf);
                diag_set(p->err, DIAG_SYNTAX, "<json>", p->line, p->col, "invalid escape in JSON string");
                return -1;
            }
        }
        jp_adv(p);
        if (len + 2 > cap) {
            cap *= 2;
            char *tmp = realloc(buf, cap);
            if (!tmp) { free(buf); return -1; }
            buf = tmp;
        }
        buf[len++] = ch;
    }
    free(buf);
    diag_set(p->err, DIAG_SYNTAX, "<json>", p->line, p->col, "unterminated JSON string");
    return -1;
}

static int jp_parse_number(JsonParser *p, ZValue *out) {
    size_t start = p->pos;
    int is_float = 0;
    if (p->src[p->pos] == '-') jp_adv(p);
    if (p->pos >= p->len || !isdigit((unsigned char)p->src[p->pos])) {
        diag_set(p->err, DIAG_SYNTAX, "<json>", p->line, p->col, "invalid JSON number");
        return -1;
    }
    while (p->pos < p->len && isdigit((unsigned char)p->src[p->pos])) jp_adv(p);
    if (p->pos < p->len && p->src[p->pos] == '.') {
        is_float = 1;
        jp_adv(p);
        if (p->pos >= p->len || !isdigit((unsigned char)p->src[p->pos])) {
            diag_set(p->err, DIAG_SYNTAX, "<json>", p->line, p->col, "invalid JSON fraction");
            return -1;
        }
        while (p->pos < p->len && isdigit((unsigned char)p->src[p->pos])) jp_adv(p);
    }
    if (p->pos < p->len && (p->src[p->pos] == 'e' || p->src[p->pos] == 'E')) {
        is_float = 1;
        jp_adv(p);
        if (p->pos < p->len && (p->src[p->pos] == '+' || p->src[p->pos] == '-')) jp_adv(p);
        if (p->pos >= p->len || !isdigit((unsigned char)p->src[p->pos])) {
            diag_set(p->err, DIAG_SYNTAX, "<json>", p->line, p->col, "invalid JSON exponent");
            return -1;
        }
        while (p->pos < p->len && isdigit((unsigned char)p->src[p->pos])) jp_adv(p);
    }
    size_t n = p->pos - start;
    char *tmp = malloc(n + 1);
    if (!tmp) return -1;
    memcpy(tmp, p->src + start, n);
    tmp[n] = '\0';
    errno = 0;
    if (is_float) {
        double d = strtod(tmp, NULL);
        free(tmp);
        *out = value_float(d);
    } else {
        long long v = strtoll(tmp, NULL, 10);
        int ov = (errno == ERANGE);
        free(tmp);
        if (ov) { diag_set(p->err, DIAG_SYNTAX, "<json>", p->line, p->col, "JSON integer out of range"); return -1; }
        *out = value_int((int64_t)v);
    }
    return 0;
}

static int jp_parse_array(JsonParser *p, ZValue *out) {
    jp_adv(p);
    ZArray *arr = array_new();
    jp_ws(p);
    if (p->pos < p->len && p->src[p->pos] == ']') { jp_adv(p); *out = value_array(arr); return 0; }
    for (;;) {
        jp_ws(p);
        if (p->pos < p->len && p->src[p->pos] == ']') {
            array_free(arr);
            diag_set(p->err, DIAG_SYNTAX, "<json>", p->line, p->col, "unexpected trailing comma in JSON array");
            return -1;
        }
        ZValue el = value_null();
        if (jp_parse_value(p, &el) != 0) { array_free(arr); return -1; }
        array_push(arr, el);
        jp_ws(p);
        if (p->pos < p->len && p->src[p->pos] == ',') { jp_adv(p); continue; }
        if (p->pos < p->len && p->src[p->pos] == ']') { jp_adv(p); *out = value_array(arr); return 0; }
        array_free(arr);
        diag_set(p->err, DIAG_SYNTAX, "<json>", p->line, p->col, "expected ',' or ']' in JSON array");
        return -1;
    }
}

static int jp_parse_object(JsonParser *p, ZValue *out) {
    jp_adv(p);
    ZMap *m = map_new();
    jp_ws(p);
    if (p->pos < p->len && p->src[p->pos] == '}') { jp_adv(p); *out = value_map(m); return 0; }
    for (;;) {
        jp_ws(p);
        if (p->pos < p->len && p->src[p->pos] == '}') {
            map_free(m);
            diag_set(p->err, DIAG_SYNTAX, "<json>", p->line, p->col, "unexpected trailing comma in JSON object");
            return -1;
        }
        char *key = NULL;
        if (jp_parse_string(p, &key, NULL) != 0) { map_free(m); return -1; }
        jp_ws(p);
        if (p->pos >= p->len || p->src[p->pos] != ':') {
            free(key); map_free(m);
            diag_set(p->err, DIAG_SYNTAX, "<json>", p->line, p->col, "expected ':' after JSON key");
            return -1;
        }
        jp_adv(p);
        ZValue v = value_null();
        if (jp_parse_value(p, &v) != 0) { free(key); map_free(m); return -1; }
        map_set(m, key, v);
        free(key);
        jp_ws(p);
        if (p->pos < p->len && p->src[p->pos] == ',') { jp_adv(p); continue; }
        if (p->pos < p->len && p->src[p->pos] == '}') { jp_adv(p); *out = value_map(m); return 0; }
        map_free(m);
        diag_set(p->err, DIAG_SYNTAX, "<json>", p->line, p->col, "expected ',' or '}' in JSON object");
        return -1;
    }
}

static int jp_parse_value(JsonParser *p, ZValue *out) {
    if (p->depth >= ZEVQIR_MAX_JSON_DEPTH) {
        diag_set(p->err, DIAG_SYNTAX, "<json>", p->line, p->col, "exceeded max JSON depth (%d)", ZEVQIR_MAX_JSON_DEPTH);
        return -1;
    }
    jp_ws(p);
    if (p->pos >= p->len) { diag_set(p->err, DIAG_SYNTAX, "<json>", p->line, p->col, "unexpected end of JSON"); return -1; }
    char c = p->src[p->pos];
    int rc = -1;
    p->depth++;
    if (c == '{') rc = jp_parse_object(p, out);
    else if (c == '[') rc = jp_parse_array(p, out);
    else if (c == '"') {
        char *s = NULL; size_t n = 0;
        rc = jp_parse_string(p, &s, &n);
        if (rc == 0) { *out = value_string(s, n); free(s); }
    } else if (c == '-' || isdigit((unsigned char)c)) rc = jp_parse_number(p, out);
    else if (p->pos + 4 <= p->len && memcmp(p->src + p->pos, "true", 4) == 0) {
        for (int i = 0; i < 4; i++) jp_adv(p);
        *out = value_bool(1);
        rc = 0;
    } else if (p->pos + 5 <= p->len && memcmp(p->src + p->pos, "false", 5) == 0) {
        for (int i = 0; i < 5; i++) jp_adv(p);
        *out = value_bool(0);
        rc = 0;
    } else if (p->pos + 4 <= p->len && memcmp(p->src + p->pos, "null", 4) == 0) {
        for (int i = 0; i < 4; i++) jp_adv(p);
        *out = value_null();
        rc = 0;
    } else {
        diag_set(p->err, DIAG_SYNTAX, "<json>", p->line, p->col, "unexpected character in JSON");
    }
    p->depth--;
    return rc;
}

int json_parse(const char *src, size_t len, ZValue *out, Diagnostic *err) {
    if (!src || !out) return -1;
    JsonParser p = {src, len, 0, 1, 1, 0, err};
    if (jp_parse_value(&p, out) != 0) return -1;
    jp_ws(&p);
    if (p.pos != p.len) {
        value_free(out);
        diag_set(err, DIAG_SYNTAX, "<json>", p.line, p.col, "unexpected trailing content after JSON value");
        return -1;
    }
    return 0;
}
