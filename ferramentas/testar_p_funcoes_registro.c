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
    rodar("registro Dado{cadeia nome;inteiro n;}funcao Dado criar(inteiro n){Dado d;d.nome=\"Furya\";d.n=n;retorne d;}inicio(){Dado a=criar(42);se(a.nome==\"Furya\"){retorne a.n;}retorne 0;}",42);
    rodar("registro Dado{inteiro n;}funcao inteiro alterar(Dado d,inteiro n){d.n=n;retorne d.n;}inicio(){Dado a;a.n=42;inteiro r=alterar(a,7);se(r==7){retorne a.n;}retorne 0;}",42);
    rodar("registro Dado{cadeia nome;inteiro n;}funcao Dado somar(Dado d,inteiro n){se(n==0){retorne d;}d.n+=1;retorne somar(d,n-1);}inicio(){Dado a[2];a[0].nome=\"Furya\";a[0].n=39;a[1]=somar(a[0],3);se(a[1].nome==\"Furya\"&&a[0].n==39){retorne a[1].n;}retorne 0;}",42);
    rodar("registro Dado{inteiro n;}registro Grupo{Dado valor;}funcao Dado criar(){Dado d;d.n=42;retorne d;}funcao inteiro ler_dado(Dado d){retorne d.n;}inicio(){Grupo g[2][2];g[1][1].valor=criar();retorne ler_dado(g[1][1].valor);}",42);
    rodar("registro Dado{cadeia nome;inteiro n;}funcao Dado criar(){Dado d;d.nome=juntar(\"Furya\",\"OS\");d.n=42;retorne d;}funcao inteiro avaliar(Dado d){para(inteiro i=0;i<200;i++){cadeia temp=inteiro_para_cadeia(i);}se(d.nome==\"FuryaOS\"){retorne d.n;}retorne 0;}inicio(){retorne avaliar(criar());}",42);assert(p.coletas>0);
    falhar("registro Dado{inteiro n;}funcao Dado f(){Dado d;}inicio(){Dado a=f();}");
    assert(!p_compilar(&p.codigo,"registro Dado{inteiro n;}registro Outro{inteiro n;}funcao inteiro f(Dado d){retorne d.n;}inicio(){Outro b;retorne f(b);}"));
    assert(!p_compilar(&p.codigo,"registro Dado{inteiro n;}funcao Dado f(){Dado d;retorne d;}inicio(){inteiro a=f();}"));
    puts("OK P funções de registro: parâmetro/retorno por valor, mistura escalar, chamadas recursivas, matrizes, tipos e retorno ausente.");
}
