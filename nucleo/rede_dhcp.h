#ifndef FURYA_REDE_DHCP_H
#define FURYA_REDE_DHCP_H
#include <stdint.h>
typedef struct {unsigned tipo,mascara,lease,t1_visto;uint32_t segundos,t1;} rede_dhcp_plano;
static inline uint32_t rede_dhcp_be32(const uint8_t *p){
    return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3];
}
/* Recorte SLIRP: opções TLV após cookie, /24, gateway/servidor fixos.
 * PAD/END e desconhecidas limitadas; sem option overload nem concatenação
 * das opções reconhecidas. Plano local só publicado após END válido. */
static inline int rede_dhcp_opcoes(const uint8_t *d,unsigned n,uint32_t servidor,rede_dhcp_plano *out){
    if(!d||!out||n<1u||n>1232u)return 0;
    rede_dhcp_plano r={0};unsigned visto=0;
    for(unsigned i=0;i<n;){
        unsigned op=d[i++];if(op==0)continue;
        if(op==255){
            if((visto&3u)!=3u)return 0;
            *out=r;return 1;
        }
        if(i>=n)return 0;
        unsigned tam=d[i++];if(tam>n-i)return 0;
        unsigned bit=0;
        switch(op){
        case 53:
            bit=1u;if(tam!=1u||(d[i]!=2u&&d[i]!=5u&&d[i]!=6u))return 0;
            r.tipo=d[i];break;
        case 54:
            bit=2u;if(tam!=4u||rede_dhcp_be32(d+i)!=servidor)return 0;break;
        case 1:
            bit=4u;if(tam!=4u||rede_dhcp_be32(d+i)!=0xffffff00u)return 0;
            r.mascara=1u;break;
        case 3:
            bit=8u;if(tam<4u||tam%4u||rede_dhcp_be32(d+i)!=servidor)return 0;break;
        case 51:
            bit=16u;if(tam!=4u)return 0;r.lease=1u;r.segundos=rede_dhcp_be32(d+i);break;
        case 58:
            bit=32u;if(tam!=4u)return 0;r.t1_visto=1u;r.t1=rede_dhcp_be32(d+i);break;
        case 52:return 0; /* overload não implementado */
        default:break;
        }
        if(bit&visto)return 0;
        visto|=bit;i+=tam;
    }
    return 0;
}
#endif
