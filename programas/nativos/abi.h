#ifndef ABI_USUARIO_H
#define ABI_USUARIO_H
#include <stdint.h>
static inline int32_t sistema_chamada3(uint32_t n,uint32_t a,uint32_t b,uint32_t c){
    int32_t retorno;
    __asm__ volatile("int $0x80":"=a"(retorno):"0"(n),"b"(a),"c"(b),"d"(c):"memory","cc");
    return retorno;
}
static inline int32_t sistema_chamada(uint32_t n,uint32_t a,uint32_t b){return sistema_chamada3(n,a,b,0);}
static inline int32_t sistema_ler_arquivo(const char *nome,char *buf,uint32_t n){return sistema_chamada3(5,(uint32_t)(uintptr_t)nome,(uint32_t)(uintptr_t)buf,n);}
static inline int32_t sistema_gravar_arquivo(const char *nome,const char *buf,uint32_t n){return sistema_chamada3(6,(uint32_t)(uintptr_t)nome,(uint32_t)(uintptr_t)buf,n);}
static inline int32_t sistema_escrever(const char *texto,uint32_t n){return sistema_chamada(1,(uint32_t)(uintptr_t)texto,n);}
static inline uint32_t sistema_pid(void){return (uint32_t)sistema_chamada(3,0,0);}
static inline uint32_t sistema_tempo(void){return (uint32_t)sistema_chamada(4,0,0);}
static inline void sistema_ceder(void){(void)sistema_chamada(2,0,0);}
enum {GRAF_CIMA=256,GRAF_BAIXO,GRAF_ESQ,GRAF_DIR,GRAF_ESC=265};
static inline int32_t grafico_abrir(void){return sistema_chamada(7,0,0);}
static inline uint32_t grafico_pos(unsigned x,unsigned y){return (x&65535u)|((y&65535u)<<16);}
static inline int32_t grafico_retangulo(unsigned x,unsigned y,unsigned l,unsigned a,uint32_t cor){return sistema_chamada3(8,grafico_pos(x,y),grafico_pos(l,a),cor);}
static inline int32_t grafico_apresentar(void){return sistema_chamada(9,0,0);}
static inline int32_t grafico_tecla(void){return sistema_chamada(10,0,0);}
static inline int32_t grafico_texto(unsigned x,unsigned y,uint32_t cor,const char *s,uint32_t n){
    uint32_t req[4]={grafico_pos(x,y),cor,(uint32_t)(uintptr_t)s,n};
    return sistema_chamada(11,(uint32_t)(uintptr_t)req,0);
}
#define grafico_texto_literal(x,y,c,s) grafico_texto((x),(y),(c),(s),sizeof(s)-1)
static inline void sistema_dormir(uint32_t pulsos){(void)sistema_chamada(12,pulsos,0);}
static inline int32_t sistema_alocar_paginas(uint32_t n){return sistema_chamada(13,n,0);}
static inline int32_t sistema_liberar_paginas(uint32_t e,uint32_t n){return sistema_chamada(14,e,n);}
static inline int32_t socket_abrir(void){return sistema_chamada(15,0,0);}
static inline int32_t socket_estado(int32_t d){return sistema_chamada(16,(uint32_t)d,0);}
static inline int32_t socket_enviar(int32_t d,const void *buf,uint32_t n){return sistema_chamada3(17,(uint32_t)d,(uint32_t)(uintptr_t)buf,n);}
static inline int32_t socket_ler(int32_t d,void *buf,uint32_t n){return sistema_chamada3(18,(uint32_t)d,(uint32_t)(uintptr_t)buf,n);}
static inline int32_t socket_fechar(int32_t d){return sistema_chamada(19,(uint32_t)d,0);}
static inline __attribute__((noreturn)) void sistema_sair(int32_t codigo){
    (void)sistema_chamada(0,(uint32_t)codigo,0);
    for(;;)__asm__ volatile("ud2");
}
#endif
