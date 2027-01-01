#include <stdio.h>
#include "abi.h"
#include "lp_gc.h"
#include "p_json.h"
static void falha(int r){
    const char *s=r==P_JSON_INVALIDO?"JSON001: documento invalido":r==P_JSON_AUSENTE?"JSON002: campo ou indice ausente":
        r==P_JSON_TIPO?"JSON003: tipo de recipiente incompativel":r==P_JSON_DUPLICADO?"JSON004: chave ambigua duplicada":"JSON005: texto contem NUL ou excede limite";
    printf("%s\n",s);sistema_sair(1);
}
static char *resultado(const char *s,int r){
    if(r<0)falha(r);
    char *v=lp_gc_duplicar_texto(s);if(!v)falha(P_JSON_TEXTO);return v;
}
bool json_valido(const char *doc){return p_json_valido(doc);}
int json_tamanho(const char *doc){int r=p_json_tamanho(doc);if(r<0)falha(r);return r;}
bool json_existe(const char *doc,const char *chave){
    int r=p_json_campo(doc,chave,0,0);
    if(r==P_JSON_AUSENTE)return false;
    if(r<0)falha(r);
    return true;
}
char *json_obter(const char *doc,const char *chave){char b[512];int r=p_json_campo(doc,chave,b,sizeof b);return resultado(b,r);}
char *json_indice(const char *doc,int indice){char b[512];int r=indice<0?P_JSON_AUSENTE:p_json_indice(doc,(unsigned)indice,b,sizeof b);return resultado(b,r);}
