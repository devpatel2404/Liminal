#include "./list.h"
#include "./arena_alloc.h"
#include "./checkallocation.h"
#include <stdlib.h>
#include <string.h>

List *create_list(ArenaAlloc *arena_alloc, size_t init_capacity) {
  List *nw = arena_malloc(arena_alloc, sizeof(List));
  nw->capacity = init_capacity;
  nw->size = 0;
  nw->data = arena_malloc(arena_alloc, sizeof(void *) * init_capacity);
  return nw;
}

void make_list(ArenaAlloc *arena_alloc, List *list, size_t init_capacity) {
  if (!list) {
    return;
  }

  size_t cap = (init_capacity == 0) ? 10 : init_capacity;
  list->capacity = cap;
  list->size = 0;
  list->data = arena_malloc(arena_alloc, sizeof(void *) * cap);
}

void insert_item(ArenaAlloc *arena_alloc, List *list, void *data) {
  if (!list) {
    return;
  }

  if (list->capacity == list->size) {
    increase_list_capacity(arena_alloc, list);
  }

  list->data[list->size++] = data;
}

void *get_item(List *list, size_t index) {
  if (!list || index >= list->size || index >= list->capacity) {
    return NULL;
  }

  if (!list->data) {
    return NULL;
  }

  void *val = list->data[index];
  return val;
}

void push_item(ArenaAlloc *alloc, List *list, void *data) {
  if (!list) {
    return;
  }

  void *temp = data;
  for (size_t i = 0; i < list->size; i++) {
    temp = replace_and_return(list, i, temp);
  }

  insert_item(alloc, list, temp);
  return;
}

// could have a list where order does and doesn't matter ?
// just for speed matter = O(n) doesn't matter = O(1)
void *pop_front(List *list) {
  if (!list || list->size == 0) {
    return NULL;
  }

  void *temp = NULL;
  for (size_t i = list->size - 1; i > 0; i--) {
    temp = replace_and_return(list, i, temp);
  }

  temp = replace_and_return(list, 0, temp);

  list->size--;
  return temp;
}

void *pop_back(List *list) {
  if (!list || list->size == 0) {
    return NULL;
  }

  void *last_element = replace_and_return(list, list->size - 1, NULL);
  list->size--;
  return last_element;
}

//
void delete_item(List *list, void *delete) {
  if (!list || !delete) {
    return;
  }
}

// O(n)
void delete_item_index(List *list, size_t index) {
  if (!list || list->size <= index) {
    return;
  }
}

void place_back(List *list, size_t index) {
  if (index >= list->size || index == list->size - 1) {
    return;
  }

  void *di = get_item(list, index);
  void *bk = peek_back(list);
  list->data[list->size - 1] = di;
  list->data[index] = bk;
}

void replace_item(List *list, size_t index, void *data) {
  if (!list || list->size <= index) {
    return;
  }

  list->data[index] = data;
  // maybe make a function that will return the replaced
}

void *replace_and_return(List *list, size_t index, void *data) {
  if (!list || list->size <= index) {
    return NULL;
  }

  void *replaced = list->data[index];
  list->data[index] = data;
  return replaced;
}

void *peek_front(List *list) {
  if (!list || list->size == 0) {
    return NULL;
  }

  return list->data[0];
}

void *peek_back(List *list) {
  if (!list || list->size == 0) {
    return NULL;
  }

  return list->data[list->size - 1];
}

void increase_list_capacity(ArenaAlloc *arena_alloc, List *list) {
  if (!list) {
    return;
  }

  list->capacity *= 2;
  list->data =
      arena_realloc(arena_alloc, list->data, sizeof(void *) * list->capacity,
                    sizeof(void *) * list->capacity / 2);
}

void fit_list(List *list) {
  if (!list) {
    return;
  }

  if (list->size == 0) {
    free(list->data);
    list->capacity = 0;
  }

  if (list->size <= list->capacity) {
    list->capacity = list->size;
  }
}

//
List *copy_list(ArenaAlloc *arena_alloc, List *list) { // deep deep copy?
  if (!list) {
    return NULL;
  }

  List *copy = arena_malloc(arena_alloc, sizeof(List));
  make_list(arena_alloc, copy, list->capacity);

  for (size_t i = 0; i < list->size; i++) {
    insert_item(arena_alloc, copy, list->data[i]);
  }

  return copy;
}

void print_list_info(List *list) {
  if (!list) {
    printf("List is null. \n");
    return;
  }

  printf("List: %p | size: %zu | capacity: %zu.\n", &list, list->size,
         list->capacity);
}

void append_list(ArenaAlloc *alloc, List *dst, List *src) {
  if (!dst || !src) {
    return;
  }

  for (size_t i = 0; i < src->size; i++) {
    insert_item(alloc, dst, get_item(src, i));
  }

  return;
}

void clear_list(List *list) {
  if (!list || !list->data) {
    return;
  }

  for (size_t i = 0; i < list->size; i++) {
    list->data[i] = NULL;
  }

  list->size = 0;
}

void reverse_list(List *list) {
  if (!list || list->size <= 1 || !list->data) {
    return;
  }

  size_t left = 0, right = list->size - 1;
  while (left < right) {
    void *temp = list->data[left];
    list->data[left] = list->data[right];
    list->data[right] = temp;
    left++;
    right--;
  }
}
