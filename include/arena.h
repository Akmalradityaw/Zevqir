#ifndef ZEVQIR_ARENA_H
#define ZEVQIR_ARENA_H

#include <stddef.h>

typedef struct ArenaBlock {
    struct ArenaBlock *next;
    size_t cap;
    size_t used;
    unsigned char data[1];
} ArenaBlock;

typedef struct {
    ArenaBlock *head;
    ArenaBlock *current;
    size_t default_cap;
} Arena;

void arena_init(Arena *a, size_t default_cap);
void *arena_alloc(Arena *a, size_t size);
void arena_reset(Arena *a);
void arena_free(Arena *a);

#endif /* ZEVQIR_ARENA_H */
