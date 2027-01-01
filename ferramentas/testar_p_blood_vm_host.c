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
    rodar("blood test ok{prover fs=\"fake\";prover rede=\"pagina\";prover relogio=1234;prover aleatorio=7;afirmar(ler_arquivo(\"x\")==\"fake\");afirmar(requisitar(\"https://example.com\")==\"pagina\");afirmar(agora()==1234);afirmar(aleatorio()==7);escrever_arquivo(\"x\",\"nao\");}blood test limpo{afirmar(ler_arquivo(\"x\")==\"\");afirmar(agora()==0);afirmar(aleatorio()==0);}inicio(){retorne 42;}",42);
    assert(p.testes_ok==2&&p.testes_falhos==0);
    rodar("blood test falha{afirmar(falso,\"erro esperado\");}blood test ok{afirmar(1);}inicio(){retorne 42;}",1);
    assert(p.testes_ok==1&&p.testes_falhos==1);
    rodar("blood test falha{inteiro x=1/0;}blood test ok{afirmar(1);}inicio(){retorne 42;}",1);
    assert(p.testes_ok==1&&p.testes_falhos==1);
    rodar("funcao cadeia f() efeitos fs{retorne ler_arquivo(\"a\");}blood test ok{prover fs=\"vivo\";cadeia x;para(inteiro i=0;i<200;i++){x=inteiro_para_cadeia(i);}afirmar(f()==\"vivo\");}inicio(){retorne 42;}",42);
    assert(!p_compilar(&p.codigo,"inicio(){prover fs=\"errado\";}"));
    assert(!p_compilar(&p.codigo,"inicio(){afirmar(1);}"));
    assert(!p_compilar(&p.codigo,"blood test x{prover hardware=1;}inicio(){}"));
    assert(!p_compilar(&p.codigo,"blood test x{retorne 0;}inicio(){}"));
    puts("OK blood VM host: provedores isolados, GC, testes falhos, recuperação e início condicionado.");
}
