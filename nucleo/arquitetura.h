#ifndef ARQUITETURA_H
#define ARQUITETURA_H
#include "comum.h"
#define FREQUENCIA_RELOGIO 100u
void interrupcoes_iniciar(void);
void interrupcoes_ativar(void);
uint32_t relogio_pulsos(void);
uint32_t relogio_segundos(void);
void tratar_relogio(void);
void tratar_entrada(uint32_t irq);
void falha_processador(void);
#endif
