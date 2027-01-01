#ifndef AREA_TRABALHO_H
#define AREA_TRABALHO_H
#include "comum.h"
enum aplicativo_id{APP_TERMINAL, APP_EDITOR, APP_CALCULADORA, APP_MONITOR, APP_ARQUIVOS, APP_MANUAL, APP_GRAFICO, APP_NAVEGADOR, TOTAL_APPS};
void area_iniciar(void);
void area_abrir(enum aplicativo_id app);
void area_recolher(enum aplicativo_id app);
void area_tecla(uint16_t tecla);
void area_atualizar(void);
void area_sujar(void);
void area_configurar(void);
#endif
