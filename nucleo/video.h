#ifndef VIDEO_GRAFICO_H
#define VIDEO_GRAFICO_H
#include "comum.h"
#include "multiboot.h"
#define RGB(r,g,b) (((uint32_t)(r)<<16)|((uint32_t)(g)<<8)|(uint32_t)(b))
#define LARGURA_FONTE 8
#define ALTURA_FONTE 18
bool video_iniciar(const informacao_multiboot *mb);
int video_largura(void);
int video_altura(void);
void pixel(int x,int y,uint32_t cor);
void retangulo(int x,int y,int l,int a,uint32_t cor);
void moldura(int x,int y,int l,int a,uint32_t cor);
void caractere_grafico(int x,int y,uint8_t c,uint32_t cor);
void texto_grafico(int x,int y,const char *s,uint32_t cor);
void texto_limitado(int x,int y,const char *s,uint32_t cor,int colunas);
uint8_t ler_grafema(const char **s);
uint8_t video_fonte_bits(uint8_t c,unsigned linha);
void video_imagem_rgb(int x,int y,int l,int a,const uint32_t *dados,unsigned escala);
void video_imagem_suave(int x,int y,int dl,int da,const uint32_t *dados,unsigned sl,unsigned sa);
void video_apresentar(void);
void video_cursor(int x,int y,bool visivel);
void retangulo_arredondado(int x,int y,int l,int a,int r,uint32_t cor);
void gradiente_vertical(int x,int y,int l,int a,uint32_t c1,uint32_t c2);
void circulo(int x,int y,int r,uint32_t cor);
void texto_grande(int x,int y,const char *s,uint32_t cor);
/* Estilo 0 = texto UI 15px, estilo 1 = título UI 30px. */
int ui_avanco(uint8_t c,unsigned estilo);
int ui_medida(const char *s,unsigned estilo);
void ui_texto(int x,int y,const char *s,uint32_t cor,int maximo,unsigned estilo);
#endif
