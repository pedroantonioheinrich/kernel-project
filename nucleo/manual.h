#ifndef MANUAL_H
#define MANUAL_H
#include "comum.h"
void manual_consultar(const char *termo);
void manual_tecla(uint16_t tecla);
void manual_rolar(int passos);
void manual_clicar(int x,int y,int largura,int altura);
void manual_desenhar(int x,int y,int largura,int altura);
#endif
