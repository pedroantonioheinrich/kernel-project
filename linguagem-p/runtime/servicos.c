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
unsigned efeitos_do_nome(const char *s){
    if(!s)return 0;
    const char *nomes[]={"io","fs","rede","relogio","hardware","aleatorio"};
    for(unsigned i=0;i<6;i++)if(!strcmp(s,nomes[i]))return 1u<<i;
    return 0;
}
const char *efeitos_para_texto(unsigned m){
    static char b[64];b[0]=0;const char *nomes[]={"io","fs","rede","relogio","hardware","aleatorio"};
    for(unsigned i=0;i<6;i++)if(m&(1u<<i)){if(b[0])strcat(b,", ");strcat(b,nomes[i]);}
    return b[0]?b:"nenhum";
}
int furya_lp_em_teste(void){return estado.em_teste;}
void lp_servicos_resetar(void){memset(&estado,0,sizeof estado);}
void lp_teste_iniciar(const char *nome){
    snprintf(estado.nome,sizeof estado.nome,"%s",nome?nome:"<sem nome>");
    estado.em_teste=true;estado.falhas=0;estado.fs=estado.rede=estado.ultimos_dados=0;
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
    estado.em_teste=false; estado.fs=estado.rede=estado.ultimos_dados=0;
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
char *lp_requisitar(const char *url){
    (void)url;if(estado.rede)return lp_gc_duplicar_texto(estado.rede);
    if(estado.em_teste)return lp_gc_duplicar_texto("");
    printf("P REDE: serviço externo ainda não disponível no runtime ELF.\n");
    return lp_gc_duplicar_texto("");
}
int lp_aleatorio(void){return estado.tem_aleatorio?estado.aleatorio:estado.em_teste?0:rand()%100000;}
