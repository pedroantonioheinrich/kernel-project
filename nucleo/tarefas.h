#ifndef TAREFAS_H
#define TAREFAS_H
#include "comum.h"
#define MAX_TAREFAS 6
typedef void (*funcao_tarefa)(void);
void tarefas_iniciar(void);
bool tarefa_criar(const char *nome,funcao_tarefa funcao);
void ceder(void);
uint32_t tarefas_quantidade(void);
const char *tarefa_nome(uint32_t i);
uint32_t tarefa_rodadas(uint32_t i);
#endif
