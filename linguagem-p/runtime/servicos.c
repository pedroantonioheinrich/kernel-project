#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "abi.h"
#include "lp_gc.h"
#include "servicos.h"
#include "efeitos.h"

typedef struct {
    bool em_teste,tem_relogio,tem_aleatorio;
    char nome[128],*fs,*rede,*ultimos_dados;
    int relogio,aleatorio, falhas,total_ok,total_falhas;
} estado_lp;
static estado_lp estado;
extern void furya_lp_ipc_resetar(void);
unsigned efeitos_do_nome(const char *s){
    if(!s)return 0;
    const char *nomes[]={"io","fs","rede","relogio","hardware","aleatorio",0,"ipc"};
    for(unsigned i=0;i<8;i++)if(nomes[i]&&!strcmp(s,nomes[i]))return 1u<<i;
    return 0;
}
const char *efeitos_para_texto(unsigned m){
    static char b[64];b[0]=0;const char *nomes[]={"io","fs","rede","relogio","hardware","aleatorio",0,"ipc"};
    for(unsigned i=0;i<8;i++)if(nomes[i]&&(m&(1u<<i))){if(b[0])strcat(b,", ");strcat(b,nomes[i]);}
    return b[0]?b:"nenhum";
}
int furya_lp_em_teste(void){return estado.em_teste;}
void lp_servicos_resetar(void){memset(&estado,0,sizeof estado);furya_lp_ipc_resetar();}
void lp_teste_iniciar(const char *nome){
    snprintf(estado.nome,sizeof estado.nome,"%s",nome?nome:"<sem nome>");
    estado.em_teste=true;estado.falhas=0;furya_lp_ipc_resetar();estado.fs=estado.rede=estado.ultimos_dados=0;
    estado.tem_relogio=estado.tem_aleatorio=false;
}
void lp_prover_texto(const char *s,const char *v){
    if(!s)return;
    if(!strcmp(s,"fs"))estado.fs=lp_gc_duplicar_texto(v);
    else if(!strcmp(s,"rede"))estado.rede=lp_gc_duplicar_texto(v);
    else if(!strcmp(s,"fs_escrita"))estado.ultimos_dados=lp_gc_duplicar_texto(v);
}
void lp_prover_inteiro(const char *s,int v){
    if(!s)return;
    if(!strcmp(s,"relogio")){estado.tem_relogio=true;estado.relogio=v;}
    else if(!strcmp(s,"aleatorio")){estado.tem_aleatorio=true;estado.aleatorio=v;}
}
void lp_afirmar(int condicao,const char *expressao,int linha){
    printf("  [%s] %s (linha %d)\n",condicao?"OK":"FALHOU",expressao?expressao:"afirmar",linha);
    if(!condicao)estado.falhas++;
}
void lp_teste_finalizar(void){
    if(!estado.falhas){printf("BLOOD TEST [PASSOU]: %s\n",estado.nome);estado.total_ok++;}
    else{printf("BLOOD TEST [FALHOU]: %s (%d)\n",estado.nome,estado.falhas);estado.total_falhas++;}
    estado.em_teste=false; furya_lp_ipc_resetar(); estado.fs=estado.rede=estado.ultimos_dados=0;
    estado.tem_relogio=estado.tem_aleatorio=false;
}
int furya_lp_resumo(void){
    if(estado.total_ok||estado.total_falhas)printf("Blood tests: %d passaram, %d falharam\n",estado.total_ok,estado.total_falhas);
    return estado.total_falhas?1:0;
}
int lp_agora(void){return estado.tem_relogio?estado.relogio:estado.em_teste?0:(int32_t)(sistema_tempo()*10u);}
char *lp_ler_arquivo(const char *nome){
    if(estado.fs)return lp_gc_duplicar_texto(estado.fs);
    if(estado.em_teste||!nome)return lp_gc_duplicar_texto("");
    int32_t fd=sistema_arquivo_abrir(nome,SISTEMA_ARQ_LER);
    if(fd<0){printf("P FS: arquivo indisponível (%d).\n",fd);return lp_gc_duplicar_texto("");}
    int32_t tam=sistema_arquivo_tamanho(fd);
    if(tam<0||tam>65535){sistema_arquivo_abortar(fd);return lp_gc_duplicar_texto("");}
    char *s=lp_gc_alocar((size_t)tam+1);
    if(!s){sistema_arquivo_abortar(fd);return 0;}
    unsigned n=0;
    while(n<(unsigned)tam){unsigned k=(unsigned)tam-n;if(k>256)k=256;
        int32_t r=sistema_arquivo_ler(fd,s+n,k);
        if(r<=0){sistema_arquivo_abortar(fd);s[n]=0;printf("P FS: leitura interrompida.\n");return s;}
        n+=(unsigned)r;
    }
    s[n]=0;sistema_arquivo_fechar(fd);return s;
}
void lp_escrever_arquivo(const char *nome,const char *s){
    if(estado.em_teste){estado.ultimos_dados=lp_gc_duplicar_texto(s);return;}
    if(!nome)return;
    int32_t fd=sistema_arquivo_abrir(nome,SISTEMA_ARQ_GRAVAR);
    if(fd<0){printf("P FS: gravação recusada (%d).\n",fd);return;}
    if(!s)s="";
    unsigned total=(unsigned)strlen(s),n=0;
    while(n<total){unsigned k=total-n;if(k>256)k=256;
        int32_t r=sistema_arquivo_gravar(fd,s+n,k);
        if(r!=(int32_t)k){sistema_arquivo_abortar(fd);printf("P FS: arquivo anterior preservado (%d).\n",r);return;}n+=k;
    }
    int32_t r=sistema_arquivo_fechar(fd);
    if(r<0){sistema_arquivo_abortar(fd);printf("P FS: commit recusado (%d).\n",r);}
}
extern char *furya_lp_http_get(const char *url);
char *lp_requisitar(const char *url){
    if(estado.rede)return lp_gc_duplicar_texto(estado.rede);
    if(estado.em_teste)return lp_gc_duplicar_texto("");
    return furya_lp_http_get(url);
}
int lp_aleatorio(void){return estado.tem_aleatorio?estado.aleatorio:estado.em_teste?0:rand()%100000;}

