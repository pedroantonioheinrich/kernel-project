#ifndef TCP_HTTP_H
#define TCP_HTTP_H
#include "comum.h"
bool tcp_http_iniciar(const uint8_t *local,const uint8_t *servidor,unsigned rota);
bool tcp_http_ativo(void);
void tcp_http_cancelar(void);
void tcp_http_receber(const uint8_t *segmento,unsigned n);
void tcp_http_atualizar(void);
void tcp_http_status(void);
bool tcp_socket_iniciar(const uint8_t *local,const uint8_t *servidor);
bool tcp_socket_iniciar_porta(const uint8_t *local,const uint8_t *servidor,uint16_t porta);
int32_t tcp_socket_estado(void);
int32_t tcp_socket_enviar(const uint8_t *dados,unsigned n);
int32_t tcp_socket_ler(uint8_t *dados,unsigned n);
// Envia segmento TCP já construído à única máquina do laboratório.
bool rede_tcp_enviar(const uint8_t *segmento,unsigned n);
#endif
