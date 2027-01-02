/* Executa o driver real com portas em memória: nenhuma instrução de I/O host. */
#include "disco.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
enum modo { NORMAL, ERRO_SELECAO, ERRO_DRQ, ERRO_FIM, DF_FIM, DRQ_PRESO, AUSENTE_FIM };
static enum modo modo;
static unsigned toques, palavras, comandos, ticks, identifica;
static uint16_t id_tipo,id_recursos,id_tamanho;
static uint32_t id_cap;
extern void ata_reset_teste(void);
static uint8_t op, drive, setor[3], contagem;
static char serial[512];static unsigned pos;
static void reiniciar(enum modo m){
    ata_reset_teste();modo=m;toques=palavras=comandos=ticks=identifica=0;op=drive=contagem=0;
    id_tipo=0x0040;id_recursos=0x0200;id_tamanho=0;id_cap=0x10000000u;
    memset(setor,0,sizeof setor);pos=0;serial[0]=0;
}
void serial_char(char c){assert(pos+1<sizeof serial);serial[pos++]=c;serial[pos]=0;}
void serial_texto(const char *s){while(*s)serial_char(*s++);}
void serial_linha(const char *s){serial_texto(s);serial_char(10);}
void serial_numero(uint32_t n){char b[16];snprintf(b,sizeof b,"%u",n);serial_texto(b);}
uint32_t relogio_pulsos(void){return ticks++;}
uint8_t ata_inb(uint16_t p){
    toques++;
    if(p==0x3f6)return 0x40;
    if(p==0x1f1)return 4;
    assert(p==0x1f7);
    if(!op)return identifica&&modo==ERRO_SELECAO?0x41:0x40;
    if(op==0xec)return palavras<256?0x48:0x40;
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
    if(p==0x1f6){drive=v;op=0;palavras=0;return;}
    if(p==0x1f2){contagem=v;return;}
    if(p>=0x1f3&&p<=0x1f5){setor[p-0x1f3]=v;return;}
    assert(p==0x1f7&&(v==0x20||v==0xec));op=v;palavras=0;if(v==0xec)identifica++;else comandos++;
}
uint16_t ata_inw(uint16_t p){
    assert(p==0x1f0&&palavras<256&&(op==0x20||op==0xec));toques++;
    unsigned i=palavras++;
    if(op==0x20)return (uint16_t)(0x8000|i);
    if(i==0)return id_tipo;
    if(i==49)return id_recursos;
    if(i==60)return (uint16_t)id_cap;
    if(i==61)return (uint16_t)(id_cap>>16);
    if(i==106)return id_tamanho;
    return 0;
}
void ata_outw(uint16_t p,uint16_t v){(void)p;(void)v;assert(0);}
int main(void){
    uint8_t dados[514];memset(dados,0xa5,sizeof dados);
    reiniciar(NORMAL);
    assert(disco_ler(0x1234,dados+1)&&comandos==1&&palavras==256&&contagem==1&&drive==0xe0&&identifica==1);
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
    id_tamanho=0x5000; /* 4Kn: word106 válido, setor lógico longo */
    assert(!disco_ler(0,dados+1)&&!disco_gravar(0,dados+1)&&!disco_sincronizar());
    assert(identifica==1&&!comandos&&strstr(serial,"IDENTIFY incompatível"));
    reiniciar(NORMAL);id_recursos=0;
    assert(!disco_ler(0,dados+1)&&identifica==1&&!comandos);
    reiniciar(NORMAL);id_tipo=0x8000;
    assert(!disco_ler(0,dados+1)&&identifica==1&&!comandos);
    reiniciar(NORMAL);id_cap=0;
    assert(!disco_ler(0,dados+1)&&identifica==1&&!comandos);
    reiniciar(NORMAL);id_cap=2048;id_tamanho=0x6003; /* 512e lógico512 */
    assert(disco_capacidade()==2048&&identifica==1);
    assert(!disco_ler(2048,dados+1)&&!comandos);
    assert(disco_ler(2047,dados+1)&&identifica==1&&comandos==1);
    reiniciar(NORMAL);id_cap=0xffffffffu;
    assert(disco_capacidade_importacao()==0x10000000u&&identifica==1);
    reiniciar(NORMAL);
    assert(!disco_ler(32768,dados+1)&&!disco_ler_importacao(0x10000000,dados+1));
    assert(!disco_ler(0,NULL)&&!disco_gravar(0,NULL)&&!toques);
    puts("OK ATA driver real: mestre/escravo, 6 falhas antes/depois de DRQ, destino e sentinelas intactos, LBA e ponteiro validados; IDENTIFY LBA28/512e, 4Kn/ATAPI/sem LBA/zero recusados.");
}
