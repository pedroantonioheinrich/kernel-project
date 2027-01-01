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
#endif
