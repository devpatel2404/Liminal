#include "./arena_alloc.h"
#include <stddef.h>
#include <unistd.h>

#ifndef CHARACTER_LIST_H
#define CHARACTER_LIST_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  char *characters;
  size_t size;
  size_t capacity;
} CharacterList;

CharacterList *create_character_list(ArenaAlloc *arena_alloc,
                                     size_t init_capacity);
void make_character_list(ArenaAlloc *arena_alloc, CharacterList *list,
                         size_t init_capacity);
CharacterList *make_list_from_str_shallow(ArenaAlloc *alloc, char *str);
CharacterList *make_list_from_str_deep(ArenaAlloc *alloc, char *str);
void insert_character(ArenaAlloc *arena_alloc, CharacterList *list,
                      char character);
void append_const_string(ArenaAlloc *arena_alloc, CharacterList *list,
                         const char *str);
void append_string(ArenaAlloc *arena_alloc, CharacterList *list, char *str);
char get_character_from_list(CharacterList *list, size_t index);
char pop_character(CharacterList *list);
void increase_character_list_capacity(ArenaAlloc *arena_alloc,
                                      CharacterList *list);
void fit_character_list(CharacterList *list);
CharacterList *copy_character_list(ArenaAlloc *arena_alloc,
                                   CharacterList *list);
char *character_list_to_string(ArenaAlloc *arena_alloc, CharacterList *list);

#ifdef __cplusplus
}
#endif

#endif
