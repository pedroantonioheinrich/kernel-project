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
    rodar("registro endereco{cadeia cidade;inteiro numero;}registro pessoa{endereco casa;logico ativa;}inicio(){pessoa a;a.casa.cidade=\"Porto Alegre\";a.casa.numero=42;a.ativa=1;se(a.ativa&&a.casa.cidade==\"Porto Alegre\"){retorne a.casa.numero;}retorne 0;}",42);
    rodar("registro meta{real nota;cadeia titulo;}registro dado{meta m;inteiro n;}inicio(){dado a[2][3];a[1][2].m.nota=8.5;a[1][2].m.titulo=\"Furya\";a[1][2].n=42;a[0][2].n=7;para(inteiro i=0;i<200;i++){a[0][1].m.titulo=inteiro_para_cadeia(i);}se(a[1][2].m.nota==8.5&&a[1][2].m.titulo==\"Furya\"&&a[0][2].n==7){retorne a[1][2].n;}retorne 0;}",42);assert(p.coletas>0);
    falhar("registro d{inteiro n;}inicio(){d a[2][2];a[0][2].n=1;}");
    falhar("registro d{inteiro n;}inicio(){d a[2][2];a[1][-1].n=1;}");
    falhar("registro d{inteiro n;}inicio(){d a[2][2];a[-1][1].n=1;}");
    falhar("registro d{inteiro n;}inicio(){d a[2][2];ler(a[2][0].n);}");
    assert(!p_compilar(&p.codigo,"registro a{a rec;}inicio(){}"));
    assert(!p_compilar(&p.codigo,"registro a{b rec;}registro b{inteiro n;}inicio(){}"));
    assert(!p_compilar(&p.codigo,"registro a{inteiro n;}registro b{a m;}inicio(){b d;exibir(d.m);}"));
    assert(!p_compilar(&p.codigo,"registro d{inteiro n;}inicio(){d a[9][8];}"));
    puts("OK P estruturas: registros aninhados, matrizes, GC, eixos independentes e limites.");
}
