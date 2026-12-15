#include "./checkallocation.h"
#include "./arena_alloc.h"
#include <stdio.h>
#include <stdlib.h>

void *checkedRealloc(void *previous, size_t size) {
  void *ptr = realloc(previous, size);
  if (ptr == NULL) {
    perror("Malloc Failed");
    exit(1);
  }

  return ptr;
}

void *checkedMalloc(size_t size) {
  void *ptr = malloc(size);
  if (ptr == NULL) {
    perror("Malloc Failed");
    exit(1);
  }

  return ptr;
}
