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
static void falhar(const char *fonte){
    memset(&p,0,sizeof p);assert(p_compilar(&p.codigo,fonte));p.pc=p.codigo.entrada;p.info.estado=PROG_EXECUTANDO;
    while(p.info.estado==PROG_EXECUTANDO)p_passo(&p);
    assert(p.info.estado==PROG_FALHOU);
}
int main(void){
    rodar("inicio(){cadeia d=\"{\\\"nome\\\":\\\"Furya\\\",\\\"itens\\\":[10,20,42]}\";cadeia v=json_obter(d,\"itens\");se(json_valido(d)&&json_existe(d,\"nome\")&&json_tamanho(v)==3&&json_obter(d,\"nome\")==\"Furya\"){retorne cadeia_para_inteiro(json_indice(v,2));}retorne 0;}",42);
    rodar("funcao inteiro f() efeitos nenhum{cadeia d=\"{\\\"a\\\":null}\";se(json_existe(d,\"a\")&&!json_existe(d,\"b\")&&json_obter(d,\"a\")==\"null\"){retorne 42;}retorne 0;}inicio(){retorne f();}",42);
    rodar("inicio(){se(!json_valido(\"[1,]\")&&json_valido(\"\\\"ok\\\"\")){retorne 42;}retorne 0;}",42);
    rodar("inicio(){cadeia d=\"{\\\"a\\\":\\\"x\\\\ny\\\"}\";se(tamanho_texto(json_obter(d,\"a\"))==3){retorne 42;}retorne 0;}",42);
    falhar("inicio(){exibir(json_obter(\"{}\",\"x\"));}");
    falhar("inicio(){exibir(json_indice(\"[0]\",1));}");
    falhar("inicio(){exibir(json_tamanho(\"1\"));}");
    falhar("inicio(){exibir(json_obter(\"{\\\"a\\\":1,\\\"a\\\":2}\",\"a\"));}");
    puts("OK P JSON VM: objetos, vetores, strings, efeitos puros, inexistência e diagnósticos.");
}
