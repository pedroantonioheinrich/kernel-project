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
    rodar("inicio(){se(cor_rgb(255,0,0)==16711680&&cor_rgb(0,255,0)==65280){retorne 42;}retorne 0;}",42);
    rodar("blood test sem{afirmar(grafico_abrir()==-13);afirmar(grafico_limpar(0)==-13);afirmar(grafico_retangulo(1,2,3,4,0)==-13);afirmar(grafico_texto(0,0,0,\"teste\")==-13);afirmar(grafico_apresentar()==-13);afirmar(grafico_tecla()==-13);afirmar(grafico_fechar()==-13);afirmar(grafico_linha(0,0,1,1,0)==-13);afirmar(grafico_circulo(0,0,1,0)==-13);afirmar(grafico_clique()==-13);afirmar(grafico_ponteiro()==-13);}inicio(){retorne 42;}",42);
    falhar("inicio(){exibir(cor_rgb(256,0,0));}");
    p_diagnostico d;assert(!p_compilar_detalhado(&p.codigo,"funcao inteiro f() efeitos nenhum{retorne grafico_abrir();}inicio(){}",&d,false)&&strstr(d.mensagem,"EFX001"));
    assert(!p_compilar(&p.codigo,"inicio(){grafico_retangulo(1,2,3,4);}"));
    const char *caminho;const char *ex=programa_exemplo("grafico-p",&caminho);assert(ex&&p_compilar(&p.codigo,ex));
    assert(p_compilar(&p.codigo,programa_exemplo("grafico-eventos",&caminho)));
    assert(p_compilar(&p.codigo,programa_exemplo("jogo-velha",&caminho)));assert(p.codigo.tamanho>512&&p.codigo.tamanho<=P_COD_MAX);
    puts("OK P gráfico host: RGB, assinatura, exemplo, efeito io e blood sem tocar UI.");
}
