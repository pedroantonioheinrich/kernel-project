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
static void rejeitar(const char *s,const char *codigo){
    p_diagnostico d;memset(&p,0,sizeof p);
    assert(!p_compilar_detalhado(&p.codigo,s,&d,false));
    if(codigo)assert(strstr(d.mensagem,codigo));
}
int main(void){
    rodar("funcao cadeia f() efeitos relogio{retorne data_hora();}inicio(){se(f()==\"2027-01-01 12:00:00\"){retorne 42;}retorne 0;}",42);
    rodar("blood test data{prover relogio=90061000;afirmar(data_hora()==\"1970-01-02 01:01:01\");}blood test padrao{afirmar(data_hora()==\"1970-01-01 00:00:00\");}inicio(){retorne 42;}",42);
    rejeitar("funcao cadeia f() efeitos nenhum{retorne data_hora();}inicio(){}","EFX001");
    rodar("blood test invalido{prover relogio=-1;data_hora();}inicio(){retorne 42;}",1);
    puts("OK P data_hora: RTC real (stub host), efeito relógio, mock determinístico e erro.");
}
