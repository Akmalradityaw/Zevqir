#include "builtins.h"
#include "array.h"

#include <stdlib.h>
#include <string.h>

static int is_sep(char c) { return c == '/' || c == '\\'; }

static const char *find_last_sep(const char *s, size_t n) {
    for (size_t i = n; i > 0; i--) {
        if (is_sep(s[i - 1])) return &s[i - 1];
    }
    return NULL;
}

int builtin_path_call(EvalContext *ctx, const char *name, const ZValue *args, size_t argc,
                      int *handled, ZValue *out, Diagnostic *err, int line, int col) {
    if (strcmp(name, "os_platform") == 0) {
        *handled = 1;
        if (argc != 0) { diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "os_platform expects 0 args"); return -1; }
#ifdef _WIN32
        *out = value_string_cstr("windows");
#elif defined(__APPLE__)
        *out = value_string_cstr("macos");
#else
        *out = value_string_cstr("linux");
#endif
        return 0;
    }
    if (strcmp(name, "path_join") == 0) {
        *handled = 1;
        if (argc != 2 || args[0].kind != TYPE_STRING || args[1].kind != TYPE_STRING) {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "path_join expects (string, string)");
            return -1;
        }
        const char *a = args[0].as.str->data; size_t al = args[0].as.str->len;
        const char *b = args[1].as.str->data; size_t bl = args[1].as.str->len;
        while (al > 1 && is_sep(a[al - 1])) al--;
        while (bl > 0 && is_sep(b[0])) { b++; bl--; }
        if (al == 0) { *out = value_string(b, bl); return 0; }
        if (bl == 0) { *out = value_string(a, al); return 0; }
        size_t need = al + 1 + bl;
        char *buf = malloc(need + 1);
        if (!buf) return -1;
        memcpy(buf, a, al);
        buf[al] = '/';
        memcpy(buf + al + 1, b, bl);
        buf[need] = '\0';
        *out = value_string(buf, need);
        free(buf);
        return 0;
    }
    if (strcmp(name, "path_dir") == 0 || strcmp(name, "path_base") == 0 || strcmp(name, "path_ext") == 0) {
        *handled = 1;
        if (argc != 1 || args[0].kind != TYPE_STRING) {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "%s expects (string)", name);
            return -1;
        }
        const char *s = args[0].as.str->data;
        size_t n = args[0].as.str->len;
        const char *sep = find_last_sep(s, n);
        if (strcmp(name, "path_dir") == 0) {
            if (!sep) *out = value_string_cstr(".");
            else if (sep == s) *out = value_string_cstr("/");
            else *out = value_string(s, (size_t)(sep - s));
            return 0;
        }
        const char *base = sep ? sep + 1 : s;
        if (strcmp(name, "path_base") == 0) {
            *out = value_string_cstr(base);
            return 0;
        }
        const char *dot = strrchr(base, '.');
        if (!dot || dot == base) *out = value_string_cstr("");
        else *out = value_string_cstr(dot);
        return 0;
    }
    return 0;
}
