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
    const char *caminho;const char *s=programa_exemplo("fluxo",&caminho);assert(s);rodar(s,0);
    rodar("inicio(){inteiro i; inteiro s=0; para(i de 1 ate 4){se(i==2){continue;} s+=i;} retorne s;}",8);
    rodar("inicio(){inteiro s=0; para(inteiro i=5;i>0;i--){se(i==3){pare;} s+=i;} retorne s;}",9);
    rodar("inicio(){inteiro i; inteiro s=0; para(i de 2147483647 ate 2147483647){s++;} retorne s;}",1);
    rodar("inicio(){inteiro s=0; sempre{s++; se(s==2){continue;} se(s>=4){pare;}} retorne s;}",4);
    rodar("inicio(){logico l=7; retorne l;}",1);
    assert(!p_compilar(&p.codigo,"inicio(){constante inteiro x=1;x=3;}"));
    assert(!p_compilar(&p.codigo,"inicio(){constante inteiro x=1;ler(x);}"));
    assert(!p_compilar(&p.codigo,"inicio(){inteiro x[2];ler(x);}"));
    assert(!p_compilar(&p.codigo,"inicio(){constante cadeia x;}"));
    assert(!p_compilar(&p.codigo,"inicio(){ /* comentário sem fechar"));
    assert(!p_compilar(&p.codigo,"inicio(){inteiro i;para(i de 1 ate 4){constante inteiro x=2;x++;}}"));
    puts("OK LinguagemP: cadeia, logico, constantes, comentarios, dois PARA, SEMPRE, continue/pare e operadores.");
    return 0;
}
