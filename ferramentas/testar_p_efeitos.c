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
    p_diagnostico d;
    const char *bom="funcao vazio aviso() efeitos io{exibir(\"ok\");}funcao vazio f() efeitos io{aviso();}inicio(){f();}";
    assert(p_compilar(&p.codigo,bom)&&p.codigo.funcoes[0].efeitos_reais==P_EFX_IO&&p.codigo.funcoes[1].efeitos_reais==P_EFX_IO);
    assert(!p_compilar_detalhado(&p.codigo,"funcao vazio antiga(){exibir(1);}funcao vazio f() efeitos nenhum{antiga();}inicio(){}",&d,false)&&strstr(d.mensagem,"EFX001")&&strstr(d.mensagem,"io"));
    assert(!p_compilar_detalhado(&p.codigo,"funcao vazio f() efeitos fs{exibir(1);}inicio(){}",&d,false)&&strstr(d.mensagem,"EFX001"));
    assert(!p_compilar_detalhado(&p.codigo,"funcao vazio f() efeitos magia{}inicio(){}",&d,false)&&strstr(d.mensagem,"EFX002"));
    assert(!p_compilar_detalhado(&p.codigo,"funcao vazio f() efeitos io,io{}inicio(){}",&d,false)&&strstr(d.mensagem,"EFX002"));
    assert(!p_compilar_detalhado(&p.codigo,"funcao vazio f() efeitos nenhum,io{}inicio(){}",&d,false)&&strstr(d.mensagem,"EFX002"));
    assert(p_compilar(&p.codigo,"funcao inteiro f(inteiro n) efeitos nenhum{retorne n+1;}inicio(){retorne f(41);}"));
    assert(p_compilar(&p.codigo,"funcao vazio a() efeitos io{b();}funcao vazio b() efeitos io{exibir(1);a();}inicio(){}"));
    assert(!p_compilar_detalhado(&p.codigo,"funcao vazio a() efeitos nenhum{b();}funcao vazio b(){exibir(1);a();}inicio(){}",&d,false)&&strstr(d.mensagem,"EFX001"));
    p_unidade u[]={{"/biblioteca.lp","funcao vazio gravar() efeitos fs{escrever_arquivo(\"a.txt\",\"a\");}"},{"/principal.lp","usar \"biblioteca.lp\";\nfuncao vazio f() efeitos nenhum{gravar();}inicio(){}"}};
    assert(!p_compilar_unidades(&p.codigo,u,2,&d,false,true)&&!strcmp(d.arquivo,"/principal.lp")&&d.linha==2&&strstr(d.mensagem,"fs"));
    u[1].fonte="usar \"biblioteca.lp\";funcao vazio f() efeitos fs{gravar();}inicio(){}";
    assert(p_compilar_unidades(&p.codigo,u,2,&d,true,true));
    assert(!p_compilar_detalhado(&p.codigo,"funcao inteiro f() efeitos nenhum{retorne agora();}inicio(){}",&d,false)&&strstr(d.mensagem,"relogio"));
    assert(!p_compilar_detalhado(&p.codigo,"funcao vazio f() efeitos relogio{esperar(10);}inicio(){}",&d,false)&&strstr(d.mensagem,"hardware"));
    memset(&p,0,sizeof p);
    assert(p_compilar(&p.codigo,"inicio(){inteiro t=agora();esperar(100);inteiro d=agora()-t;inteiro a=aleatorio();inteiro b=aleatorio();se(d>=100&&a>=0&&b>=0&&a!=b){retorne 42;}retorne 0;}"));
    p.pc=p.codigo.entrada;p.info.estado=PROG_EXECUTANDO;
    unsigned espera=0;
    for(unsigned i=0;i<1000&&p.info.estado==PROG_EXECUTANDO;i++){
        unsigned passos=p.info.passos;bool dormindo=p.dormindo;p_passo(&p);
        if(dormindo&&p.dormindo){assert(p.info.passos==passos);espera++;}
    }
    assert(espera>0&&p.info.estado==PROG_FINALIZADO&&p.info.retorno==42);
    puts("OK P efeitos: transitivos, módulos, recursão, compatibilidade, relógio, espera sem passos e pseudoaleatório.");
}
