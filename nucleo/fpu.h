#ifndef FPU_H
#define FPU_H
#include "comum.h"
enum {FPU_X87=1,FPU_SSE=2,FPU_SSE2=4};
void fpu_iniciar(void);
unsigned fpu_recursos(void);
void fpu_novo(unsigned slot);
void fpu_restaurar(unsigned slot);
void fpu_salvar(unsigned slot);
void fpu_limpar(unsigned slot);
#endif