static void fs_falha(const char *msg){printf("P FS: %s.\n",msg);sistema_sair(1);}
bool arquivo_existe(const char *nome){
    if(estado.em_teste)return estado.fs!=0;
    int32_t fd=sistema_arquivo_abrir(nome,SISTEMA_ARQ_LER);
    if(fd==-2||fd==-21)return false;
    if(fd<0)fs_falha("Consulta de arquivo recusada");
    sistema_arquivo_fechar(fd);return true;
}
char *listar_arquivos(void){
    char b[512]="";
    if(!estado.em_teste&&sistema_dados_listar(b,sizeof b)<0)fs_falha("Lista de arquivos acima do limite ou indisponivel");
    char *r=lp_gc_duplicar_texto(b);if(!r)fs_falha("Memoria insuficiente");return r;
}
int remover_arquivo(const char *nome){return estado.em_teste?-13:sistema_dados_remover(nome);}
int renomear_arquivo(const char *a,const char *b){return estado.em_teste?-13:sistema_dados_renomear(a,b);}
int anexar_arquivo(const char *nome,const char *texto){
    if(estado.em_teste)return -13;
    if(!texto)return -22;
    size_t n=strlen(texto);if(n>=512)return -22;
    return sistema_dados_anexar(nome,texto,(uint32_t)n);
}
int tamanho_arquivo(const char *nome){
    if(estado.em_teste)return estado.fs?(int)strlen(estado.fs):-2;
    return sistema_dados_tamanho(nome);
}
static unsigned fs_utf8(const char *s,unsigned n){
    if(!n)return 0;
    uint8_t a=(uint8_t)s[0];if(a<128)return 1;
    unsigned k=a>=0xc2&&a<=0xdf?2:a>=0xe0&&a<=0xef?3:a>=0xf0&&a<=0xf4?4:0;
    if(!k||k>n)return 0;
    for(unsigned i=1;i<k;i++)if(((uint8_t)s[i]&0xc0)!=0x80)return 0;
    uint8_t b=(uint8_t)s[1];if((a==0xe0&&b<0xa0)||(a==0xed&&b>=0xa0)||(a==0xf0&&b<0x90)||(a==0xf4&&b>=0x90))return 0;
    return k;
}
static int mock_trecho(const char *s,unsigned off,unsigned max,char *b){
    if(!s)return -2;
    unsigned n=(unsigned)strlen(s);if(off>n)return -22;
    unsigned alvo=max>n-off?n:off+max,fim=off;bool fronteira=off==n;
    for(unsigned pos=0;pos<n;){
        unsigned k=fs_utf8(s+pos,n-pos);if(!k)return -22;
        if(pos==off)fronteira=true;
        if(pos>=off&&pos+k<=alvo)fim=pos+k;
        pos+=k;
    }
    if(!fronteira||(max&&off<n&&fim==off))return -22;
    memcpy(b,s+off,fim-off);b[fim-off]=0;return (int)(fim-off);
}
char *ler_trecho_arquivo(const char *nome,int off,int max){
    char b[512];int32_t n=-22;
    if(off>=0&&max>=0&&max<512)n=estado.em_teste?mock_trecho(estado.fs,(unsigned)off,(unsigned)max,b):sistema_dados_trecho(nome,(uint32_t)off,(uint32_t)max,b);
    if(n<0)fs_falha("Trecho de arquivo invalido ou indisponivel");
    char *r=lp_gc_duplicar_texto(b);if(!r)fs_falha("Memoria insuficiente");return r;
}

static void dois_data(char *s,unsigned n){s[0]=(char)('0'+n/10%10);s[1]=(char)('0'+n%10);}
char *data_hora(void){
    char b[20]="1970-01-01 00:00:00";
    if(estado.em_teste){
        int ms=estado.tem_relogio?estado.relogio:0;
        if(ms<0){printf("P RTC: mock negativo.\n");sistema_sair(1);}
        unsigned seg=(unsigned)ms/1000u;
        dois_data(b+8,1+seg/86400u);dois_data(b+11,seg/3600u%24);dois_data(b+14,seg/60u%60);dois_data(b+17,seg%60);
    }else if(sistema_data_hora(b,sizeof b)!=19){printf("P RTC: relogio indisponivel.\n");sistema_sair(1);}
    char *r=lp_gc_duplicar_texto(b);if(!r){printf("P RTC: memoria insuficiente.\n");sistema_sair(1);}return r;
}
