#ifndef FURYA_REDE_UDP_H
#define FURYA_REDE_UDP_H
#include <stdint.h>
typedef struct {uint16_t origem,destino;unsigned dados;} rede_udp_plano;
static inline uint32_t rede_udp_soma(const uint8_t *p,unsigned n){
    uint32_t s=0;
    while(n>=2){s+=((uint32_t)p[0]<<8)|p[1];p+=2;n-=2;}
    if(n)s+=(uint32_t)p[0]<<8;
    return s;
}
/* Caller garante pseudoendereços de 4 bytes e extensão UDP legível <=65535. */
static inline uint16_t rede_udp_checksum(const uint8_t *a,const uint8_t *b,const uint8_t *u,unsigned n){
    uint32_t s=rede_udp_soma(a,4)+rede_udp_soma(b,4)+17u+n+rede_udp_soma(u,n);
    while(s>>16)s=(s&0xffffu)+(s>>16);
    return (uint16_t)~s;
}
/* IPv4/Ethernet sem fragmentação: comprimento UDP igual ao payload IPv4,
 * checksum 0 permitido (sem checksum), 0xffff representa soma calculada zero.
 * Não publica portas/tamanho em erro. */
static inline int rede_udp_validar(const uint8_t *a,const uint8_t *b,const uint8_t *u,unsigned n,rede_udp_plano *p){
    if(!a||!b||!u||!p||n<8u||n>1480u)return 0;
    if((((unsigned)u[4]<<8)|u[5])!=n)return 0;
    if((u[6]||u[7])&&rede_udp_checksum(a,b,u,n))return 0;
    *p=(rede_udp_plano){(uint16_t)(((unsigned)u[0]<<8)|u[1]),(uint16_t)(((unsigned)u[2]<<8)|u[3]),n-8u};
    return 1;
}
#endif
