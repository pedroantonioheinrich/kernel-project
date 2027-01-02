#include "disco.h"
#include "arquitetura.h"
#include "ata_estado.h"
// ATA PIO: mestre BRFS; escravo opcional BRIM/FAT16 somente leitura.
#define ATA 0x1f0
#define STATUS (ATA+7)
// 10 s pelo PIT quando IRQ ativa; limite independente para boot/syscalls IF=0.
static const char *fase;
static uint32_t lba;
static uint8_t operacao;
static bool escravo_ativo;
static bool falha_ata(uint8_t status,const char *motivo){
    serial_texto("ATA PIO: ");serial_texto(motivo);
    serial_texto(" fase=");serial_texto(fase);
    serial_texto(" op=");serial_numero(operacao);
    serial_texto(" lba=");serial_numero(lba);
    serial_texto(" drive=");serial_numero(escravo_ativo);
    serial_texto(" status=");serial_numero(status);
    if(!(status&0x80)&&(status&1)){serial_texto(" erro=");serial_numero(porta_ler(ATA+1));}
    serial_char('\n');return false;
}
static bool aguardar(bool dados,const char *etapa){
    fase=etapa;
    uint32_t inicio=relogio_pulsos();uint8_t status=0;
    for(uint32_t i=0;i<20000000u;i++){
        status=porta_ler(STATUS);
        ata_resultado r=ata_estado(status,dados);
        if(r==ATA_PRONTO)return true;
        if(r==ATA_AUSENTE)return falha_ata(status,"ausente");
        if(r==ATA_ERRO)return falha_ata(status,"erro");
        if(!(i&255u)&&ata_prazo(relogio_pulsos(),inicio,10u*FREQUENCIA_RELOGIO))
            return falha_ata(status,"prazo PIT");
    }
    return falha_ata(status,"limite polling");
}
static void pausa(void){for(int i=0;i<4;i++)(void)porta_ler(0x3f6);}
static bool comando(uint32_t setor,uint8_t op,bool escravo){
    if(setor>=(escravo?0x10000000u:32768u))return false;
    lba=setor;operacao=op;escravo_ativo=escravo;
    porta_escrever(0x3f6,2); // nIEN: polling; IRQ de disco desativada.
    porta_escrever(ATA+6,0xe0|(escravo?0x10:0)|((setor>>24)&15));pausa();
    if(!aguardar(false,"seleção"))return false;
    porta_escrever(ATA+2,1);
    porta_escrever(ATA+3,(uint8_t)setor);
    porta_escrever(ATA+4,(uint8_t)(setor>>8));
    porta_escrever(ATA+5,(uint8_t)(setor>>16));
    porta_escrever(STATUS,op);pausa();return aguardar(true,"DRQ");
}
static uint32_t capacidade(bool escravo){
    // ATA IDENTIFY: palavras 60/61, LBA28. Não grava setores.
    lba=0;operacao=0xec;escravo_ativo=escravo;
    porta_escrever(0x3f6,2);porta_escrever(ATA+6,escravo?0xb0:0xa0);pausa();
    if(!aguardar(false,"seleção IDENTIFY"))return 0;
    porta_escrever(ATA+2,0);porta_escrever(ATA+3,0);porta_escrever(ATA+4,0);porta_escrever(ATA+5,0);
    porta_escrever(STATUS,0xec);pausa();if(!aguardar(true,"DRQ IDENTIFY"))return 0;
    uint32_t capacidade=0;
    for(unsigned i=0;i<256;i++){
        uint16_t v;__asm__ volatile("inw %1,%0":"=a"(v):"Nd"((uint16_t)ATA));
        if(i==60)capacidade=v;else if(i==61)capacidade|=(uint32_t)v<<16;
    }pausa();return aguardar(false,"fim IDENTIFY")?capacidade:0;
}
uint32_t disco_capacidade(void){return capacidade(false);}
uint32_t disco_capacidade_importacao(void){return capacidade(true);}
static bool ler(uint32_t setor,void *dados,bool escravo){
    if(!comando(setor,0x20,escravo))return false;
    uint8_t *d=dados;for(int i=0;i<256;i++){uint16_t v;__asm__ volatile("inw %1,%0":"=a"(v):"Nd"((uint16_t)ATA));d[2*i]=(uint8_t)v;d[2*i+1]=(uint8_t)(v>>8);}
    pausa();return aguardar(false,"fim leitura");
}
bool disco_ler(uint32_t setor,void *dados){return ler(setor,dados,false);}
bool disco_ler_importacao(uint32_t setor,void *dados){return ler(setor,dados,true);}
bool disco_gravar(uint32_t setor,const void *dados){
    if(!comando(setor,0x30,false))return false;
    const uint8_t *d=dados;for(int i=0;i<256;i++){uint16_t v=d[2*i]|((uint16_t)d[2*i+1]<<8);__asm__ volatile("outw %0,%1"::"a"(v),"Nd"((uint16_t)ATA));}
    pausa();return aguardar(false,"fim escrita");
}
bool disco_sincronizar(void){
    lba=0;operacao=0xe7;escravo_ativo=false;
    porta_escrever(0x3f6,2);porta_escrever(ATA+6,0xe0);pausa();
    if(!aguardar(false,"seleção FLUSH"))return false;
    porta_escrever(STATUS,0xe7);pausa();return aguardar(false,"fim FLUSH");
}
