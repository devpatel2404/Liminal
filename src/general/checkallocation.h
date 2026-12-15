#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#ifndef CHECKEDALLOC_H
#define CHECKEDALLOC_H

#ifdef __cplusplus
extern "C" {
#endif

void *checkedRealloc(void *previous, size_t size);
void *checkedMalloc(size_t size);
void *checked_arena_malloc(size_t size);

#ifdef __cplusplus
}
#endif

#endif
