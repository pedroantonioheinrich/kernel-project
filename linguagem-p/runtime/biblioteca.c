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
int cadeia_para_inteiro(const char *s){
    if(!s)goto invalido;
    while(*s==' '||*s=='\t')s++;
    bool neg=*s=='-';if(*s=='-'||*s=='+')s++;
    unsigned n=0;uint32_t valor=0,lim=neg?2147483648u:2147483647u;
    while(*s>='0'&&*s<='9'){
        unsigned d=(unsigned)(*s++-'0');if(valor>(lim-d)/10u)goto invalido;
        valor=valor*10u+d;n++;
    }
    while(*s==' '||*s=='\t')s++;
    if(!n||*s)goto invalido;
    return neg?(int32_t)(0u-valor):(int32_t)valor;
invalido:
    printf("P: conversao de cadeia invalida ou fora do limite.\n");sistema_sair(1);return 0;
}
/* Mesma gramática/limites da conversão fixa da VM (4 casas, sinal e vírgula).
   O resultado ELF é double, mas a entrada aceita é equivalente. */
double cadeia_para_real(const char *s){
    if(!s)goto invalido;
    while(*s==' '||*s=='\t'||*s=='\n'||*s=='\r')s++;
    bool neg=*s=='-';if(*s=='-'||*s=='+')s++;
    uint32_t parte=0,frac=0,casas=0,n=0;
    while(*s>='0'&&*s<='9'){
        unsigned d=(unsigned)(*s++-'0');if(parte>(214748u-d)/10u)goto invalido;
        parte=parte*10u+d;n++;
    }
    if(*s=='.'||*s==','){
        s++;
        while(*s>='0'&&*s<='9'){
            if(casas==4)goto invalido;
            frac=frac*10u+(unsigned)(*s++-'0');casas++;n++;
        }
    }
    if(!n)goto invalido;
    while(*s==' '||*s=='\t'||*s=='\n'||*s=='\r')s++;
    if(*s)goto invalido;
    while(casas++<4)frac*=10u;
    uint32_t bruto=parte*10000u+frac;
    if(bruto>(neg?2147483648u:2147483647u))goto invalido;
    /* i386/x87: materializar double para evitar excesso de precisão na comparação com literais. */
    volatile double convertido=neg?-(double)bruto/10000.0:(double)bruto/10000.0;
    return convertido;
invalido:
    printf("P: conversao real invalida ou fora do limite.\n");sistema_sair(1);return 0;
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
