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
static void rodar(const char *s,estado_programa estado,int32_t retorno){
    memset(&p,0,sizeof p);assert(p_compilar(&p.codigo,s));
    p.pc=p.codigo.entrada;p.info.estado=PROG_EXECUTANDO;
    while(p.info.estado==PROG_EXECUTANDO)p_passo(&p);
    assert(p.info.estado==estado);if(estado==PROG_FINALIZADO)assert(p.info.retorno==retorno);
}
int main(void){
    const char *caminho;rodar(programa_exemplo("matrizes",&caminho),PROG_FINALIZADO,0);
    rodar("inicio(){inteiro m[2][3];m[0][0]=19;m[1][2]=23;retorne m[0][0]+m[1][2];}",PROG_FINALIZADO,42);
    rodar("inicio(){cadeia m[2][2];m[1][0]=\"vivo\";inteiro i;para(i de 1 ate 200){m[0][1]=\"x\"+inteiro_para_cadeia(i);}retorne tamanho_texto(m[1][0]);}",PROG_FINALIZADO,4);assert(p.coletas>0);
    rodar("inicio(){cadeia v[2];v[0]=\"a\";v[1]=\"b\";retorne iguais(v[0]+v[1],\"ab\");}",PROG_FINALIZADO,1);
    rodar("inicio(){logico m[2][2];m[1][1]=99;retorne m[1][1];}",PROG_FINALIZADO,1);
    rodar("inicio(){inteiro m[2][3];retorne m[0][3];}",PROG_FALHOU,0);
    rodar("inicio(){inteiro m[2][3];m[2][0]=7;retorne 0;}",PROG_FALHOU,0);
    rodar("inicio(){inteiro m[2][2];ler(m[-1][0]);retorne 0;}",PROG_FALHOU,0);
    assert(!p_compilar(&p.codigo,"inicio(){inteiro m[8][9];}"));
    assert(!p_compilar(&p.codigo,"inicio(){inteiro m[2][2][2];}"));
    assert(!p_compilar(&p.codigo,"inicio(){inteiro m[2][2];retorne m[1];}"));
    assert(!p_compilar(&p.codigo,"inicio(){cadeia m[2][2];m[0][0]=3;}"));
    puts("OK P VM matrizes: linha/coluna, cadeias, GC, lógico, dimensões e limites antes de ler.");
}
