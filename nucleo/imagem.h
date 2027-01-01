#ifndef IMAGEM_H
#define IMAGEM_H
#include "comum.h"
#define IMAGEM_MAX_LARGURA 320u
#define IMAGEM_MAX_ALTURA 240u
#define IMAGEM_MAX_PIXELS (IMAGEM_MAX_LARGURA*IMAGEM_MAX_ALTURA)
#define IMAGEM_MAX_BYTES (IMAGEM_MAX_PIXELS*4u+4096u)
typedef enum {IMAGEM_NENHUMA,IMAGEM_BMP,IMAGEM_PPM} imagem_tipo;
typedef struct {unsigned largura,altura;imagem_tipo tipo;unsigned bits;} imagem_info;
bool imagem_extensao(const char *nome);
bool imagem_decodificar(const uint8_t *dados,unsigned n,uint32_t *pixels,unsigned capacidade,imagem_info *info);
/* Interpolação RGB de peso 0..256. Não altera a imagem original. */
static inline uint32_t imagem_mistura(uint32_t a,uint32_t b,unsigned peso){
    if(peso>256u)peso=256u;
    unsigned inv=256u-peso;const uint32_t rb=0x00ff00ffu,g=0x0000ff00u;
    return ((((a&rb)*inv+(b&rb)*peso)>>8)&rb)|((((a&g)*inv+(b&g)*peso)>>8)&g);
}
#endif
