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
int main(void){
    p_unidade u[]={
        {"/aux.lp","registro dado{inteiro valor;}funcao inteiro dobro(inteiro x){retorne x*2;}"},
        {"/util.lp","usar \"aux.lp\";funcao inteiro soma(inteiro x){retorne dobro(x)+2;}"},
        {"/main.lp","usar \"util.lp\"; usar \"aux.lp\"; inicio(){dado d;d.valor=soma(20);retorne d.valor;}"}
    };
    p_diagnostico d;
    assert(p_compilar_unidades(&p.codigo,u,3,&d,true,true));assert(!d.erro&&d.verificado);
    p.pc=p.codigo.entrada;p.info.estado=PROG_EXECUTANDO;
    while(p.info.estado==PROG_EXECUTANDO)p_passo(&p);
    assert(p.info.estado==PROG_FINALIZADO&&p.info.retorno==42);
    u[1].fonte="inicio(){}";
    assert(!p_compilar_unidades(&p.codigo,u,3,&d,false,true)&&!strcmp(d.arquivo,"/util.lp"));
    u[1].fonte="funcao inteiro dobro(inteiro n){retorne n;}";
    assert(!p_compilar_unidades(&p.codigo,u,3,&d,false,true)&&!strcmp(d.arquivo,"/util.lp"));
    u[1].fonte="funcao inteiro soma(inteiro n){retorne inexistente;}";
    assert(!p_compilar_unidades(&p.codigo,u,3,&d,false,true)&&!strcmp(d.arquivo,"/util.lp"));
    assert(!p_compilar_detalhado(&p.codigo,"usar \"util.lp\";inicio(){}",&d,false));
    puts("OK P módulos: dependência ordenada, tipos, chamadas, retorno, origem de diagnóstico e uso sem resolução.");
}
