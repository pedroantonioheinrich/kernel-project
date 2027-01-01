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
