#ifndef NAVEGADOR_H
#define NAVEGADOR_H
#include "comum.h"
void navegador_abrir(void);
void navegador_abrir_rede(void);
void navegador_fechar(void);
void navegador_atualizar(void);
void navegador_tecla(uint16_t t);
void navegador_rolar(int passos);
void navegador_clicar(int x,int y,int l,int a);
void navegador_desenhar(int x,int y,int l,int a);
#endif
