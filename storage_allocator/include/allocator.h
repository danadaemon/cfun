#ifndef ALLOCATOR_H
#define ALLOCATOR_H

#include <stddef.h>

// Exercise 8.7 & Base K&R
void *kr_malloc(unsigned nbytes);
void kr_free(void *ap);

// Exercise 8.6
void *kr_calloc(unsigned n, unsigned size);

// Exercise 8.8
void kr_bfree(void *p, unsigned n);

#endif // ALLOCATOR_H
