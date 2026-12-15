#include "./arena_alloc.h"
#include "./checkallocation.h"
#include <assert.h>
#include <stddef.h>
#include <string.h>

#define KB 1024
#define MB (KB * KB)
#define GB (MB * KB)

// try to make sure this is never realloc every
void make_arena_alloc(ArenaAlloc *arena_alloc, size_t init_size) {
  assert(arena_alloc != NULL);

  arena_alloc->curr_used = 0;
  arena_alloc->curr_size = ((init_size == 0) ? 10 : init_size) * MB;
  arena_alloc->curr_idx = 0;
  arena_alloc->mem = checkedMalloc(sizeof(List));

  arena_alloc->mem->data = checkedMalloc(sizeof(void *) * 20);
  arena_alloc->mem->capacity = 20;
  arena_alloc->mem->size = 0;

  void *first_block = checkedMalloc(arena_alloc->curr_size);
  arena_alloc->mem->data[arena_alloc->curr_idx] = first_block;
  arena_alloc->mem->size++;
}

void *arena_malloc(ArenaAlloc *arena_alloc, size_t size) {
  if (arena_alloc == NULL || arena_alloc->mem == NULL) {
    perror("Arena alloc is not working.\n");
    exit(1);
  }

  if (arena_alloc->curr_used + size > arena_alloc->curr_size) {
    make_arena_larger(arena_alloc);
  }

  void *curr_buffer = get_item(arena_alloc->mem, arena_alloc->curr_idx);
  void *ptr = (char *)curr_buffer + arena_alloc->curr_used;
  arena_alloc->curr_used += size;
  return ptr;
}

void *arena_realloc(ArenaAlloc *arena_alloc, void *prev, size_t nw_size,
                    size_t old_size) {
  if (arena_alloc == NULL || arena_alloc->mem == NULL) {
    perror("Arena alloc is not working.\n");
    exit(1);
  }

  if (arena_alloc->curr_used + nw_size > arena_alloc->curr_size) {
    make_arena_larger(arena_alloc);
  }

  void *curr_buffer = get_item(arena_alloc->mem, arena_alloc->curr_idx);
  void *ptr = (char *)curr_buffer + arena_alloc->curr_used;
  arena_alloc->curr_used += nw_size;
  memcpy(ptr, prev, old_size);

  return ptr;
}

void make_arena_larger(ArenaAlloc *arena_alloc) {
  if (arena_alloc == NULL || arena_alloc->mem == NULL) {
    perror("Arena alloc is not working.\n");
    exit(1);
  }

  if (arena_alloc->mem->size == arena_alloc->mem->capacity) {
    arena_alloc->mem->capacity *= 2;
    arena_alloc->mem->data = checkedRealloc(
        arena_alloc->mem->data, sizeof(void *) * arena_alloc->mem->capacity);
  }

  void *new_block = checkedMalloc(arena_alloc->curr_size);
  arena_alloc->mem->data[arena_alloc->curr_idx + 1] = new_block;
  arena_alloc->curr_idx++;
  arena_alloc->mem->size++;
  arena_alloc->curr_used = 0;
}

void free_arena_alloc(ArenaAlloc *arena_alloc) {
  assert(arena_alloc != NULL);

  if (arena_alloc->mem != NULL) {
    for (size_t i = 0; i < arena_alloc->curr_idx; i++) {
      void *buf = get_item(arena_alloc->mem, i);
      free(buf);
    }

    free(arena_alloc->mem);
  }

  free(arena_alloc);
}
