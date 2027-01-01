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
    rodar("inicio(){cadeia s=\"ação\";se(tamanho_caracteres(s)==4&&trecho_texto(s,1,2)==\"çã\"&&contem_texto(s,\"ão\")){retorne cadeia_para_inteiro(\"42\");}retorne 0;}",42);
    rodar("inicio(){cadeia s=substituir_texto(\"FURYA OS OS\",\"OS\",\"P\");se(minusculo(s)==\"furya p p\"&&maiusculo(\"furya\")==\"FURYA\"&&cadeia_para_real(\"8.5\")==8.5){retorne 42;}retorne 0;}",42);
    rodar("inicio(){cadeia s=\"Furya OS\";para(inteiro i=0;i<200;i++){cadeia t=substituir_texto(s,\"OS\",inteiro_para_cadeia(i));}se(trecho_texto(s,0,5)==\"Furya\"){retorne 42;}retorne 0;}",42);assert(p.coletas>0);
    rodar("inicio(){se(maiusculo(\"ação café órgão\")==\"AÇÃO CAFÉ ÓRGÃO\"&&minusculo(\"AÇÃO CAFÉ ÓRGÃO\")==\"ação café órgão\"){retorne 42;}retorne 0;}",42);
    rodar("inicio(){cadeia s=aparar_texto(\"  café  \");se(s==\"café\"&&comeca_com(s,\"ca\")&&termina_com(s,\"fé\")&&repetir_texto(\"ã\",3)==\"ããã\"){retorne 42;}retorne 0;}",42);
    rodar("inicio(){cadeia s=\"a,,b,\";se(contar_partes(s,\",\")==4&&parte_texto(s,\",\",1)==\"\"&&parte_texto(s,\",\",2)==\"b\"&&parte_texto(s,\",\",3)==\"\"){retorne 42;}retorne 0;}",42);
    rodar("inicio(){se(contar_partes(\"\",\"x\")==1&&parte_texto(\"açbçc\",\"ç\",1)==\"b\"&&repetir_texto(\"\",2147483647)==\"\"&&comeca_com(\"\",\"\")&&termina_com(\"x\",\"\")){retorne 42;}retorne 0;}",42);
    falhar("inicio(){exibir(parte_texto(\"a\",\"x\",1));}");
    falhar("inicio(){exibir(contar_partes(\"a\",\"\"));}");
    falhar("inicio(){exibir(repetir_texto(\"á\",256));}");
    falhar("inicio(){exibir(repetir_texto(\"x\",-1));}");
    falhar("inicio(){retorne cadeia_para_inteiro(\"2147483648\");}");
    falhar("inicio(){exibir(cadeia_para_real(\"invalido\"));}");
    falhar("inicio(){exibir(trecho_texto(\"abc\",2,3));}");
    falhar("inicio(){exibir(substituir_texto(\"abc\",\"\",\"x\"));}");
    rodar("inicio(){se(trecho_texto(\"abc\",3,0)==\"\"&&cadeia_para_inteiro(\"-2147483648\")==-2147483647-1){retorne 42;}retorne 0;}",42);
    char longo[750];strcpy(longo,"inicio(){exibir(maiusculo(\"");size_t n=strlen(longo);memset(longo+n,'a',600);strcpy(longo+n+600,"\"));}");falhar(longo);
    strcpy(longo,"inicio(){exibir(trecho_texto(\"");n=strlen(longo);memset(longo+n,'a',600);strcpy(longo+n+600,"\",0,1));}");falhar(longo);
    puts("OK P texto: UTF-8, conversões, divisão, caixa PT-BR, substituição, coleta e limites.");
}
