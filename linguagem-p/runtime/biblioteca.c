/* Biblioteca padrão P adaptada à ABI Furya. Matemática real via x87 do usuário. */
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "abi.h"
#include "biblioteca_padrao.h"
#include "lp_gc.h"

char *lp_juntar(const char *a,const char *b){char *s=lp_gc_concatenar_texto(a,b);if(!s){printf("P: memória insuficiente para cadeia.\n");sistema_sair(1);}return s;}
void ligar(int pino){printf("Simulação LED %d ON\n",pino);}
void desligar(int pino){printf("Simulação LED %d OFF\n",pino);}
extern int furya_lp_em_teste(void);
void esperar(int ms){
    if(ms<0||ms>600000){printf("P RTC: esperar exige 0 a 600000 ms.\n");sistema_sair(1);}
    if(furya_lp_em_teste())return;
    while(ms>0){uint32_t p=(uint32_t)ms/10u+((uint32_t)ms%10u!=0u);if(p>1000)p=1000;sistema_dormir(p);ms-=(int)(p*10u);}
}
void lp_exibir_alerta(const char *s){printf("ALERTA: %s\n",s?s:"");}
double ler_numero(void){double r=0;scanf("%lf",&r);return r;}
extern int furya_lp_ler_linha(char *s);
void ler_dados(char **dest){if(dest){char s[SISTEMA_CONSOLE_MAX+1];furya_lp_ler_linha(s);*dest=lp_gc_duplicar_texto(s);if(!*dest)sistema_sair(1);}}
size_t tamanho_texto(const char *s){return s?strlen(s):0;}
int valor_absoluto(int n){if(n==INT32_MIN){printf("P: inteiro fora do limite.\n");sistema_sair(1);}return n<0?-n:n;}
double raiz(double x){
    if(x<0.0){printf("P: raiz de número negativo.\n");sistema_sair(1);}
    double r;__asm__ volatile("fsqrt":"=t"(r):"0"(x));return r;
}
double potencia(double x,int e){
    bool negativo=e<0;uint32_t n=negativo?0u-(uint32_t)e:(uint32_t)e;double r=1.0;
    while(n){if(n&1u)r*=x;n>>=1;if(n)x*=x;}
    if(negativo&&r==0.0){printf("P: divisão por zero.\n");sistema_sair(1);}
    return negativo?1.0/r:r;
}
int arredondar(double x){
    if(x>2147483647.0||x< -2147483648.0||x!=x){printf("P: arredondamento fora do limite.\n");sistema_sair(1);}
    if(x>=2147483646.5)return INT32_MAX;
    if(x<=-2147483647.5)return INT32_MIN;
    return (int)(x>=0?x+0.5:x-0.5);
}
char *inteiro_para_cadeia(int n){char b[24];snprintf(b,sizeof b,"%d",n);return lp_gc_duplicar_texto(b);}
char *real_para_cadeia(double n){char b[64];snprintf(b,sizeof b,"%g",n);return lp_gc_duplicar_texto(b);}
void lp_verificar_refinamento(double v,double minimo,double maximo,const char *nome,int linha){
    if(!(v>=minimo&&v<=maximo)){
        printf("REF001: %s fora de %g..%g (linha %d)\n",nome?nome:"valor",minimo,maximo,linha);sistema_sair(1);
    }
}

double lp_refinar_valor(double valor,double minimo,double maximo,const char *nome,int linha){
    lp_verificar_refinamento(valor,minimo,maximo,nome,linha);return valor;
}


char *ambiente(const char *nome){
    char buf[SISTEMA_AMBIENTE_VALOR_MAX+1];
    int32_t n=sistema_ambiente(nome,buf,sizeof buf);
    if(n<0){if(n!=-2)printf("P AMBIENTE: consulta invalida (%d).\n",n);return lp_gc_duplicar_texto("");}
    return lp_gc_duplicar_texto(buf);
}
