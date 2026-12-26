#include "builtins.h"

#include <ctype.h>
#include <string.h>

/* Iterative linear-time glob matching (* and ?) to avoid ReDoS backtracking */
static int glob_match(const char *text, const char *pat) {
    const char *t = text, *p = pat;
    const char *star = NULL, *star_t = NULL;
    while (*t) {
        if (*p == '?' || *p == *t) { p++; t++; }
        else if (*p == '*') { star = ++p; star_t = t; }
        else if (star) { p = star; t = ++star_t; }
        else return 0;
    }
    while (*p == '*') p++;
    return *p == '\0';
}

/* Simple regex subset (^, $, ., *, \d, \w, char) with step budget to prevent ReDoS */
static int rx_atom_match(const char *p, char c, size_t *step) {
    if (p[0] == '\\' && p[1] != '\0') {
        *step = 2;
        if (p[1] == 'd') return isdigit((unsigned char)c);
        if (p[1] == 'w') return isalnum((unsigned char)c) || c == '_';
        return p[1] == c;
    }
    *step = 1;
    if (p[0] == '.') return 1;
    return p[0] == c;
}

static int rx_match_here(const char *pat, const char *txt, int *budget) {
    if (--(*budget) <= 0) return -1;
    size_t steps = 0;
    if (pat[0] == '\0') return 1;
    if (pat[0] == '$' && pat[1] == '\0') return *txt == '\0';
    size_t adv = 0;
    if (pat[0] != '\\' && pat[0] != '\0') adv = 1;
    else if (pat[0] == '\\' && pat[1] != '\0') adv = 2;
    else return 0;
    if (pat[adv] == '*') {
        const char *next = pat + adv + 1;
        const char *t = txt;
        for (;;) {
            int mr = rx_match_here(next, t, budget);
            if (mr != 0) return mr;
            if (*t == '\0' || !rx_atom_match(pat, *t, &steps)) break;
            t++;
        }
        return 0;
    }
    if (*txt != '\0' && rx_atom_match(pat, *txt, &steps)) {
        return rx_match_here(pat + steps, txt + 1, budget);
    }
    return 0;
}

int builtin_match_call(EvalContext *ctx, const char *name, const ZValue *args, size_t argc,
                       int *handled, ZValue *out, Diagnostic *err, int line, int col) {
    if (strcmp(name, "str_match") == 0) {
        *handled = 1;
        if (argc != 2 || args[0].kind != TYPE_STRING || args[1].kind != TYPE_STRING) {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "str_match expects (text: string, pattern: string)");
            return -1;
        }
        *out = value_bool(glob_match(args[0].as.str->data, args[1].as.str->data));
        return 0;
    }
    if (strcmp(name, "regex_match") == 0) {
        *handled = 1;
        if (argc != 2 || args[0].kind != TYPE_STRING || args[1].kind != TYPE_STRING) {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "regex_match expects (text: string, pattern: string)");
            return -1;
        }
        const char *txt = args[0].as.str->data;
        const char *pat = args[1].as.str->data;
        if (strlen(pat) > 128) {
            diag_set(err, DIAG_RUNTIME, ctx->current_file, line, col, "regex pattern too long (max 128)");
            return -1;
        }
        int budget = 100000;
        if (pat[0] == '^') {
            int mr = rx_match_here(pat + 1, txt, &budget);
            if (mr < 0) { diag_set(err, DIAG_RUNTIME, ctx->current_file, line, col, "regex step budget exceeded"); return -1; }
            *out = value_bool(mr == 1);
            return 0;
        }
        for (const char *t = txt; ; t++) {
            int mr = rx_match_here(pat, t, &budget);
            if (mr < 0) { diag_set(err, DIAG_RUNTIME, ctx->current_file, line, col, "regex step budget exceeded"); return -1; }
            if (mr == 1) { *out = value_bool(1); return 0; }
            if (*t == '\0') break;
        }
        *out = value_bool(0);
        return 0;
    }
    return 0;
}
