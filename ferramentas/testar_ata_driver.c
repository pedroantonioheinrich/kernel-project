/* Executa o driver real com portas em memória: nenhuma instrução de I/O host. */
#include "disco.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
enum modo { NORMAL, ERRO_SELECAO, ERRO_DRQ, ERRO_FIM, DF_FIM, DRQ_PRESO, AUSENTE_FIM };
static enum modo modo;
static unsigned toques, palavras, comandos, ticks;
static uint8_t op, drive, setor[3], contagem;
static char serial[512];static unsigned pos;
static void reiniciar(enum modo m){
    modo=m;toques=palavras=comandos=ticks=0;op=drive=contagem=0;
    memset(setor,0,sizeof setor);pos=0;serial[0]=0;
}
void serial_char(char c){assert(pos+1<sizeof serial);serial[pos++]=c;serial[pos]=0;}
void serial_texto(const char *s){while(*s)serial_char(*s++);}
void serial_numero(uint32_t n){char b[16];snprintf(b,sizeof b,"%u",n);serial_texto(b);}
uint32_t relogio_pulsos(void){return ticks++;}
uint8_t ata_inb(uint16_t p){
    toques++;
    if(p==0x3f6)return 0x40;
    if(p==0x1f1)return 4;
    assert(p==0x1f7);
    if(!op)return modo==ERRO_SELECAO?0x41:0x40;
    if(palavras<256)return modo==ERRO_DRQ?0x41:0x48;
    if(modo==ERRO_FIM)return 0x41;
    if(modo==DF_FIM)return 0x60;
    if(modo==DRQ_PRESO)return 0x48;
    if(modo==AUSENTE_FIM)return 0xff;
    return 0x40;
}
void ata_outb(uint16_t p,uint8_t v){
    toques++;
    if(p==0x3f6){assert(v==2);return;}
    if(p==0x1f6){drive=v;return;}
    if(p==0x1f2){contagem=v;return;}
    if(p>=0x1f3&&p<=0x1f5){setor[p-0x1f3]=v;return;}
    assert(p==0x1f7&&v==0x20);op=v;comandos++;
}
uint16_t ata_inw(uint16_t p){
    assert(p==0x1f0&&palavras<256&&op==0x20);toques++;
    return (uint16_t)(0x8000|palavras++);
}
void ata_outw(uint16_t p,uint16_t v){(void)p;(void)v;assert(0);}
int main(void){
    uint8_t dados[514];memset(dados,0xa5,sizeof dados);
    reiniciar(NORMAL);
    assert(disco_ler(0x1234,dados+1)&&comandos==1&&palavras==256&&contagem==1&&drive==0xe0);
    assert(setor[0]==0x34&&setor[1]==0x12&&setor[2]==0);
    assert(dados[0]==0xa5&&dados[513]==0xa5);
    for(unsigned i=0;i<256;i++){assert(dados[1+i*2]==i);assert(dados[2+i*2]==0x80);}
    reiniciar(NORMAL);
    assert(disco_ler_importacao(0x2345678,dados+1)&&drive==0xf2&&setor[0]==0x78&&setor[1]==0x56&&setor[2]==0x34);
    for(enum modo m=ERRO_SELECAO;m<=AUSENTE_FIM;m++){
        reiniciar(m);memset(dados,0xa5,sizeof dados);
        assert(!disco_ler(0x1234,dados+1));
        for(unsigned i=0;i<sizeof dados;i++)assert(dados[i]==0xa5);
        if(m==ERRO_SELECAO){assert(!comandos&&!palavras&&strstr(serial,"fase=seleção"));}
        else if(m==ERRO_DRQ){assert(comandos==1&&!palavras&&strstr(serial,"fase=DRQ"));}
        else {assert(comandos==1&&palavras==256&&strstr(serial,"fase=fim leitura"));}
        if(m==DRQ_PRESO)assert(strstr(serial,"prazo PIT"));
    }
    reiniciar(NORMAL);
    assert(!disco_ler(32768,dados+1)&&!disco_ler_importacao(0x10000000,dados+1));
    assert(!disco_ler(0,NULL)&&!disco_gravar(0,NULL)&&!toques);
    puts("OK ATA driver real: mestre/escravo, 6 falhas antes/depois de DRQ, destino e sentinelas intactos, LBA e ponteiro validados.");
}
