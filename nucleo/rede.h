#ifndef REDE_H
#define REDE_H
#include "comum.h"
void rede_iniciar(void);
void rede_atualizar(void);
void rede_status(void);
bool rede_pronta(void);
typedef struct {
    bool placa,dhcp,dns,ocupada;
    uint8_t ipv4[4],dns_ipv4[4];
    char nome_dns[128];
    uint32_t tx,rx,erros,ignorados,lease,dns_cache_total,dns_cache_acertos;
} rede_info;
void rede_informacoes(rede_info *saida);
void rede_ping(const char *destino);
void rede_dns(const char *nome);
void rede_dhcp(void);
void rede_dhcp_renovar(void);
void rede_udp(void);
void rede_baixar(const char *nome);
void rede_http(const char *rota);
void rede_tcp(void);
int32_t rede_socket_abrir(unsigned dono);
int32_t rede_socket_abrir_direto(unsigned dono,const char *nome);
int32_t rede_socket_estado(unsigned dono,uint32_t descritor);
int32_t rede_socket_enviar(unsigned dono,uint32_t descritor,const uint8_t *dados,unsigned n);
int32_t rede_socket_ler(unsigned dono,uint32_t descritor,uint8_t *dados,unsigned n);
int32_t rede_socket_fechar(unsigned dono,uint32_t descritor);
void rede_socket_liberar(unsigned dono);
#endif
