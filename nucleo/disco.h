#ifndef DISCO_H
#define DISCO_H
#include "comum.h"
/* IDENTIFY uma vez/unidade; 0 ausente ou incompatível; sem hotplug. */
uint32_t disco_capacidade(void);
uint32_t disco_capacidade_importacao(void);
/* Destino de512 bytes, publicado somente após conclusão bem-sucedida. */
bool disco_ler(uint32_t setor,void *dados);
bool disco_ler_importacao(uint32_t setor,void *dados);
bool disco_gravar(uint32_t setor,const void *dados);
bool disco_sincronizar(void);
#endif
