#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ambiente.h"
size_t comprimento(const char *s){return strlen(s);}
void copiar_texto(char *d,const char *s,size_t cap){if(cap){size_t n=strlen(s);if(n>=cap)n=cap-1;memcpy(d,s,n);d[n]=0;}}
int main(void){
    ambiente_processo a={0};assert(!ambiente_nome_valido("1X"));assert(!ambiente_nome_valido("X-Y"));assert(!ambiente_nome_valido(""));
    assert(ambiente_definir(&a,"EMPTY",""));assert(ambiente_obter(&a,"EMPTY")&&!strcmp(ambiente_obter(&a,"EMPTY"),""));
    assert(!ambiente_obter(&a,"MISSING"));
    char valor[97];memset(valor,'x',96);valor[96]=0;assert(!ambiente_definir(&a,"LONGO",valor));valor[95]=0;
    assert(ambiente_definir(&a,"LONGO",valor));assert(strlen(ambiente_obter(&a,"LONGO"))==95);
    ambiente_processo copia=a;assert(ambiente_definir(&a,"LONGO","novo"));assert(strlen(ambiente_obter(&copia,"LONGO"))==95);
    for(unsigned i=a.n;i<AMBIENTE_MAX;i++){char nome[32];snprintf(nome,sizeof nome,"V%u",i);assert(ambiente_definir(&a,nome,"ok"));}
    assert(a.n==AMBIENTE_MAX&&!ambiente_definir(&a,"EXTRA","valor"));
    assert(ambiente_definir(&a,"EMPTY","mudou")&&!strcmp(ambiente_obter(&a,"EMPTY"),"mudou"));
    puts("OK ambiente host: limites, nomes, valores vazios, atualização, snapshot e rejeição de excesso.");
}
