#define _POSIX_C_SOURCE 200809L
#include "dotenv.h"
#include "file_loader.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char *key;
    char *val;
} DotEntry;

static DotEntry *g_entries = NULL;
static size_t g_count = 0;
static size_t g_cap = 0;

static char *dup_slice(const char *s, size_t n) {
    char *c = malloc(n + 1);
    if (!c) return NULL;
    memcpy(c, s, n);
    c[n] = '\0';
    return c;
}

void dotenv_clear(void) {
    for (size_t i = 0; i < g_count; i++) {
        free(g_entries[i].key);
        free(g_entries[i].val);
    }
    free(g_entries);
    g_entries = NULL;
    g_count = 0;
    g_cap = 0;
}

static int dotenv_set(const char *key, size_t klen, const char *val, size_t vlen) {
    for (size_t i = 0; i < g_count; i++) {
        if (strlen(g_entries[i].key) == klen && memcmp(g_entries[i].key, key, klen) == 0) {
            char *nv = dup_slice(val, vlen);
            if (!nv) return -1;
            free(g_entries[i].val);
            g_entries[i].val = nv;
            return 0;
        }
    }
    if (g_count >= g_cap) {
        size_t ncap = (g_cap == 0) ? 16 : g_cap * 2;
        DotEntry *tmp = realloc(g_entries, ncap * sizeof(*tmp));
        if (!tmp) return -1;
        g_entries = tmp;
        g_cap = ncap;
    }
    char *k = dup_slice(key, klen);
    char *v = dup_slice(val, vlen);
    if (!k || !v) { free(k); free(v); return -1; }
    g_entries[g_count].key = k;
    g_entries[g_count].val = v;
    g_count++;
    return 0;
}

int dotenv_load(const char *path, Diagnostic *err) {
    SourceBuffer buf;
    if (file_load_raw(path, &buf, err) != 0) return -1;
    const char *p = buf.data;
    int line_no = 1;
    while (*p != '\0') {
        const char *end = p;
        while (*end != '\0' && *end != '\n') end++;
        const char *ls = p;
        const char *le = end;
        while (ls < le && (*ls == ' ' || *ls == '\t')) ls++;
        while (le > ls && (le[-1] == ' ' || le[-1] == '\t' || le[-1] == '\r')) le--;
        if (ls < le && *ls != '#') {
            const char *eq = memchr(ls, '=', (size_t)(le - ls));
            if (eq == NULL || eq == ls) {
                diag_set(err, DIAG_IO, path, line_no, 1, "invalid .env line");
                file_free(&buf);
                return -1;
            }
            const char *ke = eq;
            while (ke > ls && (ke[-1] == ' ' || ke[-1] == '\t')) ke--;
            const char *vs = eq + 1;
            while (vs < le && (*vs == ' ' || *vs == '\t')) vs++;
            if (le - vs >= 2 && ((vs[0] == '"' && le[-1] == '"') || (vs[0] == '\'' && le[-1] == '\''))) {
                vs++;
                le--;
            }
            if (dotenv_set(ls, (size_t)(ke - ls), vs, (size_t)(le - vs)) != 0) {
                diag_set(err, DIAG_IO, path, line_no, 1, "out of memory loading .env");
                file_free(&buf);
                return -1;
            }
        }
        p = (*end == '\n') ? end + 1 : end;
        line_no++;
    }
    file_free(&buf);
    return 0;
}

const char *dotenv_get(const char *key, const char *fallback) {
    if (!key) return fallback;
    const char *os_val = getenv(key);
    if (os_val != NULL) return os_val;
    for (size_t i = 0; i < g_count; i++) {
        if (strcmp(g_entries[i].key, key) == 0) return g_entries[i].val;
    }
    return fallback;
}
