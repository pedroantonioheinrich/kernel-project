#include "disco.h"
#include "arquitetura.h"
#include "ata_estado.h"
// ATA PIO: mestre BRFS; escravo opcional BRIM/FAT16 somente leitura.
#define ATA 0x1f0
#define STATUS (ATA+7)
/* As provas host substituem somente as portas, nunca a lógica do driver. */
#ifdef ATA_TESTE_HOST
extern uint8_t ata_inb(uint16_t p);
extern void ata_outb(uint16_t p,uint8_t v);
extern uint16_t ata_inw(uint16_t p);
extern void ata_outw(uint16_t p,uint16_t v);
#else
#define ata_inb porta_ler
#define ata_outb porta_escrever
static inline uint16_t ata_inw(uint16_t p){uint16_t v;__asm__ volatile("inw %1,%0":"=a"(v):"Nd"(p));return v;}
static inline void ata_outw(uint16_t p,uint16_t v){__asm__ volatile("outw %0,%1"::"a"(v),"Nd"(p));}
#endif
// 10 s pelo PIT quando IRQ ativa; limite independente para boot/syscalls IF=0.
static const char *fase;
static uint32_t lba;
static uint8_t operacao;
static bool escravo_ativo;
// Sem hotplug: somente IDENTIFY confirmado da unidade atual habilita dados.
static uint32_t setores_cap[2];
static bool consultado[2];
#ifdef ATA_TESTE_HOST
void ata_reset_teste(void){setores_cap[0]=setores_cap[1]=0;consultado[0]=consultado[1]=false;}
#endif
static uint32_t capacidade(bool escravo);
static bool falha_ata(uint8_t status,const char *motivo){
    serial_texto("ATA PIO: ");serial_texto(motivo);
    serial_texto(" fase=");serial_texto(fase);
    serial_texto(" op=");serial_numero(operacao);
    serial_texto(" lba=");serial_numero(lba);
    serial_texto(" drive=");serial_numero(escravo_ativo);
    serial_texto(" status=");serial_numero(status);
    if(!(status&0x80)&&(status&1)){serial_texto(" erro=");serial_numero(ata_inb(ATA+1));}
    serial_char('\n');return false;
}
static bool aguardar(bool dados,const char *etapa){
    fase=etapa;
    uint32_t inicio=relogio_pulsos();uint8_t status=0;
    for(uint32_t i=0;i<20000000u;i++){
        status=ata_inb(STATUS);
        ata_resultado r=ata_estado(status,dados);
        if(r==ATA_PRONTO)return true;
        if(r==ATA_AUSENTE)return falha_ata(status,"ausente");
        if(r==ATA_ERRO)return falha_ata(status,"erro");
        if(!(i&255u)&&ata_prazo(relogio_pulsos(),inicio,10u*FREQUENCIA_RELOGIO))
            return falha_ata(status,"prazo PIT");
    }
    return falha_ata(status,"limite polling");
}
static void pausa(void){for(int i=0;i<4;i++)(void)ata_inb(0x3f6);}
static bool comando(uint32_t setor,uint8_t op,bool escravo){
    if(setor>=(escravo?0x10000000u:32768u)||setor>=capacidade(escravo))return false;
    lba=setor;operacao=op;escravo_ativo=escravo;
    ata_outb(0x3f6,2); // nIEN: polling; IRQ de disco desativada.
    ata_outb(ATA+6,0xe0|(escravo?0x10:0)|((setor>>24)&15));pausa();
    if(!aguardar(false,"seleção"))return false;
    ata_outb(ATA+2,1);
    ata_outb(ATA+3,(uint8_t)setor);
    ata_outb(ATA+4,(uint8_t)(setor>>8));
    ata_outb(ATA+5,(uint8_t)(setor>>16));
    ata_outb(STATUS,op);pausa();return aguardar(true,"DRQ");
}
static uint32_t capacidade(bool escravo){
    unsigned unidade=escravo?1u:0u;
    if(consultado[unidade])return setores_cap[unidade];
    // ATA IDENTIFY: palavras 0/49/60/61/106; nenhuma transferência de dados.
    // Resultado só é publicado após fim sem erro; dispositivo ausente ou
    // incompatível permanece sem comandos de dados até reinicializar a VM.
    consultado[unidade]=true;
    lba=0;operacao=0xec;escravo_ativo=escravo;
    ata_outb(0x3f6,2);ata_outb(ATA+6,escravo?0xb0:0xa0);pausa();
    if(!aguardar(false,"seleção IDENTIFY"))return 0;
    ata_outb(ATA+2,0);ata_outb(ATA+3,0);ata_outb(ATA+4,0);ata_outb(ATA+5,0);
    ata_outb(STATUS,0xec);pausa();if(!aguardar(true,"DRQ IDENTIFY"))return 0;
    uint32_t n=0;uint16_t tipo=0,recursos=0,tamanho=0;
    for(unsigned i=0;i<256;i++){
        uint16_t v=ata_inw(ATA);
        if(i==0)tipo=v;else if(i==49)recursos=v;
        else if(i==60)n=v;else if(i==61)n|=(uint32_t)v<<16;
        else if(i==106)tamanho=v;
    }
    pausa();if(!aguardar(false,"fim IDENTIFY"))return 0;
    /* Word106 válido (bits15:14=01), bit12 sinaliza setor lógico
       maior que512. 512e é aceitável, 4Kn não. Legado sem word106
       válido usa setor lógico padrão512. Só LBA28 é suportado. */
    bool setor_grande=(tamanho&0xc000u)==0x4000u&&(tamanho&0x1000u);
    if((tipo&0x8000u)||!(recursos&0x0200u)||!n||setor_grande){
        serial_linha("ATA PIO: IDENTIFY incompatível (LBA28/setor lógico 512 exigidos).");
        return 0;
    }
    setores_cap[unidade]=n>0x10000000u?0x10000000u:n;
    return setores_cap[unidade];
}

uint32_t disco_capacidade(void){return capacidade(false);}
uint32_t disco_capacidade_importacao(void){return capacidade(true);}
static bool ler(uint32_t setor,void *dados,bool escravo){
    if(!dados||!comando(setor,0x20,escravo))return false;
    // Não publicar bytes recebidos até o dispositivo confirmar fim sem erro.
    uint8_t recebido[512];
    for(int i=0;i<256;i++){uint16_t v=ata_inw(ATA);recebido[2*i]=(uint8_t)v;recebido[2*i+1]=(uint8_t)(v>>8);}
    pausa();if(!aguardar(false,"fim leitura"))return false;
    memcpy(dados,recebido,sizeof recebido);return true;
}
bool disco_ler(uint32_t setor,void *dados){return ler(setor,dados,false);}
bool disco_ler_importacao(uint32_t setor,void *dados){return ler(setor,dados,true);}
bool disco_gravar(uint32_t setor,const void *dados){
    if(!dados||!comando(setor,0x30,false))return false;
    const uint8_t *d=dados;for(int i=0;i<256;i++){uint16_t v=d[2*i]|((uint16_t)d[2*i+1]<<8);ata_outw(ATA,v);}
    pausa();return aguardar(false,"fim escrita");
}
bool disco_sincronizar(void){
    if(!capacidade(false))return false;
    lba=0;operacao=0xe7;escravo_ativo=false;
    ata_outb(0x3f6,2);ata_outb(ATA+6,0xe0);pausa();
    if(!aguardar(false,"seleção FLUSH"))return false;
    ata_outb(STATUS,0xe7);pausa();return aguardar(false,"fim FLUSH");
}
