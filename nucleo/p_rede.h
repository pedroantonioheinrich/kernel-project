#ifndef P_REDE_H
#define P_REDE_H
#include "comum.h"
/* Serviço GET cooperativo compartilhado, identidade distinta para BRX e VM P. */
#define P_HTTP_DONO_BRX 0x80000000u
int32_t p_http_iniciar(uint32_t pid,const char *url);
int32_t p_http_atualizar(uint32_t pid,char *saida,unsigned cap,bool permitir_trecho,bool *parcial);
void p_http_cancelar(uint32_t pid);
#endif
