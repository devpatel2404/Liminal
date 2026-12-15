#include "./arena_alloc.h"
#include <stddef.h>
#include <stdint.h>
#include <unistd.h>

#ifndef LINE_LIST_H
#define LINE_LIST_H

#ifdef __cplusplus
extern "C" {
#endif

#define LIMINAL_INVALID_POSITION UINT32_MAX

typedef struct {
  uint32_t *starts;
  uint32_t size;
  uint32_t capacity;
} LineList;

void make_line_list(ArenaAlloc *alloc, LineList *line_list,
                    uint32_t init_capacity);
void insert_line_into_list(ArenaAlloc *alloc, LineList *line_list,
                           uint32_t start);
uint32_t get_start_by_idx(LineList *line_list, uint32_t idx);
uint32_t get_line_by_offset(LineList *line_list, uint32_t offset);
void increase_line_list_capacity(ArenaAlloc *alloc, LineList *line_list);
void print_line_list(LineList *line_list);

#ifdef __cplusplus
}
#endif

#endif
