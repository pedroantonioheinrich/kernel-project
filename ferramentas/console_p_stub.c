/* Testes host da VM que não usam entrada: nenhum teclado real é consultado. */
#include "console_usuario.h"
int32_t console_usuario_abrir(unsigned tipo,uint32_t dono){(void)tipo;(void)dono;return -16;}
int32_t console_usuario_ler(unsigned tipo,uint32_t dono,char *buf,unsigned cap){(void)tipo;(void)dono;(void)buf;(void)cap;return -11;}
bool console_usuario_liberar(unsigned tipo,uint32_t dono){(void)tipo;(void)dono;return false;}

/* Relógio determinístico do teste hospedado. Não consulta o relógio do host. */
uint32_t p_tempo_pulsos(void){static uint32_t pulso;return pulso++;}

int32_t p_http_iniciar(uint32_t pid,const char *url){(void)pid;(void)url;return -100;}
int32_t p_http_atualizar(uint32_t pid,char *saida,unsigned cap,bool trecho,bool *parcial){(void)pid;(void)saida;(void)cap;(void)trecho;(void)parcial;return -100;}
void p_http_cancelar(uint32_t pid){(void)pid;}

bool p_data_hora(char saida[20]){memcpy(saida,"2027-01-01 12:00:00",20);return true;}

#ifndef P_IPC_TEST_REAL
#include "p_interno.h"
void p_ipc_preparar(p_processo *p,unsigned i){(void)p;(void)i;}
void p_ipc_cancelar(p_processo *p){(void)p;}
int32_t p_ipc_publicar(p_processo *p,const char *nome,unsigned n){(void)p;(void)nome;(void)n;return -13;}
int32_t p_ipc_localizar(p_processo *p,const char *nome,unsigned n){(void)p;(void)nome;(void)n;return -13;}
int32_t p_ipc_enviar(p_processo *p,uint32_t destino,const void *dados,unsigned n){(void)p;(void)destino;(void)dados;(void)n;return -13;}
int32_t p_ipc_receber(p_processo *p,void *dados,unsigned cap,uint32_t *origem){(void)p;(void)dados;(void)cap;(void)origem;return -13;}
int32_t p_ipc_fechar(p_processo *p){(void)p;return -13;}
#endif

/* Host de teste não possui superfície de guest. */
int32_t p_grafico_abrir(uint32_t pid){(void)pid;return -100;}
int32_t p_grafico_retangulo(uint32_t pid,int32_t x,int32_t y,int32_t l,int32_t a,int32_t cor){(void)pid;(void)x;(void)y;(void)l;(void)a;(void)cor;return -100;}
int32_t p_grafico_texto(uint32_t pid,int32_t x,int32_t y,int32_t cor,const char *texto){(void)pid;(void)x;(void)y;(void)cor;(void)texto;return -100;}
int32_t p_grafico_apresentar(uint32_t pid){(void)pid;return -100;}
int32_t p_grafico_tecla(uint32_t pid){(void)pid;return -100;}
int32_t p_grafico_fechar(uint32_t pid){(void)pid;return -100;}

int32_t p_grafico_linha(uint32_t pid,int32_t x,int32_t y,int32_t fx,int32_t fy,int32_t cor){(void)pid;(void)x;(void)y;(void)fx;(void)fy;(void)cor;return -100;}
int32_t p_grafico_circulo(uint32_t pid,int32_t x,int32_t y,int32_t r,int32_t cor){(void)pid;(void)x;(void)y;(void)r;(void)cor;return -100;}
int32_t p_grafico_clique(uint32_t pid){(void)pid;return -100;}
int32_t p_grafico_ponteiro(uint32_t pid){(void)pid;return -100;}
bool p_grafico_ativo(uint32_t pid){(void)pid;return false;}
