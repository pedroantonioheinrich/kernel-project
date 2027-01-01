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
    rodar("modelo catraca{estado trancada;estado liberada;estado erro;inicio trancada;transicao trancada->liberada quando estado==trancada e verdadeiro;transicao liberada->trancada;transicao liberada->erro quando falso;invariante nao(estado==erro);}verificar catraca;inicio(){retorne 42;}",42);
    assert(p.codigo.total_modelos==1&&p.codigo.modelos[0].alcancaveis==2&&p.codigo.modelos[0].total==3);
    p_diagnostico d;
    assert(!p_compilar_detalhado(&p.codigo,"modelo a{estado x;estado y;estado z;estado desvio;inicio x;transicao x->desvio;transicao desvio->y;transicao x->y;transicao y->z;invariante estado!=z;}verificar a;inicio(){}",&d,false)&&strstr(d.mensagem,"MODV001")&&strstr(d.mensagem,"x -> y -> z"));
    assert(!p_compilar_detalhado(&p.codigo,"modelo a{estado x;inicio x;transicao x->z;invariante verdadeiro;}verificar a;inicio(){}",&d,false)&&strstr(d.mensagem,"MODV002"));
    assert(!p_compilar_detalhado(&p.codigo,"modelo a{estado x;inicio x;}verificar a;inicio(){}",&d,false)&&strstr(d.mensagem,"MODV002"));
    rodar("modelo a{estado x;inicio x;invariante verdadeiro;}verificar a;funcao inteiro f(){retorne 42;}inicio(){retorne f();}",42);
    char fonte[4096];unsigned n=0;n+=snprintf(fonte+n,sizeof fonte-n,"modelo limite{");
    for(unsigned i=0;i<64;i++)n+=snprintf(fonte+n,sizeof fonte-n,"estado s%u;",i);
    snprintf(fonte+n,sizeof fonte-n,"inicio s0;transicao s0->s63;transicao s63->s0;invariante estado==s0 ou estado==s63;}verificar limite;inicio(){retorne 42;}");
    rodar(fonte,42);assert(p.codigo.modelos[0].alcancaveis==2&&p.codigo.modelos[0].total==64);
    p_unidade u[]={{"/lib.lp","modelo a{estado x;inicio x;invariante verdadeiro;}verificar a;funcao inteiro f(){retorne 42;}"},{"/main.lp","usar \"lib.lp\";inicio(){retorne f();}"}};
    assert(p_compilar_unidades(&p.codigo,u,2,&d,true,true)&&p.codigo.total_modelos==1);
    puts("OK P modelos VM: BFS, contraexemplo mínimo, guardas, 64 estados, módulos e diagnósticos.");
}
