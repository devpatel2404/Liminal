#include "./stack.h"
#include "./checkallocation.h"
#include <stddef.h>
#include <stdlib.h>

Stack *make_stack(ArenaAlloc *arena_alloc, size_t initial_capacity) {
  Stack *stack = arena_malloc(arena_alloc, sizeof(Stack));
  stack->capacity = initial_capacity;
  stack->size = 0;
  stack->scopes =
      arena_malloc(arena_alloc, sizeof(Hashmap *) * initial_capacity);

  return stack;
}

void push_scope(ArenaAlloc *arena_alloc, Stack *stack, Hashmap *scope) {
  if (!stack) {
    return;
  }

  if (stack->size == stack->capacity) {
    stack->capacity *= 2;
    stack->scopes = arena_realloc(arena_alloc, stack->scopes,
                                  stack->capacity * sizeof(Hashmap *),
                                  stack->capacity * sizeof(Hashmap *) / 2);
  }

  stack->scopes[stack->size++] = scope;
}

size_t stack_size(Stack *stack) {
  if (!stack) {
    return 0;
  }

  return stack->size;
}

Hashmap *peek_scope(Stack *stack) {
  if (!stack || stack->size == 0) {
    return NULL;
  }

  return stack->scopes[stack->size - 1];
}

void pop_scope(Stack *stack) {
  if (!stack || stack->size == 0) {
    return;
  }

  stack->scopes[stack->size - 1] = NULL;
  stack->size--;
}

bool is_empty(Stack *scopes) {
  if (!scopes) {
    return false;
  }

  return scopes->size == 0;
}

void *find_value(Stack *stack, void *item) {
  if (!stack || stack->size == 0) {
    return NULL;
  }

  for (size_t i = stack->size - 1; i >= 0; i--) {
    Hashmap *current = stack->scopes[i];
    const void *val = hashmap_get(current, item);
    if (val != NULL) {
      return (void *)val;
    }

    if (i == 0) {
      break;
    }
  }

  return NULL;
}

void *check_global(Stack *stack, void *item) {
  if (!stack || stack->size == 0) {
    return NULL;
  }

  Hashmap *current = stack->scopes[0];
  return (void *)hashmap_get(current, item);
}

void *check_local(Stack *stack, void *item) {
  if (!stack || stack->size == 0) {
    return NULL;
  }

  Hashmap *current = peek_scope(stack);
  return (void *)hashmap_get(current, item);
}

Hashmap *get_level(Stack *stack, size_t level) {
  if (!stack || stack->size == 0 || stack->size < level) {
    return NULL;
  }

  return stack->scopes[level];
}
