#include "fat.h"
#include "disco.h"

/* FAT16/FAT32, superfloppy ou MBR primário, setores de 512 B. Somente leitura no ATA escravo.
   Buffers privados do interpretador; chamadas não reentrantes. */
#define SETOR 512u
#define MAX_SETORES 524288u
#define MAX_DIRETORIO_SETORES 4096u
static struct {
    uint32_t inicio,total,fat,setores_fat,raiz,entradas_raiz,dados,grupos,por_grupo;
    unsigned tipo,copias,ativa_fat;bool espelhada;
    bool ativa;
} vol;
static uint8_t visitados[(MAX_SETORES+9u)/8u];
static const char *erro="";
static bool falhar(const char *e){erro=e;return false;}
const char *fat_erro(void){return erro;}
uint32_t fat_setores(void){return vol.ativa?vol.total:0;}
unsigned fat_tipo(void){return vol.ativa?vol.tipo:0;}
uint32_t fat_inicio(void){return vol.ativa?vol.inicio:0;}
static uint16_t u16(const uint8_t *p){return (uint16_t)p[0]|((uint16_t)p[1]<<8);}
static uint32_t u32(const uint8_t *p){return (uint32_t)u16(p)|((uint32_t)u16(p+2)<<16);}
static bool ler_setor(uint32_t s,void *b){return s<vol.total&&disco_ler_importacao(vol.inicio+s,b);}
static bool grupo_valido(uint32_t g){return g>=2&&g<=vol.grupos+1&&g<(vol.tipo==32?0x0ffffff0u:0xfff0u);}
static bool marcar(uint32_t g){
    if(!grupo_valido(g))return falhar("FAT: grupo inválido.");
    unsigned i=g/8;uint8_t b=(uint8_t)(1u<<(g%8));
    if(i>=sizeof visitados)return falhar("FAT: grupo fora do limite.");
    if(visitados[i]&b)return falhar("FAT: ciclo na cadeia.");
    visitados[i]|=b;return true;
}
static bool fim(uint32_t g){return g>=(vol.tipo==32?0x0ffffff8u:0xfff8u);}
static uint32_t valor(const uint8_t *p){return vol.tipo==32?u32(p)&0x0fffffffu:u16(p);}
static bool proximo(uint32_t g,uint32_t *next){
    if(!grupo_valido(g))return falhar("FAT: grupo inválido.");
    uint8_t b[SETOR];uint32_t off=g*(vol.tipo==32?4u:2u),s=off/SETOR,i=off%SETOR;
    if(s>=vol.setores_fat||!ler_setor(vol.fat+vol.ativa_fat*vol.setores_fat+s,b))return falhar("FAT: falha ao ler tabela.");
    *next=valor(b+i);
    if(vol.espelhada&&vol.copias==2){
        if(!ler_setor(vol.fat+vol.setores_fat+s,b)||valor(b+i)!=*next)return falhar("FAT: cópias da tabela divergem.");
    }
    if(!fim(*next)&&!grupo_valido(*next))return falhar("FAT: cadeia inválida.");
    return true;
}
/* Valida BPB e layout com aritmética limitada antes de ler qualquer outro setor. */
static bool bpb(const uint8_t *b,uint32_t inicio,uint32_t limite){
    unsigned spc=b[13],nf=b[16];uint32_t reservados=u16(b+14),raiz=u16(b+17),fat16=u16(b+22);
    uint32_t pequeno=u16(b+19),grande=u32(b+32),total=pequeno?pequeno:grande;
    unsigned tipo=(!raiz&&!fat16)?32:16;
    uint32_t fat=tipo==32?u32(b+36):fat16;
    if((b[0]!=0xeb&&b[0]!=0xe9)||b[510]!=0x55||b[511]!=0xaa||u16(b+11)!=SETOR||
       !spc||spc>128||(spc&(spc-1))||!reservados||(nf!=1&&nf!=2)||
       !fat||!total||total>limite||total>MAX_SETORES||(pequeno&&grande)||u32(b+28)!=inicio||
       reservados>=total||fat>(total-reservados)/nf)
        return falhar("FAT: cabeçalho inválido ou formato não suportado.");
    if(tipo==16&&(!raiz||raiz>4096||!fat16))return falhar("FAT: cabeçalho inválido.");
    if(tipo==32&&(pequeno||u16(b+42)!=0))return falhar("FAT: versão FAT32 inválida.");
    uint32_t ini_raiz=reservados+nf*fat,ini_dados=ini_raiz+(raiz+15)/16;
    if(ini_dados>=total)return falhar("FAT: layout inválido.");
    uint32_t grupos=(total-ini_dados)/spc;
    if(grupos<4085||(tipo==16&&grupos>=65525)||(tipo==32&&grupos<65525)||
       grupos+2>fat*(SETOR/(tipo==32?4u:2u)))return falhar("FAT: quantidade de grupos inválida.");
    vol.inicio=inicio;vol.total=total;vol.fat=reservados;vol.setores_fat=fat;vol.entradas_raiz=raiz;
    vol.dados=ini_dados;vol.grupos=grupos;vol.por_grupo=spc;vol.copias=nf;vol.tipo=tipo;
    vol.raiz=tipo==32?u32(b+44):ini_raiz;
    vol.espelhada=true;vol.ativa_fat=0;
    if(tipo==32){
        uint16_t flags=u16(b+40);
        if(!grupo_valido(vol.raiz)||(flags&0xff70u))return falhar("FAT: raiz ou flags FAT32 inválidas.");
        if(flags&0x80u){vol.espelhada=false;vol.ativa_fat=flags&15u;if(vol.ativa_fat>=nf)return falhar("FAT: FAT ativa inválida.");}
    }
    uint8_t media=b[21],tab[SETOR];
    if(!ler_setor(vol.fat+vol.ativa_fat*fat,tab))return falhar("FAT: falha ao ler tabela.");
    if(tipo==16){
        if(tab[0]!=media||tab[1]!=0xff||(u16(tab+2)&0x3fff)!=0x3fff)return falhar("FAT: tabela inválida.");
    }else if((u32(tab)&0x0fffffffu)!=(0x0fffff00u|media)||(u32(tab+4)&0x03ffffffu)!=0x03ffffffu)
        return falhar("FAT: tabela inválida.");
    vol.ativa=true;return true;
}
static bool tipo_mbr(uint8_t t){return t==0x04||t==0x06||t==0x0e||t==0x0b||t==0x0c;}
bool fat_montar(void){
    memset(&vol,0,sizeof vol);erro="";
    uint32_t cap=disco_capacidade_importacao();
    if(cap>0x10000000u)cap=0x10000000u;
    uint8_t b[SETOR];if(!cap||!disco_ler_importacao(0,b))return falhar("FAT: mídia ausente.");
    if(bpb(b,0,cap))return true;
    /* Não escolhe uma partição de modo ambíguo. Só uma FAT primária MBR;
       GPT/partições estendidas não são interpretadas. */
    if(b[510]!=0x55||b[511]!=0xaa)return false;
    uint32_t inicio=0,tamanho=0;unsigned tipo=0;
    for(unsigned i=0;i<4;i++){
        const uint8_t *e=b+446+i*16;
        if(e[4]==0xee)return falhar("FAT: GPT não suportado.");
        if(!tipo_mbr(e[4]))continue;
        uint32_t lba=u32(e+8),n=u32(e+12);
        if(inicio)return falhar("FAT: múltiplas partições FAT; escolha uma imagem de volume.");
        if((e[0]!=0&&e[0]!=0x80)||!lba||lba>=cap||!n||n>cap-lba)return falhar("FAT: partição MBR inválida.");
        inicio=lba;tamanho=n;tipo=(e[4]==0x0b||e[4]==0x0c)?32:16;
    }
    if(!inicio)return false;
    memset(&vol,0,sizeof vol);
    if(!disco_ler_importacao(inicio,b)||!bpb(b,inicio,tamanho))return false;
    if(vol.tipo!=tipo){vol.ativa=false;return falhar("FAT: tipo MBR não corresponde ao volume.");}
    return true;
}
static bool caractere(uint8_t c){
    return (c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='~';
}
/* Nomes curtos ASCII 8.3; entradas LFN, volume, apagadas e . / .. não aparecem. */
static bool converter(const uint8_t *p,entrada_fat *e){
    if(p[0]==0||p[0]==0xe5||p[0]=='.'||(p[11]&8)||(p[11]&0xc0)||(vol.tipo==16&&u16(p+20)))return false;
    unsigned n=0;
    for(unsigned parte=0;parte<2;parte++){
        unsigned ini=parte?8:0,fimparte=parte?11:8;
        while(fimparte>ini&&p[fimparte-1]==' ')fimparte--;
        if(!parte&&fimparte==0)return false;
        if(parte&&fimparte>ini)e->nome[n++]='.';
        for(unsigned i=ini;i<fimparte;i++){if(!caractere(p[i]))return false;e->nome[n++]=(char)p[i];}
    }
    e->nome[n]=0;e->grupo=u16(p+26);if(vol.tipo==32)e->grupo|=((uint32_t)u16(p+20)&0x0fffu)<<16;e->tamanho=u32(p+28);e->pasta=(p[11]&16)!=0;
    return true;
}
static bool setor_diretorio(uint32_t s,unsigned entradas,fat_visitar visita,void *ctx,bool *parar){
    uint8_t b[SETOR];if(!ler_setor(s,b))return falhar("FAT: falha de leitura da pasta.");
    for(unsigned i=0;i<entradas;i++){const uint8_t *p=b+i*32;
        if(!p[0]){*parar=true;break;}
        entrada_fat e;if(converter(p,&e)&&!visita(&e,ctx)){*parar=true;break;}
    }return true;
}
bool fat_listar(const entrada_fat *pasta,fat_visitar visita,void *ctx){
    if(!vol.ativa||!pasta||!pasta->pasta||!visita)return falhar("FAT: informe uma pasta.");
    bool parar=false;
    if(vol.tipo==16&&pasta->grupo==0){
        if(pasta->nome[0])return falhar("FAT: grupo de pasta inválido.");
        for(uint32_t i=0;i<(vol.entradas_raiz+15)/16&&!parar;i++){
            unsigned n=vol.entradas_raiz-i*16;if(n>16)n=16;
            if(!setor_diretorio(vol.raiz+i,n,visita,ctx,&parar))return false;
        }return true;
    }
    if(!grupo_valido(pasta->grupo))return falhar("FAT: grupo de pasta inválido.");
    memset(visitados,0,sizeof visitados);
    uint32_t g=pasta->grupo;uint32_t setores=0;
    while(!fim(g)){
        if(!marcar(g))return false;
        uint32_t base=vol.dados+((uint32_t)g-2)*vol.por_grupo;
        for(uint32_t i=0;i<vol.por_grupo;i++){
            if(++setores>MAX_DIRETORIO_SETORES)return falhar("FAT: pasta excede limite de leitura.");
            if(!setor_diretorio(base+i,16,visita,ctx,&parar))return false;
            if(parar)return true;
        }
        if(!proximo(g,&g))return false;
    }return true;
}
typedef struct {char nome[13];entrada_fat resultado;bool achou;} busca;
static bool procurar(const entrada_fat *e,void *ctx){
    busca *b=ctx;if(!iguais_sem_caixa(e->nome,b->nome))return true;
    b->resultado=*e;b->achou=true;return false;
}
bool fat_abrir(const char *caminho,entrada_fat *e){
    if(!vol.ativa||!caminho||*caminho!='/'||!e)return falhar("FAT: use caminho absoluto.");
    memset(e,0,sizeof *e);e->pasta=true;if(vol.tipo==32)e->grupo=vol.raiz;
    const char *p=caminho+1;
    while(*p){
        if(!e->pasta)return falhar("FAT: componente não é pasta.");
        busca b={0};unsigned n=0;
        while(*p&&*p!='/'){if(n>=12)return falhar("FAT: utilize nome curto 8.3.");b.nome[n++]=*p++;}
        if(!n||!strcmp(b.nome,".")||!strcmp(b.nome,".."))return falhar("FAT: caminho inválido.");
        if(!fat_listar(e,procurar,&b))return false;
        if(!b.achou)return falhar("FAT: arquivo ou pasta não encontrado.");
        *e=b.resultado;
        if(*p=='/'){p++;if(!*p&&!e->pasta)return falhar("FAT: componente não é pasta.");}
    }
    return true;
}
bool fat_ler(const entrada_fat *e,void *buffer,uint32_t limite){
    if(!vol.ativa||!e||e->pasta||!buffer)return falhar("FAT: informe um arquivo.");
    if(e->tamanho>limite)return falhar("FAT: arquivo excede limite de leitura.");
    if(!e->tamanho)return e->grupo==0?true:falhar("FAT: arquivo vazio inválido.");
    memset(visitados,0,sizeof visitados);
    uint32_t g=e->grupo;uint32_t resta=e->tamanho;uint8_t *dest=buffer,b[SETOR];
    while(resta){
        if(!marcar(g))return false;
        uint32_t base=vol.dados+((uint32_t)g-2)*vol.por_grupo;
        for(uint32_t i=0;i<vol.por_grupo&&resta;i++){
            if(!ler_setor(base+i,b))return falhar("FAT: falha de leitura do arquivo.");
            unsigned n=resta<SETOR?resta:SETOR;memcpy(dest,b,n);dest+=n;resta-=n;
        }
        if(!proximo(g,&g))return false;
        if(resta&&fim(g))return falhar("FAT: cadeia truncada.");
    }
    return fim(g)?true:falhar("FAT: cadeia maior que o arquivo.");
}
