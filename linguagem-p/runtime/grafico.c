#include <stdint.h>
#include <string.h>
#define grafico_abrir abi_grafico_abrir
#define grafico_retangulo abi_grafico_retangulo
#define grafico_texto abi_grafico_texto
#define grafico_apresentar abi_grafico_apresentar
#define grafico_tecla abi_grafico_tecla
#define grafico_fechar abi_grafico_fechar
#define grafico_linha abi_grafico_linha
#define grafico_circulo abi_grafico_circulo
#define grafico_clique abi_grafico_clique
#define grafico_ponteiro abi_grafico_ponteiro
#include "abi.h"
#undef grafico_abrir
#undef grafico_retangulo
#undef grafico_texto
#undef grafico_apresentar
#undef grafico_tecla
#undef grafico_fechar
#undef grafico_linha
#undef grafico_circulo
#undef grafico_clique
#undef grafico_ponteiro
#include "biblioteca_padrao.h"
extern int furya_lp_em_teste(void);
static int cor_valida(int cor){return cor>=0&&cor<=0xffffff;}
static int pos_valida(int x,int y){return x>=0&&x<320&&y>=0&&y<200;}
int cor_rgb(int r,int g,int b){
    if(r<0||r>255||g<0||g>255||b<0||b>255)return -22;
    return (r<<16)|(g<<8)|b;
}
int lp_grafico_abrir(void){return furya_lp_em_teste()?-13:abi_grafico_abrir();}
int lp_grafico_fechar(void){return furya_lp_em_teste()?-13:abi_grafico_fechar();}
int lp_grafico_apresentar(void){return furya_lp_em_teste()?-13:abi_grafico_apresentar();}
int lp_grafico_tecla(void){return furya_lp_em_teste()?-13:abi_grafico_tecla();}
int lp_grafico_clique(void){return furya_lp_em_teste()?-13:abi_grafico_clique();}
int lp_grafico_ponteiro(void){return furya_lp_em_teste()?-13:abi_grafico_ponteiro();}
int lp_grafico_retangulo(int x,int y,int l,int a,int cor){
    if(furya_lp_em_teste())return -13;
    if(!pos_valida(x,y)||l<=0||a<=0||!cor_valida(cor))return -22;
    if(l>320-x)l=320-x;
    if(a>200-y)a=200-y;
    return abi_grafico_retangulo(x,y,l,a,(uint32_t)cor);
}
int lp_grafico_limpar(int cor){return lp_grafico_retangulo(0,0,320,200,cor);}
int lp_grafico_texto(int x,int y,int cor,const char *texto){
    if(furya_lp_em_teste())return -13;
    if(!pos_valida(x,y)||!cor_valida(cor)||!texto)return -22;
    size_t n=strlen(texto);if(n>64)return -22;
    if(!n)return 0;
    return abi_grafico_texto(x,y,(uint32_t)cor,texto,(uint32_t)n);
}
int lp_grafico_linha(int x,int y,int fx,int fy,int cor){
    if(furya_lp_em_teste())return -13;
    return abi_grafico_linha((unsigned)x,(unsigned)y,(unsigned)fx,(unsigned)fy,(uint32_t)cor);
}
int lp_grafico_circulo(int x,int y,int raio,int cor){
    if(furya_lp_em_teste())return -13;
    return abi_grafico_circulo((unsigned)x,(unsigned)y,(unsigned)raio,(uint32_t)cor);
}
