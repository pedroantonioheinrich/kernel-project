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
    rodar("inicio(){real x=1.25;real y=3;real z=x*y;se(z==3.75){retorne 42;}retorne 0;}",42);
    rodar("funcao real f(real a,inteiro b){retorne a/b;}inicio(){real x=f(5,2);x+=1;x++;se(x==4.5&&x>4&&5>x){retorne arredondar(x);}retorne 0;}",5);
    rodar("registro Dado{real x;}inicio(){Dado d;real m[2][2];d.x=-1.5;m[1][0]=d.x*2;se(m[1][0]==-3&&-3==m[1][0]){retorne 42;}retorne 0;}",42);
    rodar("inicio(){real x=raiz(2.25);real y=potencia(x,2);real z=potencia(2,-2);se(x==1.5&&y==2.25&&z==0.25){retorne 42;}retorne 0;}",42);
    rodar("inicio(){real x=-214748.3648;cadeia s=real_para_cadeia(x);se(s==\"-214748.3648\"){retorne 42;}retorne 0;}",42);
    rodar("inicio(){real x=1.25;cadeia s=real_para_cadeia(x);se(s==\"1.25\"){retorne 42;}retorne 0;}",42);
    rodar("inicio(){real x=1.2;se(2147483647>x&&-1000000<x){retorne 42;}retorne 0;}",42);
    rodar("inicio(){inteiro x=10;x++;x--;x+=4;x-=2;x*=3;x/=2;x%=7;cadeia t=\"a\";t+=\"b\";real r=2.5;r*=2;r/=2;r++;r--;se(x==4&&t==\"ab\"&&r==2.5){retorne 42;}retorne 0;}",42);
    assert(!p_compilar(&p.codigo,"inicio(){inteiro x=1;x+ =2;}"));
    assert(!p_compilar(&p.codigo,"inicio(){real x=214748.3648;}"));
    assert(!p_compilar(&p.codigo,"inicio(){real x=1.23456;}"));
    assert(!p_compilar(&p.codigo,"inicio(){real x=1.0%2;}"));
    assert(!p_compilar(&p.codigo,"inicio(){inteiro x=1.1;}"));
    assert(!p_compilar(&p.codigo,"inicio(){real x=1.2;se(x){retorne 1;}}"));
    puts("OK tipo real VM: funções, promoção, campos, matriz, comparação, matemática e diagnósticos.");
}
