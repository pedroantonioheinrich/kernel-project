#ifndef FURYA_REDE_IPV4_H
#define FURYA_REDE_IPV4_H
#include <stdint.h>
typedef struct {unsigned cabecalho,total;} rede_ipv4_plano;
/* Todo acesso ao cabeçalho e seu checksum precede a publicação.
   O perfil não remonta fragmentos; DF é permitido. Ethernet pode conter padding. */
static inline int rede_ipv4_validar(const uint8_t *h,unsigned n,rede_ipv4_plano *p){
    if(!h||!p||n<20)return 0;
    unsigned ihl=(h[0]&15u)*4u,total=((unsigned)h[2]<<8)|h[3];
    unsigned frag=((unsigned)h[6]<<8)|h[7];
    if((h[0]>>4)!=4||ihl<20||ihl>n||total<ihl||total>n||!h[8]||(frag&0xbfffu))return 0;
    uint32_t soma=0;
    for(unsigned i=0;i<ihl;i+=2)soma+=((uint32_t)h[i]<<8)|h[i+1];
    while(soma>>16)soma=(soma&0xffffu)+(soma>>16);
    if(soma!=0xffffu)return 0;
    *p=(rede_ipv4_plano){ihl,total};
    return 1;
}
#endif
