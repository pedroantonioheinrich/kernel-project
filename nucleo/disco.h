#ifndef DISCO_H
#define DISCO_H
#include "comum.h"
uint32_t disco_capacidade(void);
uint32_t disco_capacidade_importacao(void);
bool disco_ler(uint32_t setor,void *dados);
bool disco_ler_importacao(uint32_t setor,void *dados);
bool disco_gravar(uint32_t setor,const void *dados);
bool disco_sincronizar(void);
#endif
