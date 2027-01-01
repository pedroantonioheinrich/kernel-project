#ifndef PROGRAMAS_H
#define PROGRAMAS_H
#include "comum.h"
#define PROG_MAX 4
typedef enum {PROG_LIVRE,PROG_EXECUTANDO,PROG_FINALIZADO,PROG_FALHOU,PROG_PARADO} estado_programa;
typedef struct {uint32_t pid,passos;estado_programa estado;int32_t retorno;char nome[64];} info_programa;
const char *programa_exemplo(const char *nome,const char **caminho);
bool programa_iniciar(const char *caminho,const char *fonte);
void programas_atualizar(void);
const info_programa *programa_info(unsigned i);
bool programa_parar(uint32_t pid);
uint32_t programas_ativos(void);
#endif
