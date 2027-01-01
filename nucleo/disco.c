#include "disco.h"
// ATA PIO: mestre BRFS; escravo opcional BRIM/FAT16 somente leitura.
#define ATA 0x1f0
#define STATUS (ATA+7)
static bool aguardar(bool dados){
    for(uint32_t i=0;i<2000000;i++){
        uint8_t s=porta_ler(STATUS);
        if(s==0||s==0xff)return false;
        if(s&0x80)continue;
        if(s&0x21)return false;
        if(!dados||(s&8))return true;
    }return false;
}
static void pausa(void){for(int i=0;i<4;i++)(void)porta_ler(0x3f6);}
static bool comando(uint32_t setor,uint8_t op,bool escravo){
    if(setor>=(escravo?0x10000000u:32768u))return false;
    porta_escrever(0x3f6,2); // nIEN: polling; IRQ de disco desativada.
    porta_escrever(ATA+6,0xe0|(escravo?0x10:0)|((setor>>24)&15));pausa();
    if(!aguardar(false))return false;
    porta_escrever(ATA+2,1);
    porta_escrever(ATA+3,(uint8_t)setor);
    porta_escrever(ATA+4,(uint8_t)(setor>>8));
    porta_escrever(ATA+5,(uint8_t)(setor>>16));
    porta_escrever(STATUS,op);pausa();return aguardar(true);
}
static uint32_t capacidade(bool escravo){
    // ATA IDENTIFY: palavras 60/61, LBA28. Não grava setores.
    porta_escrever(0x3f6,2);porta_escrever(ATA+6,escravo?0xb0:0xa0);pausa();
    porta_escrever(ATA+2,0);porta_escrever(ATA+3,0);porta_escrever(ATA+4,0);porta_escrever(ATA+5,0);
    porta_escrever(STATUS,0xec);pausa();if(!aguardar(true))return 0;
    uint32_t capacidade=0;
    for(unsigned i=0;i<256;i++){
        uint16_t v;__asm__ volatile("inw %1,%0":"=a"(v):"Nd"((uint16_t)ATA));
        if(i==60)capacidade=v;else if(i==61)capacidade|=(uint32_t)v<<16;
    }pausa();return aguardar(false)?capacidade:0;
}
uint32_t disco_capacidade(void){return capacidade(false);}
uint32_t disco_capacidade_importacao(void){return capacidade(true);}
static bool ler(uint32_t setor,void *dados,bool escravo){
    if(!comando(setor,0x20,escravo))return false;
    uint8_t *d=dados;for(int i=0;i<256;i++){uint16_t v;__asm__ volatile("inw %1,%0":"=a"(v):"Nd"((uint16_t)ATA));d[2*i]=(uint8_t)v;d[2*i+1]=(uint8_t)(v>>8);}
    pausa();return aguardar(false);
}
bool disco_ler(uint32_t setor,void *dados){return ler(setor,dados,false);}
bool disco_ler_importacao(uint32_t setor,void *dados){return ler(setor,dados,true);}
bool disco_gravar(uint32_t setor,const void *dados){
    if(!comando(setor,0x30,false))return false;
    const uint8_t *d=dados;for(int i=0;i<256;i++){uint16_t v=d[2*i]|((uint16_t)d[2*i+1]<<8);__asm__ volatile("outw %0,%1"::"a"(v),"Nd"((uint16_t)ATA));}
    pausa();return aguardar(false);
}
bool disco_sincronizar(void){porta_escrever(ATA+6,0xe0);pausa();porta_escrever(STATUS,0xe7);pausa();return aguardar(false);}
