#include "./arena_alloc.h"
#include "hashmap.h"
#include <stddef.h>

#ifndef SCOPE_STACK_H
#define SCOPE_STACK_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct hashmap Hashmap;

typedef struct scope_stack {
  size_t size;
  size_t capacity;
  Hashmap **scopes;
} Stack;

Stack *make_stack(ArenaAlloc *arena_alloc, size_t initial_capacity);
void push_scope(ArenaAlloc *arena_alloc, Stack *stack, Hashmap *scope);
Hashmap *peek_scope(Stack *stack);
void pop_scope(Stack *stack);
bool is_empty(Stack *stack);
void *find_value(Stack *stack, void *item);
void *check_global(Stack *stack, void *item);
void *check_local(Stack *stack, void *item);
Hashmap *get_level(Stack *stack, size_t level);
size_t stack_size(Stack *stack);

#ifdef __cplusplus
}
#endif

#endif
