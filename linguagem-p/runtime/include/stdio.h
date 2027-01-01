#ifndef FURYA_P_STDIO_H
#define FURYA_P_STDIO_H
#include <stddef.h>
int printf(const char *formato,...);
int snprintf(char *destino,size_t capacidade,const char *formato,...);
int scanf(const char *formato,...);
#endif
