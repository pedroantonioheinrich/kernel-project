#ifndef FURYA_P_STDLIB_H
#define FURYA_P_STDLIB_H
#include <stddef.h>
void *malloc(size_t bytes);
void *calloc(size_t quantidade,size_t bytes);
void *realloc(void *p,size_t bytes);
void free(void *p);
void exit(int status) __attribute__((noreturn));
int rand(void);
#endif
