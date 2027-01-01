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
    rodar("registro pessoa{cadeia nome;inteiro idade;logico ativo;}inicio(){pessoa p[2];p[0].nome=\"Furya\";p[1].nome=\"OS\";p[0].idade=19;p[1].idade=23;p[1].ativo=7;se(p[1].ativo&&p[0].nome+p[1].nome==\"FuryaOS\"){retorne p[0].idade+p[1].idade;}retorne 0;}",42);
    rodar("registro dado{cadeia nome;real nota;}inicio(){dado p[2];p[0].nome=\"vivo\";p[0].nota=8.5;para(inteiro i=0;i<200;i++){p[1].nome=inteiro_para_cadeia(i);}se(p[0].nome==\"vivo\"&&p[0].nota==8.5){retorne 42;}retorne 0;}",42);assert(p.coletas>0);
    rodar("registro dado{inteiro n;}funcao inteiro f(inteiro i){dado d[2];d[1].n=42;retorne d[i].n;}inicio(){retorne f(1);}",42);
    memset(&p,0,sizeof p);assert(p_compilar(&p.codigo,"registro d{inteiro n;cadeia s;}inicio(){d a[2];exibir(a[-1].s);}"));p.pc=p.codigo.entrada;p.info.estado=PROG_EXECUTANDO;while(p.info.estado==PROG_EXECUTANDO)p_passo(&p);assert(p.info.estado==PROG_FALHOU);
    memset(&p,0,sizeof p);assert(p_compilar(&p.codigo,"registro d{inteiro n;cadeia s;}inicio(){d a[2];a[2].n=9;}"));p.pc=p.codigo.entrada;p.info.estado=PROG_EXECUTANDO;while(p.info.estado==PROG_EXECUTANDO)p_passo(&p);assert(p.info.estado==PROG_FALHOU);
    assert(!p_compilar(&p.codigo,"registro d{inteiro n;cadeia s;}inicio(){d a[33];}"));
    rodar("registro d{inteiro n;}inicio(){d a[2][2];a[1][1].n=42;retorne a[1][1].n;}",42);
    assert(!p_compilar(&p.codigo,"registro d{inteiro n;}inicio(){d a[2][2][2];}"));
    assert(!p_compilar(&p.codigo,"registro d{inteiro n;}inicio(){d a[2];a[0].s=2;}"));
    puts("OK P vetor de registros: campos tipados, real, GC, função, limites, diagnóstico.");
}
