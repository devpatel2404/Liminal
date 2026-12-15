#include "./line_list.h"
#include <stdint.h>
#include <stdio.h>

void make_line_list(ArenaAlloc *alloc, LineList *line_list,
                    uint32_t init_capacity) {
  if (!line_list) {
    return;
  }

  uint32_t cap = (init_capacity == 0) ? 10 : init_capacity;
  line_list->capacity = cap;
  line_list->size = 0;
  line_list->starts = arena_malloc(alloc, sizeof(uint32_t) * cap);
  insert_line_into_list(alloc, line_list, 0);
}

void insert_line_into_list(ArenaAlloc *alloc, LineList *line_list,
                           uint32_t start) {
  if (!line_list) {
    return;
  }

  if (line_list->size == line_list->capacity) {
    increase_line_list_capacity(alloc, line_list);
  }

  line_list->starts[line_list->size++] = start;
}

uint32_t get_start_by_idx(LineList *line_list, uint32_t idx) {
  if (!line_list || !line_list->starts || line_list->size < idx) {
    return LIMINAL_INVALID_POSITION;
  }

  return line_list->starts[idx];
}

uint32_t get_line_by_offset(LineList *line_list, uint32_t offset) {
  if (!line_list || line_list->size == 0) {
    return LIMINAL_INVALID_POSITION;
  }

  uint32_t left = 0;
  uint32_t right = line_list->size - 1;
  while (left < right) {
    uint32_t middle = left + ((right - left) / 2);
    uint32_t middle_start = get_start_by_idx(line_list, middle);

    if (middle_start > offset) {
      right = middle;
    } else if (middle_start <= offset) {
      left = middle + 1;
    } else {
      return middle;
    }
  }

  return left - 1;
}

void increase_line_list_capacity(ArenaAlloc *alloc, LineList *line_list) {
  if (!line_list) {
    return;
  }

  line_list->capacity *= 2;
  line_list->starts = arena_realloc(alloc, line_list->starts,
                                    sizeof(uint32_t) * line_list->capacity,
                                    sizeof(uint32_t) * line_list->capacity / 2);
}

void print_line_list(LineList *line_list) {
  if (!line_list) {
    return;
  }

  if (line_list->size == 0) {
    printf("Line list is empty.\n");
  }

  printf("Line 0 Start: 0");
  for (uint32_t idx = 1; idx < line_list->size; idx++) {
    printf(" | Line %d Start: %d", idx, get_start_by_idx(line_list, idx));
  }
  printf("\n");
}
