#include "./character_list.h"
#include "./arena_alloc.h"
#include "./checkallocation.h"
#include <stdlib.h>
#include <string.h>

// change naming struct these names are way too long
CharacterList *create_character_list(ArenaAlloc *arena_alloc,
                                     size_t init_capacity) {
  CharacterList *list = arena_malloc(arena_alloc, sizeof(CharacterList));
  list->characters =
      (char *)arena_malloc(arena_alloc, sizeof(char) * init_capacity);
  list->characters[0] = '\0';
  list->size = 0;
  list->capacity = init_capacity;
  return list;
}

void make_character_list(ArenaAlloc *arena_alloc, CharacterList *list,
                         size_t init_capacity) {
  if (!list) {
    return;
  }

  size_t cap = (init_capacity == 0) ? 10 : init_capacity;
  list->capacity = cap;
  list->size = 0;
  list->characters = (char *)arena_malloc(arena_alloc, sizeof(char) * cap);
  list->characters[0] = '\0';
}

CharacterList *make_list_from_str_shallow(ArenaAlloc *alloc, char *str) {
  CharacterList *list = arena_malloc(alloc, sizeof(CharacterList));
  list->characters = str;
  size_t size = strlen(str);
  list->capacity = size + 1;
  list->size = size;
  return list;
}

CharacterList *make_list_from_str_deep(ArenaAlloc *alloc, char *str) {
  size_t str_size = strlen(str);
  CharacterList *list = create_character_list(alloc, str_size + 1);

  strncpy(list->characters, str, str_size);
  list->characters[str_size] = '\0';
  return list;
}

void insert_character(ArenaAlloc *arena_alloc, CharacterList *list,
                      char character) {
  if (!list) {
    return;
  }

  if (list->capacity - 1 == list->size) {
    increase_character_list_capacity(arena_alloc, list);
  }

  list->characters[list->size++] = character;
  list->characters[list->size] = '\0';
}

void append_const_string(ArenaAlloc *arena_alloc, CharacterList *list,
                         const char *str) {
  size_t str_size = strlen(str);
  for (size_t i = 0; i < str_size; i++) {
    insert_character(arena_alloc, list, str[i]);
  }
}

void append_string(ArenaAlloc *arena_alloc, CharacterList *list, char *str) {
  size_t str_size = strlen(str);
  for (size_t i = 0; i < str_size; i++) {
    insert_character(arena_alloc, list, str[i]);
  }
}

char get_character_from_list(CharacterList *list, size_t index) {
  if (!list || index >= list->size) {
    return '\0';
  }

  return list->characters[index];
}

//
void delete_character_from_list(CharacterList *list, char delete_character) {
  if (!list || !delete_character) {
    return;
  }
}

//
void delete_character_index(CharacterList *list, size_t index) {
  if (!list || list->size <= index) {
    return;
  }
}

char pop_character(CharacterList *list) {
  if (!list || list->size == 0) {
    return '\0';
  }

  char last_element = list->characters[list->size - 1];
  list->size--;
  list->characters[list->size] = '\0';
  return last_element;
}

void increase_character_list_capacity(ArenaAlloc *arena_alloc,
                                      CharacterList *list) {
  if (!list) {
    return;
  }

  list->capacity *= 2;
  list->characters = (char *)arena_realloc(arena_alloc, list->characters,
                                           sizeof(char) * list->capacity,
                                           sizeof(char) * list->capacity / 2);
}

void fit_character_list(CharacterList *list) {
  if (!list) {
    return;
  }

  if (list->size == 0) {
    free(list->characters);
    list->capacity = 0;
  }

  if (list->size <= list->capacity) {
    list->capacity = list->size;
  }
}

CharacterList *copy_character_list(ArenaAlloc *arena_alloc,
                                   CharacterList *list) {
  if (!list) {
    return NULL;
  }

  CharacterList *copy =
      (CharacterList *)arena_malloc(arena_alloc, sizeof(CharacterList));
  make_character_list(arena_alloc, copy, list->capacity);

  for (size_t i = 0; i < list->size; i++) {
    insert_character(arena_alloc, copy, list->characters[i]);
  }

  return copy;
}

char *character_list_to_string(ArenaAlloc *arena_alloc, CharacterList *list) {
  if (!list || list->size == 0) {
    return NULL;
  }

  char *str = (char *)arena_malloc(arena_alloc, sizeof(char) * list->size + 1);
  for (size_t i = 0; i < list->size; i++) {
    str[i] = get_character_from_list(list, i);
  }

  return str;
}
