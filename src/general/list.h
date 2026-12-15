#include <stddef.h>
#include <unistd.h>

#ifndef LIST_H
#define LIST_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ArenaAlloc ArenaAlloc;

typedef struct {
  void **data;
  size_t size;
  size_t capacity;
} List;

List *create_list(ArenaAlloc *arena_alloc, size_t init_capacity);
void make_list(ArenaAlloc *arena_alloc, List *list, size_t init_capacity);
void insert_item(ArenaAlloc *arena_alloc, List *list, void *data);
void *get_item(List *list, size_t index);
void push_item(ArenaAlloc *alloc, List *list, void *data);
void *pop_front(List *list);
void *pop_back(List *list);
void delete_item(List *list, void *to_delete);
void delete_item_index(List *list, size_t index);
void place_back(List *list, size_t index);
void replace_item(List *list, size_t index, void *data);
void *replace_and_return(List *list, size_t index, void *data);
void *peek_front(List *list);
void *peek_back(List *list); //
void increase_list_capacity(ArenaAlloc *arena_alloc, List *list);
void fit_list(List *list);
List *copy_list(ArenaAlloc *arena_alloc, List *list);
void append_list(ArenaAlloc *alloc, List *dst, List *src);
void clear_list(List *list);
void reverse_list(List *list);

void print_list_info(List *list);

#ifdef __cplusplus
}
#endif

#endif // !LIST_H
