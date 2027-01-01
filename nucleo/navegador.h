#ifndef NAVEGADOR_H
#define NAVEGADOR_H
#include "comum.h"
/* Última resposta pública interpretada nesta sessão, nunca uma sondagem automática. */
const char *navegador_rede_ultima(unsigned *codigo,uint32_t *segundos);
void navegador_abrir(void);
void navegador_abrir_rede(void);
bool navegador_ir(const char *destino,bool direto);
bool navegador_pesquisar(const char *consulta,bool wiki);
void navegador_fechar(void);
void navegador_atualizar(void);
void navegador_tecla(uint16_t t);
void navegador_rolar(int passos);
void navegador_clicar(int x,int y,int l,int a);
void navegador_mouse(int x,int y);
void navegador_desenhar(int x,int y,int l,int a);
#endif
