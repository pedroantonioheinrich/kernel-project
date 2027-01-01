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
    const char *caminho;rodar(programa_exemplo("registros",&caminho),0);
    rodar("registro Pessoa{inteiro idade;cadeia nome;}funcao inteiro f(){Pessoa p;p.idade=7;retorne p.idade;}inicio(){Pessoa a;Pessoa b;a.idade=20;b.idade=15;retorne a.idade+b.idade+f();}",42);
    rodar("registro Dado{cadeia nome;cadeia temp;}inicio(){Dado d;d.nome=\"vivo\";inteiro i;para(i de 1 ate 200){d.temp=\"x\"+inteiro_para_cadeia(i);}retorne tamanho_texto(d.nome);}",4);assert(p.coletas>0);
    rodar("registro Pessoa{logico ativo;inteiro idade;}inicio(){Pessoa p;p.ativo=7;p.idade=5;p.idade+=2;retorne p.ativo+p.idade;}",8);
    rodar("registro Pessoa{cadeia nome;inteiro idade;}inicio(){Pessoa p;retorne tamanho_texto(p.nome)+p.idade;}",0);
    assert(!p_compilar(&p.codigo,"registro Pessoa{inteiro idade;}inicio(){Pessoa p;p.outro=1;}"));
    assert(!p_compilar(&p.codigo,"registro Pessoa{inteiro idade;cadeia idade;}inicio(){}"));
    assert(!p_compilar(&p.codigo,"registro Pessoa{inteiro idade;}inicio(){Pessoa p;p=1;}"));
    assert(!p_compilar(&p.codigo,"registro Pessoa{integer idade;}inicio(){}"));
    rodar("registro Pessoa{inteiro idade;}funcao Pessoa f(){Pessoa p;p.idade=42;retorne p;}inicio(){Pessoa p=f();retorne p.idade;}",42);
    assert(!p_compilar(&p.codigo,"registro Pessoa{cadeia nome;}inicio(){Pessoa p;p.nome=1;}"));
    puts("OK P VM registros: campos tipados, instâncias, escopo, GC, lógico, compostos e diagnósticos.");
}
