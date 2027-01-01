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
static void falhar(const char *s){
    memset(&p,0,sizeof p);assert(p_compilar(&p.codigo,s));p.pc=p.codigo.entrada;
    p.info.estado=PROG_EXECUTANDO;while(p.info.estado==PROG_EXECUTANDO)p_passo(&p);
    assert(p.info.estado==PROG_FALHOU);
}
int main(void){
    rodar("registro d{cadeia titulo;inteiro n;}inicio(){d a;a.titulo=\"Furya\";a.n=42;d b=a;b.n=7;b.titulo=\"Outro\";se(a.n==42&&a.titulo==\"Furya\"){retorne a.n;}retorne 0;}",42);
    rodar("registro d{cadeia titulo;inteiro n;}inicio(){d a[2][2];a[0][0].titulo=\"Furya\";a[0][0].n=42;a[1][1]=a[0][0];a[0][0].titulo=\"Outro\";a[0][0].n=7;para(inteiro i=0;i<200;i++){a[0][1].titulo=inteiro_para_cadeia(i);}se(a[1][1].titulo==\"Furya\"){retorne a[1][1].n;}retorne 0;}",42);assert(p.coletas>0);
    rodar("registro d{inteiro n;}registro r{d v;d w;}inicio(){r a;a.v.n=42;a.w=a.v;a.v.n=7;d b=a.w;retorne b.n;}",42);
    rodar("registro d{inteiro n;}registro r{d v;}inicio(){r a[2];a[0].v.n=42;a[1].v=a[0].v;a[0].v.n=7;retorne a[1].v.n;}",42);
    falhar("registro d{inteiro n;}inicio(){d a[2][2];a[0][2]=a[1][1];}");
    falhar("registro d{inteiro n;}inicio(){d a[2][2];a[0][0]=a[1][-1];}");
    assert(!p_compilar(&p.codigo,"registro d{inteiro n;}registro outro{inteiro n;}inicio(){d a;outro b;a=b;}"));
    assert(!p_compilar(&p.codigo,"registro d{inteiro n;}inicio(){d a=a;}"));
    assert(!p_compilar(&p.codigo,"registro d{inteiro n;}inicio(){d a[2];d b[2]=a;}"));
    puts("OK P cópias de registro: inicialização, atribuição, subregistro, matriz, GC, índices e tipos.");
}
