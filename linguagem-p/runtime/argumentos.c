#include <stdio.h>
#include <string.h>
#include "abi.h"
#include "lp_gc.h"
extern int furya_lp_em_teste(void);
#define MAX 9u
#define BYTES 96u
static char itens[MAX][BYTES];
static unsigned n;
static int inicializado;
static void falha(const char *texto){printf("P ARG: %s.\n",texto);sistema_sair(1);}
static void ler_argumentos(void){
    if(inicializado)return;
    char b[SISTEMA_ARGUMENTOS_MAX+1];
    int32_t t=sistema_argumentos(b,sizeof b);
    if(t<0||(uint32_t)t>SISTEMA_ARGUMENTOS_MAX||b[t])falha("Linha de argumentos invalida");
    const char *linha=b;
    while(*linha){
        while(*linha==' '||*linha=='\t')linha++;
        if(!*linha)break;
        if(n==MAX)falha("Limite de 9 argumentos");
        unsigned tam=0;char aspas=0,*dest=itens[n];
        while(*linha&&(aspas||(*linha!=' '&&*linha!='\t'))){
            char ch=*linha++;
            if(ch=='\\'&&aspas!='\''){if(!*linha)falha("Escape incompleto");ch=*linha++;}
            else if(ch=='\''||ch=='"'){
                if(!aspas){aspas=ch;continue;}
                if(aspas==ch){aspas=0;continue;}
            }
            if(tam+1>=BYTES)falha("Argumento acima de 95 bytes");
            dest[tam++]=ch;
        }
        if(aspas)falha("Aspas incompletas");
        dest[tam]=0;n++;
    }
    inicializado=1;
}
int quantidade_argumentos(void){if(furya_lp_em_teste())return 0;ler_argumentos();return (int)n;}
char *argumento(int indice){
    const char *s="";char nome[SISTEMA_NOME_MAX];
    if(furya_lp_em_teste()){if(indice!=0)falha("Indice de argumento invalido");}
    else{
        ler_argumentos();
        if(indice<0||(unsigned)indice>n)falha("Indice de argumento invalido");
        if(indice==0){int32_t t=sistema_nome_processo(nome,sizeof nome);if(t<0)falha("Nome indisponivel");s=nome;}
        else s=itens[(unsigned)indice-1];
    }
    char *r=lp_gc_duplicar_texto(s);if(!r)falha("Memoria insuficiente");return r;
}
