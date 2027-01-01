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
int dns_resposta_ttl(const uint8_t *dados,unsigned n,uint16_t id,const char *nome,uint8_t ip[4],uint32_t *ttl);
#define DNS_CACHE_MAX 8u
typedef struct {bool usado;char nome[DNS_NOME_MAX];uint8_t ip[4];uint32_t expira;} dns_cache_entrada;
typedef struct {dns_cache_entrada entradas[DNS_CACHE_MAX];unsigned proxima;} dns_cache;
void dns_cache_limpar(dns_cache *cache);
bool dns_cache_ler(dns_cache *cache,const char *nome,uint32_t agora,uint8_t ip[4]);
void dns_cache_gravar(dns_cache *cache,const char *nome,const uint8_t ip[4],uint32_t agora,uint32_t duracao);
unsigned dns_cache_total(dns_cache *cache,uint32_t agora);
#endif
