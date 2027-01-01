#include "pci.h"
#include "brsh.h"
static inline void out32(uint16_t p,uint32_t v){__asm__ volatile("outl %0,%1"::"a"(v),"Nd"(p):"memory");}
static inline uint32_t in32(uint16_t p){uint32_t v;__asm__ volatile("inl %1,%0":"=a"(v):"Nd"(p):"memory");return v;}
static inline uint16_t in16(uint16_t p){uint16_t v;__asm__ volatile("inw %1,%0":"=a"(v):"Nd"(p):"memory");return v;}
static inline void out16(uint16_t p,uint16_t v){__asm__ volatile("outw %0,%1"::"a"(v),"Nd"(p):"memory");}
static uint32_t endereco(const pci_dispositivo *p,unsigned reg){return 0x80000000u|((uint32_t)p->barramento<<16)|((uint32_t)p->dispositivo<<11)|((uint32_t)p->funcao<<8)|(reg&0xfcu);}
uint32_t pci_ler32(const pci_dispositivo *p,unsigned reg){
    if(!p||p->dispositivo>=32||p->funcao>=8||reg>252||reg%4)return 0xffffffffu;
    uint32_t f=suspender_interrupcoes();out32(0xcf8,endereco(p,reg));uint32_t v=in32(0xcfc);restaurar_interrupcoes(f);return v;
}
bool pci_ativar(const pci_dispositivo *p,uint16_t flags){
    if(!p||p->dispositivo>=32||p->funcao>=8||(flags&~7u)||((pci_ler32(p,0)&0xffffu)==0xffffu))return false;
    uint32_t f=suspender_interrupcoes();out32(0xcf8,endereco(p,4));
    uint16_t v=in16(0xcfc);out16(0xcfc,v|flags);uint16_t novo=in16(0xcfc);restaurar_interrupcoes(f);return (novo&flags)==flags;
}
static bool examinar(unsigned d,unsigned f,pci_dispositivo *p){
    *p=(pci_dispositivo){0,(uint8_t)d,(uint8_t)f,0,0};uint32_t id=pci_ler32(p,0);
    if((id&0xffffu)==0xffffu)return false;
    p->fabricante=(uint16_t)id;p->produto=(uint16_t)(id>>16);return true;
}
bool pci_buscar(uint16_t fabricante,uint16_t produto,pci_dispositivo *p){
    if(!p)return false;
    for(unsigned d=0;d<32;d++)for(unsigned f=0;f<8;f++){
        pci_dispositivo a;if(!examinar(d,f,&a)){if(!f)break;continue;}
        if(a.fabricante==fabricante&&a.produto==produto){*p=a;return true;}
        if(!f&&!(pci_ler32(&a,0x0c)&0x00800000u))break;
    }
    return false;
}
static void hex16(uint16_t v){char b[5];const char *h="0123456789ABCDEF";for(unsigned i=0;i<4;i++)b[i]=h[(v>>(12-4*i))&15];b[4]=0;brsh_escrever(b);}
void pci_listar(void){
    brsh_linha("PCI: barramento primário (bus 0)");
    for(unsigned d=0;d<32;d++)for(unsigned f=0;f<8;f++){
        pci_dispositivo a;if(!examinar(d,f,&a)){if(!f)break;continue;}
        brsh_escrever("0:");brsh_numero(d);brsh_escrever(".");brsh_numero(f);brsh_escrever(" | ");
        hex16(a.fabricante);brsh_escrever(":");hex16(a.produto);brsh_escrever(" | classe ");hex16((uint16_t)(pci_ler32(&a,8)>>16));brsh_linha("");
        if(!f&&!(pci_ler32(&a,0x0c)&0x00800000u))break;
    }
}
