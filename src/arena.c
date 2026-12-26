#include "arena.h"

#include <stdlib.h>

static size_t align8(size_t n) {
    return (n + 7U) & ~(size_t)7U;
}

static ArenaBlock *block_new(size_t cap) {
    ArenaBlock *b = malloc(sizeof(ArenaBlock) + cap);
    if (!b) return NULL;
    b->next = NULL;
    b->cap = cap;
    b->used = 0;
    return b;
}

void arena_init(Arena *a, size_t default_cap) {
    if (!a) return;
    a->head = NULL;
    a->current = NULL;
    a->default_cap = (default_cap < 64) ? 4096 : default_cap;
}

void *arena_alloc(Arena *a, size_t size) {
    if (!a || size == 0) return NULL;
    size_t need = align8(size);
    if (!a->current || a->current->used + need > a->current->cap) {
        if (a->current && a->current->next && a->current->next->cap >= need) {
            a->current = a->current->next;
            a->current->used = 0;
        } else {
            size_t cap = (need > a->default_cap) ? need : a->default_cap;
            ArenaBlock *nb = block_new(cap);
            if (!nb) return NULL;
            if (!a->head) {
                a->head = nb;
            } else {
                nb->next = a->current->next;
                a->current->next = nb;
            }
            a->current = nb;
        }
    }
    void *ptr = a->current->data + a->current->used;
    a->current->used += need;
    return ptr;
}

void arena_reset(Arena *a) {
    if (!a) return;
    for (ArenaBlock *b = a->head; b != NULL; b = b->next) {
        b->used = 0;
    }
    a->current = a->head;
}

void arena_free(Arena *a) {
    if (!a) return;
    ArenaBlock *b = a->head;
    while (b != NULL) {
        ArenaBlock *next = b->next;
        free(b);
        b = next;
    }
    a->head = NULL;
    a->current = NULL;
}
