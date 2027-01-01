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
    const char *caminho;const char *s=programa_exemplo("cadeias",&caminho);assert(s);rodar(s,0);assert(p.coletas>0);
    rodar("funcao cadeia f(cadeia n){retorno g(n);}funcao cadeia g(cadeia v){retorne v+\"!\";}inicio(){retorne tamanho_texto(f(\"abc\"));}",4);
    rodar("funcao cadeia rec(inteiro n){se(n==0){retorne \"\";}retorne rec(n-1)+\"x\";}inicio(){retorne tamanho_texto(rec(5));}",5);
    rodar("funcao vazio testar(cadeia a){exibir(a);retorne;}inicio(){cadeia s=\"x\";s+=inteiro_para_cadeia(valor_absoluto(-7));testar(s);retorno iguais(s,\"x7\");}",1);
    rodar("funcao logico f(logico x){retorne x;}inicio(){retorne f(7);}",1);
    assert(!p_compilar(&p.codigo,"funcao cadeia f(cadeia x){retorne 3;}inicio(){}"));
    assert(!p_compilar(&p.codigo,"funcao inteiro f(cadeia x){retorne 1;}inicio(){f(3);}"));
    assert(!p_compilar(&p.codigo,"funcao vazio f(){retorne;}inicio(){inteiro a=f();}"));
    char longo[1024];const char *prefixo="inicio(){cadeia a=\"";unsigned n=(unsigned)strlen(prefixo);
    memcpy(longo,prefixo,n);memset(longo+n,'x',511);strcpy(longo+n+511,"\";a+=\"a\";}");
    memset(&p,0,sizeof p);assert(p_compilar(&p.codigo,longo));p.pc=p.codigo.entrada;p.info.estado=PROG_EXECUTANDO;
    while(p.info.estado==PROG_EXECUTANDO)p_passo(&p);
    assert(p.info.estado==PROG_FALHOU);
    puts("OK cadeias: GC, tipos, recursao, chamadas futuras, nativas, limites e falhas isoladas.");
    return 0;
}
