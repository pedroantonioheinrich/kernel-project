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
    rodar("inicio(){inteiro{1..12} mes=7;mes=12;retorne mes;}",12);
    rodar("inicio(){real{-3.25..5.125} x=-3.25;x=2;retorne arredondar(x);}",2);
    rodar("funcao inteiro f(inteiro n){inteiro{-2..42} x=n;retorne x;}inicio(){retorne f(42);}",42);
    rodar("inicio(){constante inteiro{1..5} a=3;retorne a;}",3);
    assert(!p_compilar(&p.codigo,"inicio(){inteiro{1..12} mes=13;}"));
    assert(!p_compilar(&p.codigo,"inicio(){inteiro{3..1} x=2;}"));
    assert(!p_compilar(&p.codigo,"inicio(){inteiro{1..2} x;}"));
    assert(!p_compilar(&p.codigo,"inicio(){real{0.0..1.0} x=1.5;}"));
    assert(!p_compilar(&p.codigo,"inicio(){inteiro{1..5} x=2;x+=1;}"));
    assert(!p_compilar(&p.codigo,"inicio(){inteiro{1..5} x=2;ler(x);}"));
    assert(!p_compilar(&p.codigo,"inicio(){inteiro{1..5} x[2];}"));
    assert(!p_compilar(&p.codigo,"inicio(){cadeia{1..5} x=\"a\";}"));
    memset(&p,0,sizeof p);assert(p_compilar(&p.codigo,"funcao inteiro dado(){retorne 13;}inicio(){inteiro{1..12} mes=dado();retorne mes;}"));
    p.pc=p.codigo.entrada;p.info.estado=PROG_EXECUTANDO;while(p.info.estado==PROG_EXECUTANDO)p_passo(&p);
    assert(p.info.estado==PROG_FALHOU);
    puts("OK P refinamento: literais, reais, intervalo, inicialização, mutação e guarda de valor dinâmico.");
}
