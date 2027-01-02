#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "p_emitir_x86.h"
size_t comprimento(const char *s){return strlen(s);}
void copiar_texto(char*d,const char*s,size_t cap){if(!cap)return;size_t n=strlen(s);if(n>=cap)n=cap-1;memcpy(d,s,n);d[n]=0;}
void brsh_escrever(const char *s){fputs(s,stdout);}
void brsh_linha(const char *s){puts(s);}
void brsh_numero(uint32_t n){printf("%u",n);}
static p_codigo p;
static uint8_t b[4096];
static p_erro_nativo e;
static unsigned n;
static void compilar(const char *fonte){
    assert(p_compilar_detalhado(&p,fonte,0,true));
}
static void falhar(void){
    unsigned antes=n=777;
    memset(b,0xa5,sizeof b);
    assert(!p_emitir_x86(&p,b,sizeof b,&n,&e)&&e.mensagem&&n==antes);
    for(unsigned i=0;i<sizeof b;i++)assert(b[i]==0xa5);
}
int main(void){
    compilar("inicio(){inteiro x=20;inteiro y=22;exibir(\"Resultado: \");exibir(x+y);retorne 0;}");
    if(!p_emitir_x86(&p,b,sizeof b,&n,&e)){fprintf(stderr,"%s linha %u\n",e.mensagem,e.linha);return 1;}
    assert(n>0&&n<=4096&&b[0]==0xfc);
    compilar("inicio(){inteiro i=0;inteiro soma=0;enquanto(i<7){soma+=i;i+=1;}se(soma==21){exibir(soma);}retorne 0;}");
    assert(p_emitir_x86(&p,b,sizeof b,&n,&e));
    printf("OK geração de código nativo P de %u bytes, com salto e variáveis.\n",n);
    const char *fun="funcao inteiro soma(inteiro a,inteiro b){retorne a+b;} inicio(){exibir(soma(20,22));retorne 0;}";
    compilar(fun);assert(p_emitir_x86(&p,b,sizeof b,&n,&e));
    compilar(fun);p.instrucoes[0].op=P_SALTO;p.instrucoes[0].arg=(int32_t)p.entrada;falhar();
    compilar(fun);p.funcoes[0].argumentos_celulas=99;falhar();
    compilar(fun);p.funcoes[0].retorno=P_TIPO_TEXTO;falhar();
    compilar(fun);p.instrucoes[p.entrada].op=P_CHAMAR;p.instrucoes[p.entrada].arg=99;falhar();
    compilar("funcao inteiro fat(inteiro n){se(n<=1){retorne 1;}retorne n*fat(n-1);} inicio(){exibir(fat(6));retorne 0;}");
    assert(p_emitir_x86(&p,b,sizeof b,&n,&e));
    puts("OK funções escalares, recursão, parâmetros e domínios inválidos.");
    compilar("inicio(){real x=1.25;exibir(x);retorne 0;}");
    assert(p_emitir_x86(&p,b,sizeof b,&n,&e));
    compilar("funcao real dobro(real x){retorne x*2;} inicio(){real x=dobro(1.25);exibir(x);exibir(raiz(4));retorne 0;}");
    assert(p_emitir_x86(&p,b,sizeof b,&n,&e));
    compilar("inicio(){real x=1.25;exibir(real_para_cadeia(x));retorne 0;}");
    falhar();
    compilar("inicio(){retorne 0;}");
    p.instrucoes[0].op=P_SALTO;p.instrucoes[0].arg=999999;falhar();
    p.instrucoes[0].op=P_DESCARTAR;p.instrucoes[0].arg=0;falhar();
    compilar("inicio(){retorne 0;}");
    memset(b,0xa5,sizeof b);n=777;assert(!p_emitir_x86(&p,b,2,&n,&e)&&n==777&&b[0]==0xa5);
    puts("OK backend nativo recusa cadeia dinâmica, salto/stack inválidos e limite de imagem sem publicar saída parcial.");
}
