#ifndef GRAFICO_NATIVO_H
#define GRAFICO_NATIVO_H
#include "comum.h"
#define GRAF_L 320
#define GRAF_A 200
void grafico_resetar(unsigned slot);
int32_t grafico_abrir(unsigned slot);
int32_t grafico_retangulo(unsigned slot,uint32_t pos,uint32_t dim,uint32_t rgb);
int32_t grafico_apresentar(unsigned slot);
int32_t grafico_ler_tecla(unsigned slot);
int32_t grafico_texto(unsigned slot,uint32_t pedido);
int32_t grafico_linha_slot(unsigned slot,uint32_t inicio,uint32_t fim,uint32_t cor);
int32_t grafico_circulo_slot(unsigned slot,uint32_t pos,uint32_t raio,uint32_t cor);
int32_t grafico_ler_clique(unsigned slot);
int32_t grafico_fechar_slot(unsigned slot);
bool grafico_dialogo(unsigned slot,const char *titulo,const char *texto);
void grafico_tecla(uint16_t tecla);
void grafico_mouse(int x,int y,int largura,int altura,bool pressionado,bool inicio);
int32_t grafico_ler_ponteiro(unsigned slot);
int32_t p_grafico_ponteiro(uint32_t pid);
bool p_grafico_ativo(uint32_t pid);
void grafico_clicar(int x,int y,int largura,int altura);
void grafico_desenhar(int x,int y,int largura,int altura);
void grafico_fechar(void);
int32_t p_grafico_abrir(uint32_t pid);
int32_t p_grafico_retangulo(uint32_t pid,int32_t x,int32_t y,int32_t l,int32_t a,int32_t cor);
int32_t p_grafico_texto(uint32_t pid,int32_t x,int32_t y,int32_t cor,const char *texto);
int32_t p_grafico_apresentar(uint32_t pid);
int32_t p_grafico_tecla(uint32_t pid);
int32_t p_grafico_fechar(uint32_t pid);
int32_t p_grafico_linha(uint32_t pid,int32_t x,int32_t y,int32_t fx,int32_t fy,int32_t cor);
int32_t p_grafico_circulo(uint32_t pid,int32_t x,int32_t y,int32_t r,int32_t cor);
int32_t p_grafico_clique(uint32_t pid);

#endif
