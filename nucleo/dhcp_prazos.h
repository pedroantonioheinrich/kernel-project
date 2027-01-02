#ifndef DHCP_PRAZOS_H
#define DHCP_PRAZOS_H
#include <stdint.h>
/* PIT100Hz, prazos sempre < 2^31 para comparação modular. */
typedef struct {uint32_t expira,renova;} dhcp_prazos;
static inline int dhcp_vencido(uint32_t agora,uint32_t prazo){return (int32_t)(agora-prazo)>=0;}
static inline dhcp_prazos dhcp_agendar(uint32_t agora,uint32_t segundos,uint32_t t1){
    uint32_t janela=segundos>86400u?86400u:segundos;
    uint32_t ticks=janela*100u;
    uint32_t renovar=t1&&t1<janela?t1*100u:ticks/2u;
    return (dhcp_prazos){agora+ticks,agora+renovar};
}
static inline uint32_t dhcp_repetir(uint32_t agora,uint32_t expira){
    uint32_t p=agora+1000u;
    return dhcp_vencido(p,expira)?expira:p;
}
#endif
