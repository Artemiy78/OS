#ifndef ALLOCATOR_H
#define ALLOCATOR_H

#include <stddef.h>

typedef struct Allocator Allocator;

Allocator *mk_create(void *mem, size_t size);
void *mk_alloc(Allocator *a, size_t size);
void mk_free(Allocator *a, void *p);

Allocator *buddy_create(void *mem, size_t size);
void *buddy_alloc(Allocator *a, size_t size);
void buddy_free(Allocator *a, void *p);

#endif
