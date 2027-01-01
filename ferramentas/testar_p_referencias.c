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
    rodar("inicio(){inteiro x=10;inteiro* p=&x;inteiro** pp=&p;*p=20;**pp=*p+22;retorne x;}",42);
    rodar("inicio(){inteiro x=5;inteiro y=9;inteiro* p=&x;inteiro* q=p;*q=4;p=&y;*p=38;retorne x+y;}",42);
    rodar("inicio(){real x=1.0;real* p=&x;*p=2.5;logico b=falso;logico* q=&b;*q=verdadeiro;se(*p==2.5&&*q){retorne 42;}retorne 0;}",42);
    rodar("inicio(){cadeia x=\"ola\";cadeia* p=&x;*p=*p+\" furya\";se(x==\"ola furya\"){retorne 42;}retorne 0;}",42);
    rodar("funcao inteiro f(inteiro n){inteiro* p=&n;*p=*p+1;retorne n;}inicio(){inteiro x=40;retorne f(x)+1;}",42);
    rodar("inicio(){inteiro x=41;{inteiro* p=&x;*p=42;}retorne x;}",42);
    rejeitar("inicio(){inteiro* p;}",0);
    rejeitar("inicio(){inteiro x=0;inteiro* p=&x;{inteiro y=1;p=&y;}}","PTR003");
    rejeitar("inicio(){inteiro x=0;inteiro* p=&x;{inteiro y=1;inteiro* q=&y;p=q;}}","PTR003");
    rejeitar("inicio(){inteiro x=0;real* p=&x;}","PTR002");
    rejeitar("inicio(){inteiro x=0;inteiro* p=&x;retorne p;}","PTR005");
    rejeitar("inicio(){inteiro x=0;inteiro* p=&x;p=0;}",0);
    rejeitar("inicio(){inteiro x=0;inteiro* p=&x;inteiro y=mover x;}","OWN003");
    rejeitar("inicio(){inteiro x=0;inteiro* p=&x;inteiro y=emprestar x;}","OWN003");
    rejeitar("inicio(){inteiro{1..12} x=1;inteiro* p=&x;}","PTR004");
    rejeitar("inicio(){constante inteiro x=1;inteiro* p=&x;}","PTR004");
    rejeitar("inicio(){inteiro x=0;inteiro* p=&x;**p=2;}","PTR001");
    rejeitar("inicio(){inteiro x=0;inteiro*** p=&x;}","PTR001");
    rejeitar("inicio(){inteiro x=0;inteiro* p=&x;ler(p);}",0);
    rejeitar("inicio(){inteiro x=0;inteiro* p=&x;para(p=0;p<2;p++){}}",0);
    rejeitar("funcao inteiro f(inteiro* p){retorne *p;}inicio(){retorne 0;}",0);
    memset(&p,0,sizeof p);p.codigo.tamanho=1;p.codigo.instrucoes[0]=(p_instrucao){.op=P_LER_REF,.arg=1};
    p.quadros[0].locais[0]=P_CELULAS;p.info.estado=PROG_EXECUTANDO;p_passo(&p);assert(p.info.estado==PROG_FALHOU);
    puts("OK P referências: níveis 1/2, tipos, cópia/reatribuição, vida lexical, isolamento, proteção ownership/refinamento e limite da VM.");
}
