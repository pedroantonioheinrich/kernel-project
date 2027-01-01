#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "p_interno.h"
size_t comprimento(const char *s){return strlen(s);}
void copiar_texto(char *d,const char *s,size_t cap){if(!cap)return;size_t n=strlen(s);if(n>=cap)n=cap-1;memcpy(d,s,n);d[n]=0;}
bool iguais_sem_caixa(const char *a,const char *b){return strcmp(a,b)==0;}
void brsh_escrever(const char *s){fputs(s,stdout);}
void brsh_linha(const char *s){puts(s);}
void brsh_numero(uint32_t n){printf("%u",n);}
void inteiro_texto(int32_t n,char *s){snprintf(s,12,"%d",n);}
static p_processo p;
static void rodar(const char *s,int32_t retorno){
    memset(&p,0,sizeof p);assert(p_compilar(&p.codigo,s));
    p.pc=p.codigo.entrada;p.info.estado=PROG_EXECUTANDO;
    while(p.info.estado==PROG_EXECUTANDO)p_passo(&p);
    assert(p.info.estado==PROG_FINALIZADO&&p.info.retorno==retorno);
}
int main(void){
    rodar("inicio(){cadeia origem=\"Furya\";{cadeia alias=emprestar origem;exibir(alias);cadeia origem=\"sombra\";exibir(origem);}cadeia destino=mover origem;juntar(destino,\" OS\");se(destino==\"Furya OS\"){retorne 42;}retorne 0;}",42);
    rodar("inicio(){inteiro x=20;{inteiro a=emprestar x;exibir(a);}{inteiro x=7;exibir(x);}inteiro y=mover x;y+=22;retorne y;}",42);
    rodar("inicio(){inteiro r=0;para(inteiro i=0;i<2;i++){inteiro x=20;inteiro y=mover x;r+=y;}retorne r+2;}",42);
    rodar("inicio(){inteiro x=1;escolha(1){caso 1:inteiro a=emprestar x;exibir(a);padrao:exibir(0);}x=42;retorne x;}",42);
    p_diagnostico d;
    const char *err[]={
      "inicio(){inteiro a=1;inteiro b=mover a;exibir(a);}",
      "inicio(){inteiro a=1;inteiro b=emprestar a;a=2;}",
      "inicio(){inteiro a=1;inteiro b=emprestar a;b=2;}",
      "inicio(){inteiro a=1;inteiro b=emprestar a;inteiro c=mover a;}",
      "inicio(){inteiro a=1;{inteiro b=mover a;}}",
      "inicio(){inteiro a=1;inteiro b=emprestar a;inteiro c=b;}",
      "funcao inteiro f(){inteiro a=1;inteiro b=emprestar a;retorne b;}inicio(){}",
      "funcao vazio f(inteiro a){}inicio(){inteiro a=1;inteiro b=emprestar a;f(b);}",
      "inicio(){inteiro a=1;inteiro b=emprestar a;inteiro c=emprestar b;}",
      "inicio(){inteiro a=1;inteiro a=2;}",
      "inicio(){inteiro a[2];inteiro b=mover a;}",
      "inicio(){cadeia a=\"x\";cadeia b=emprestar a;juntar(a,\"y\");}"
    };
    for(unsigned i=0;i<sizeof err/sizeof *err;i++)assert(!p_compilar_detalhado(&p.codigo,err[i],&d,false)&&d.erro);
    puts("OK P ownership VM: transferência, empréstimo, escopo/sombra, laços/escolha e 12 recusas.");
}
