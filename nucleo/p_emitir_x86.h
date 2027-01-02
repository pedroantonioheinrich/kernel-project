#ifndef P_EMITIR_X86_H
#define P_EMITIR_X86_H
#include "p_interno.h"
typedef struct {const char *mensagem;unsigned linha,coluna,unidade;} p_erro_nativo;
bool p_emitir_x86(const p_codigo *codigo,uint8_t *saida,unsigned capacidade,unsigned *tamanho,p_erro_nativo *erro);
#endif
