#ifndef MEMORIA_H
#define MEMORIA_H
#include "comum.h"
#include "multiboot.h"
#define CAPACIDADE_HEAP (256u*1024u)
void memoria_iniciar(const informacao_multiboot *mb);
void *memoria_alocar(size_t n);
bool memoria_liberar(void *p);
uint32_t memoria_usada(void);
uint32_t memoria_pico(void);
uint32_t memoria_livre(void);
uint32_t memoria_ram_kib(void);
bool memoria_autoteste(void);
#endif
