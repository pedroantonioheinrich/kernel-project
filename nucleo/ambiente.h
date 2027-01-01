#ifndef AMBIENTE_FURYA_H
#define AMBIENTE_FURYA_H
#include "comum.h"
#define AMBIENTE_MAX 27u
#define AMBIENTE_NOME 32u
#define AMBIENTE_VALOR 96u
typedef struct {char nome[AMBIENTE_NOME],valor[AMBIENTE_VALOR];} ambiente_variavel;
typedef struct {unsigned n;ambiente_variavel itens[AMBIENTE_MAX];} ambiente_processo;

static inline bool ambiente_nome_valido(const char *s){
    if(!s||!*s)return false;
    unsigned i=0;for(;s[i];i++){
        char c=s[i];
        if(i>=AMBIENTE_NOME-1||!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_'||(i&&c>='0'&&c<='9')))return false;
    }return true;
}
static inline const char *ambiente_obter(const ambiente_processo *a,const char *nome){
    if(!a||a->n>AMBIENTE_MAX||!ambiente_nome_valido(nome))return 0;
    for(unsigned i=0;i<a->n;i++)if(!strcmp(a->itens[i].nome,nome))return a->itens[i].valor;
    return 0;
}
static inline bool ambiente_definir(ambiente_processo *a,const char *nome,const char *valor){
    if(!a||a->n>AMBIENTE_MAX||!ambiente_nome_valido(nome)||!valor||comprimento(valor)>=AMBIENTE_VALOR)return false;
    unsigned i=0;for(;i<a->n;i++)if(!strcmp(a->itens[i].nome,nome))break;
    if(i==a->n){if(i==AMBIENTE_MAX)return false;a->n++;}
    copiar_texto(a->itens[i].nome,nome,AMBIENTE_NOME);copiar_texto(a->itens[i].valor,valor,AMBIENTE_VALOR);return true;
}
#endif
