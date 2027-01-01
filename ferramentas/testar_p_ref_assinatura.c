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
    rodar("funcao inteiro{1..12} mes(inteiro{1..12} m){retorne m;}inicio(){retorne mes(7)+35;}",42);
    rodar("funcao real{0.0..10.0} nota(real{0.0..10.0} n){retorne n;}inicio(){se(nota(8.5)==8.5&&nota(2)==2.0){retorne 42;}retorne 0;}",42);
    rodar("funcao inteiro f(inteiro{1..12} n){n=7;retorne n;}inicio(){retorne f(1)+35;}",42);
    falhar("funcao inteiro f(inteiro{1..12} n){retorne n;}inicio(){inteiro n=13;retorne f(n);}");
    falhar("funcao inteiro{1..12} f(inteiro n){retorne n;}inicio(){retorne f(0);}");
    falhar("funcao inteiro f(inteiro{1..12} n,inteiro m){n=m;retorne n;}inicio(){retorne f(2,13);}");
    falhar("funcao inteiro{1..12} f(){inteiro x=2;}inicio(){retorne f();}");
    assert(!p_compilar(&p.codigo,"funcao inteiro f(inteiro{1..12} n){retorne n;}inicio(){retorne f(13);}"));
    assert(!p_compilar(&p.codigo,"funcao inteiro{1..12} f(){retorne 13;}inicio(){retorne f();}"));
    assert(!p_compilar(&p.codigo,"funcao inteiro f(inteiro{1..12} n){n+=1;retorne n;}inicio(){retorne f(1);}"));
    puts("OK P assinaturas refinadas: parâmetros, retornos, real, guardas estáticas/dinâmicas, mutação e retorno ausente.");
}
