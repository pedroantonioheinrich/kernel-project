#ifndef APLICATIVOS_H
#define APLICATIVOS_H
#include "comum.h"
#include "area_trabalho.h"
void aplicativos_iniciar(void);
bool editor_caminho(const char *caminho);
bool editor_arquivo_em_uso(const char *caminho);
bool editor_pode_mover(const char *origem,const char *destino);
void editor_atualizar_mudanca(const char *origem,const char *destino);
void editor_arrastar(int x,int y,int a,bool ativo);
void aplicativo_tecla(enum aplicativo_id id,uint16_t tecla);
void aplicativo_rolar(enum aplicativo_id id,int x,int y,int a,int passos);
void aplicativo_clicar(enum aplicativo_id id,int x,int y,int l,int a);
void aplicativo_desenhar(enum aplicativo_id id,int x,int y,int l,int a);
void monitor_atualizar(void);
#endif
