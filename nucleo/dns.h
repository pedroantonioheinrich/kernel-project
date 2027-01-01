#ifndef FURYA_DNS_H
#define FURYA_DNS_H
#include "comum.h"
#define DNS_NOME_MAX 128u
#define DNS_PACOTE_MAX 512u
bool dns_nome_valido(const char *nome);
bool dns_ipv4_publico(const uint8_t ip[4]);
bool dns_ipv4_literal(const char *s,uint8_t ip[4]);
unsigned dns_pedido(const char *nome,uint16_t id,uint8_t *saida,unsigned cap);
/* 0 sucesso, -2 sem A público, -22 inválido, -11 truncado (sem TCP DNS). */
int dns_resposta(const uint8_t *dados,unsigned n,uint16_t id,const char *nome,uint8_t ip[4]);
#endif
