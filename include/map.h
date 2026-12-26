#ifndef ZEVQIR_MAP_H
#define ZEVQIR_MAP_H

#include <stddef.h>
#include "diag.h"
#include "value.h"

typedef struct {
    char *key;
    ZValue val;
    unsigned char state; /* 0=empty, 1=used, 2=tombstone */
} ZMapEntry;

struct ZMap {
    ZMapEntry *entries;
    size_t count;
    size_t used;
    size_t cap;
};

ZMap *map_new(void);
ZMap *map_clone(const ZMap *src);
void map_free(ZMap *m);
int map_set(ZMap *m, const char *key, ZValue val);
int map_has(const ZMap *m, const char *key);
int map_get(const ZMap *m, const char *key, ZValue *out);
int map_get_checked(const ZMap *m, const char *key, ZValue *out, Diagnostic *err, const char *file, int line, int col);
int map_remove(ZMap *m, const char *key);
ZArray *map_keys(const ZMap *m);

#endif /* ZEVQIR_MAP_H */
