#include "builtins.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *read_stdin_line(int *eof_out) {
    *eof_out = 0;
    size_t cap = 128, len = 0;
    char *buf = malloc(cap);
    if (!buf) return NULL;
    for (;;) {
        int ch = fgetc(stdin);
        if (ch == EOF) {
            if (len == 0) {
                free(buf);
                *eof_out = 1;
                return NULL;
            }
            break;
        }
        if (ch == '\n') break;
        if (len + 2 > cap) {
            cap *= 2;
            char *tmp = realloc(buf, cap);
            if (!tmp) { free(buf); return NULL; }
            buf = tmp;
        }
        buf[len++] = (char)ch;
    }
    if (len > 0 && buf[len - 1] == '\r') len--;
    buf[len] = '\0';
    return buf;
}

static int ci_eq(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++; b++;
    }
    return *a == '\0' && *b == '\0';
}

static int print_optional_prompt(EvalContext *ctx, const ZValue *args, size_t argc,
                                 Diagnostic *err, int line, int col) {
    if (argc > 1) {
        diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "read function accepts at most 1 prompt arg");
        return -1;
    }
    if (argc == 1) {
        if (args[0].kind != TYPE_STRING || !args[0].as.str) {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "prompt must be a string");
            return -1;
        }
        fputs(args[0].as.str->data, stdout);
        fflush(stdout);
    }
    return 0;
}

int builtin_stdin_call(EvalContext *ctx, const char *name, const ZValue *args, size_t argc,
                       int *handled, ZValue *out, Diagnostic *err, int line, int col) {
    int is_line = (strcmp(name, "readLine") == 0);
    int is_int = (strcmp(name, "readInt") == 0);
    int is_float = (strcmp(name, "readFloat") == 0);
    int is_bool = (strcmp(name, "readBool") == 0);
    if (!is_line && !is_int && !is_float && !is_bool) return 0;
    *handled = 1;

    if (print_optional_prompt(ctx, args, argc, err, line, col) != 0) return -1;
    int eof = 0;
    char *line_buf = read_stdin_line(&eof);
    if (!line_buf) {
        diag_set(err, DIAG_IO, ctx->current_file, line, col,
                 eof ? "unexpected EOF on stdin" : "out of memory reading stdin");
        return -1;
    }
    if (is_line) {
        *out = value_string_cstr(line_buf);
        free(line_buf);
        return 0;
    }
    /* Trim whitespace for typed parsing */
    char *s = line_buf;
    while (*s && isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) s[--n] = '\0';

    if (is_int) {
        errno = 0;
        char *end = NULL;
        long long v = strtoll(s, &end, 10);
        if (n == 0 || errno == ERANGE || !end || *end != '\0') {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "invalid integer input '%s'", s);
            free(line_buf);
            return -1;
        }
        *out = value_int((int64_t)v);
        free(line_buf);
        return 0;
    }
    if (is_float) {
        errno = 0;
        char *end = NULL;
        double v = strtod(s, &end);
        if (n == 0 || errno == ERANGE || !end || *end != '\0') {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "invalid float input '%s'", s);
            free(line_buf);
            return -1;
        }
        *out = value_float(v);
        free(line_buf);
        return 0;
    }
    if (ci_eq(s, "true") || strcmp(s, "1") == 0) {
        *out = value_bool(1); free(line_buf); return 0;
    }
    if (ci_eq(s, "false") || strcmp(s, "0") == 0) {
        *out = value_bool(0); free(line_buf); return 0;
    }
    diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "invalid boolean input '%s'", s);
    free(line_buf);
    return -1;
}
