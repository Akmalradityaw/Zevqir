#include "map.h"
#include "array.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static uint64_t fnv1a(const char *s) {
    uint64_t h = UINT64_C(14695981039346656037);
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        h ^= (uint64_t)(*p);
        h *= UINT64_C(1099511628211);
    }
    return h;
}

static char *dup_key(const char *s) {
    size_t n = strlen(s);
    char *c = malloc(n + 1);
    if (!c) return NULL;
    memcpy(c, s, n + 1);
    return c;
}

ZMap *map_new(void) {
    return calloc(1, sizeof(ZMap));
}

static size_t find_slot(const ZMapEntry *entries, size_t cap, const char *key) {
    size_t mask = cap - 1;
    size_t idx = (size_t)fnv1a(key) & mask;
    size_t first_tomb = cap;
    for (;;) {
        const ZMapEntry *e = &entries[idx];
        if (e->state == 0) {
            return (first_tomb != cap) ? first_tomb : idx;
        }
        if (e->state == 2) {
            if (first_tomb == cap) first_tomb = idx;
        } else if (strcmp(e->key, key) == 0) {
            return idx;
        }
        idx = (idx + 1) & mask;
    }
}

static int map_grow(ZMap *m, size_t new_cap) {
    ZMapEntry *ne = calloc(new_cap, sizeof(*ne));
    if (!ne) return -1;
    size_t count = 0;
    for (size_t i = 0; i < m->cap; i++) {
        if (m->entries[i].state != 1) continue;
        size_t slot = find_slot(ne, new_cap, m->entries[i].key);
        ne[slot] = m->entries[i];
        count++;
    }
    free(m->entries);
    m->entries = ne;
    m->cap = new_cap;
    m->count = count;
    m->used = count;
    return 0;
}

ZMap *map_clone(const ZMap *src) {
    ZMap *dst = map_new();
    if (!dst || !src) return dst;
    for (size_t i = 0; i < src->cap; i++) {
        if (src->entries[i].state == 1) {
            if (map_set(dst, src->entries[i].key, value_clone(&src->entries[i].val)) != 0) {
                map_free(dst);
                return NULL;
            }
        }
    }
    return dst;
}

void map_free(ZMap *m) {
    if (!m) return;
    for (size_t i = 0; i < m->cap; i++) {
        if (m->entries[i].state == 1) {
            free(m->entries[i].key);
            value_free(&m->entries[i].val);
        }
    }
    free(m->entries);
    free(m);
}

int map_set(ZMap *m, const char *key, ZValue val) {
    if (!m || !key) { value_free(&val); return -1; }
    if (m->cap == 0 || (m->used + 1) * 10 > m->cap * 7) {
        size_t ncap = (m->cap == 0) ? 16 : m->cap * 2;
        if (map_grow(m, ncap) != 0) { value_free(&val); return -1; }
    }
    size_t idx = find_slot(m->entries, m->cap, key);
    ZMapEntry *e = &m->entries[idx];
    if (e->state == 1) {
        value_free(&e->val);
        e->val = val;
        return 0;
    }
    char *k = dup_key(key);
    if (!k) { value_free(&val); return -1; }
    if (e->state == 0) m->used++;
    e->key = k;
    e->val = val;
    e->state = 1;
    m->count++;
    return 0;
}

int map_has(const ZMap *m, const char *key) {
    if (!m || !key || m->cap == 0) return 0;
    size_t idx = find_slot(m->entries, m->cap, key);
    return m->entries[idx].state == 1;
}

int map_get(const ZMap *m, const char *key, ZValue *out) {
    if (!m || !key || m->cap == 0) return 0;
    size_t idx = find_slot(m->entries, m->cap, key);
    if (m->entries[idx].state != 1) return 0;
    if (out) *out = value_clone(&m->entries[idx].val);
    return 1;
}

int map_get_checked(const ZMap *m, const char *key, ZValue *out, Diagnostic *err, const char *file, int line, int col) {
    if (!map_get(m, key, out)) {
        diag_set(err, DIAG_RUNTIME, file, line, col, "map key '%s' not found", key ? key : "");
        return -1;
    }
    return 0;
}

int map_remove(ZMap *m, const char *key) {
    if (!m || !key || m->cap == 0) return 0;
    size_t idx = find_slot(m->entries, m->cap, key);
    if (m->entries[idx].state != 1) return 0;
    free(m->entries[idx].key);
    value_free(&m->entries[idx].val);
    m->entries[idx].key = NULL;
    m->entries[idx].state = 2;
    m->count--;
    return 1;
}

ZArray *map_keys(const ZMap *m) {
    ZArray *arr = array_new();
    if (!arr || !m) return arr;
    for (size_t i = 0; i < m->cap; i++) {
        if (m->entries[i].state == 1) {
            array_push(arr, value_string_cstr(m->entries[i].key));
        }
    }
    return arr;
}
