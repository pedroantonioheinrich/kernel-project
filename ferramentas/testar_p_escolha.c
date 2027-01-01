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
    rodar("inicio(){inteiro x=2;inteiro r=0;escolha(x){caso 1:r=11;caso 2:r=42;padrao:r=99;}retorne r;}",42);
    rodar("inicio(){inteiro x=-3;escolha(x){caso -3:retorne 42;padrao:retorne 0;}}",42);
    rodar("inicio(){inteiro r=0;escolha(9){caso 1:r=1;padrao:r=42;}retorne r;}",42);
    rodar("inicio(){inteiro r=0;escolha(1){caso 1:r=40;pare;r=0;padrao:r=0;}retorne r+2;}",42);
    rodar("inicio(){inteiro r=0;para(inteiro i=0;i<4;i++){escolha(i){caso 1:continue;caso 3:pare;padrao:r+=20;}r++;}retorne r;}",43);
    rodar("inicio(){inteiro r=0;escolha(1){caso 1:escolha(2){caso 2:r=42;padrao:r=0;}padrao:r=0;}retorne r;}",42);
    rodar("inicio(){inteiro r=0;escolha(verdadeiro){caso falso:r=0;caso verdadeiro:inteiro a=42;r=a;padrao:inteiro a=1;r=a;}retorne r;}",42);
    rodar("inicio(){escolha(0){caso -2147483648:retorne 1;}retorne 42;}",42);
    assert(!p_compilar(&p.codigo,"inicio(){escolha(1){caso 1:retorne 1;caso 1:retorne 2;}}"));
    assert(!p_compilar(&p.codigo,"inicio(){escolha(1){padrao:retorne 0;caso 2:retorne 1;}}"));
    assert(!p_compilar(&p.codigo,"inicio(){escolha(1.2){caso 1:retorne 0;}}"));
    assert(!p_compilar(&p.codigo,"inicio(){escolha(1){caso 1:continue;}}"));
    puts("OK P escolha: caso, padrao, pare, continue externo, escopos, aninhamento e diagnósticos.");
}
