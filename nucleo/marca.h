#ifndef MARCA_H
#define MARCA_H
#include "comum.h"
/* Identidade base: prata fria, verde ácido e carvão. */
#define MARCA_PRINCIPAL 0x00eaf1ecU
#define MARCA_ACENTO 0x00b8ff36U
#define MARCA_FUNDO 0x00090e0bU
/* Emblema vetorial original do Furya OS. Coordenadas de desenho em pixels. */
void marca_furya(int x,int y,int tamanho,uint32_t principal,uint32_t acento);
void marca_fundo(int x,int y,int tamanho);
#endif
