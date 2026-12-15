#include "./list.h"
#include <stddef.h>

#ifndef ARENA_ALLOC_H
#define ARENA_ALLOC_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ArenaAlloc {
  List *mem;
  size_t curr_idx;
  size_t curr_size;
  size_t curr_used;
} ArenaAlloc;

void make_arena_alloc(ArenaAlloc *arena_alloc, size_t init_size);

void *arena_malloc(ArenaAlloc *arena_alloc, size_t size);

void *arena_realloc(ArenaAlloc *arena_alloc, void *prev, size_t nw_size,
                    size_t old_size);

void make_arena_larger(ArenaAlloc *arena_alloc);

void free_arena_alloc(ArenaAlloc *arena_alloc);

#ifdef __cplusplus
}
#endif

#endif
