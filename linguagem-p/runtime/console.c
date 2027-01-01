/* Formatação limitada do runtime P, sem libc nem saída do host. */
#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include "abi.h"

typedef struct {char *buf;size_t cap,n;} escritor;
static void caractere(escritor *e,char c){if(e->cap&&e->n<e->cap-1)e->buf[e->n]=c?c:'?';e->n++;}
static void texto(escritor *e,const char *s){if(!s)s="(nulo)";while(*s)caractere(e,*s++);}
static void natural(escritor *e,uint32_t n,unsigned base,bool maiusculo){
    const char *hex=maiusculo?"0123456789ABCDEF":"0123456789abcdef";char b[32];unsigned k=0;
    do{b[k++]=hex[n%base];n/=base;}while(n);
    while(k)caractere(e,b[--k]);
}
static void inteiro(escritor *e,int32_t n){if(n<0){caractere(e,'-');natural(e,0u-(uint32_t)n,10,false);}else natural(e,(uint32_t)n,10,false);}
static void real(escritor *e,double x,char modo,unsigned precisao){
    if(x!=x){texto(e,"NaN");return;}
    if(x>1.7976931348623157e308||x< -1.7976931348623157e308){texto(e,x<0?"-Inf":"Inf");return;}
    if(x<0){caractere(e,'-');x=-x;}
    if(precisao>8)precisao=8;
    bool cientifico=modo=='e'||modo=='E'||(modo=='g'&&x!=0.0&&(x<0.0001||x>=1000000.0));
    // Números muito grandes não podem converter diretamente a uint32_t.
    if(x>=1000000000.0)cientifico=true;
    int expo=0;
    if(cientifico&&x!=0.0){
        while(x>=10.0&&expo<309){x/=10.0;expo++;}
        while(x<1.0&&expo>-324){x*=10.0;expo--;}
    }
    uint32_t antes=(uint32_t)x,escala=1;for(unsigned i=0;i<precisao;i++)escala*=10u;
    uint32_t depois=(uint32_t)((x-antes)*(double)escala+0.5);
    if(depois>=escala){depois=0;antes++;if(cientifico&&antes==10){antes=1;expo++;}}
    natural(e,antes,10,false);
    char fracao[8];unsigned n=precisao;for(unsigned i=precisao;i;i--){fracao[i-1]=(char)('0'+depois%10);depois/=10;}
    if(modo=='g')while(n&&fracao[n-1]=='0')n--;
    if(n){caractere(e,'.');for(unsigned i=0;i<n;i++)caractere(e,fracao[i]);}
    if(cientifico){caractere(e,modo=='E'?'E':'e');caractere(e,expo<0?'-':'+');unsigned u=expo<0?(unsigned)(-expo):(unsigned)expo;if(u<10)caractere(e,'0');natural(e,u,10,false);}
}
static int formatar(char *buf,size_t cap,const char *fmt,va_list ap){
    escritor e={buf,cap,0};
    while(*fmt){
        char c=*fmt++;if(c!='%'){caractere(&e,c);continue;}
        if(*fmt=='%'){fmt++;caractere(&e,'%');continue;}
        bool longa=false;unsigned precisao=6;
        // O gerador original usa os formatos básicos; limites explícitos
        // evitam leitura de argumentos arbitrários por especificadores desconhecidos.
        if(*fmt=='.'){fmt++;precisao=0;while(*fmt>='0'&&*fmt<='9'){if(precisao<100)precisao=precisao*10u+(unsigned)(*fmt-'0');fmt++;}}
        if(*fmt=='l'){longa=true;fmt++;}
        c=*fmt;if(!c)break;fmt++;
        if(c=='s')texto(&e,va_arg(ap,const char*));
        else if(c=='d'||c=='i')inteiro(&e,longa?(int32_t)va_arg(ap,long):(int32_t)va_arg(ap,int));
        else if(c=='u'||c=='x'||c=='X'||c=='o')natural(&e,longa?(uint32_t)va_arg(ap,unsigned long):va_arg(ap,unsigned),c=='o'?8:c=='u'?10:16,c=='X');
        else if(c=='p'){texto(&e,"0x");natural(&e,(uint32_t)(uintptr_t)va_arg(ap,void*),16,false);}
        else if(c=='c')caractere(&e,(char)va_arg(ap,int));
        else if(c=='g'||c=='f'||c=='e'||c=='E')real(&e,va_arg(ap,double),c,precisao);
        else {texto(&e,"[formato indisponível]");break;}
    }
    if(cap)buf[e.n<cap?e.n:cap-1]=0;
    return (int)e.n;
}
int snprintf(char *destino,size_t cap,const char *fmt,...){
    va_list ap;va_start(ap,fmt);int r=formatar(destino,cap,fmt,ap);va_end(ap);return r;
}
int printf(const char *fmt,...){
    static char buf[4097];va_list ap;va_start(ap,fmt);int r=formatar(buf,sizeof buf,fmt,ap);va_end(ap);
    unsigned n=r<0?0:(unsigned)r;if(n>=sizeof buf)n=sizeof buf-1;
    for(unsigned i=0;i<n;){unsigned k=n-i;if(k>256)k=256;if(sistema_escrever(buf+i,k)!=(int32_t)k)return -1;i+=k;}
    return r;
}
extern int furya_lp_em_teste(void);
int furya_lp_ler_linha(char *s){
    if(furya_lp_em_teste()){printf("P ENTRADA: entrada interativa proibida em blood test.\n");sistema_sair(1);}
    int32_t r=sistema_console_abrir();
    if(r<0){printf("P ENTRADA: terminal ocupado (%d).\n",r);sistema_sair(1);}
    do{r=sistema_console_ler(s,SISTEMA_CONSOLE_MAX+1);if(r==-11)sistema_dormir(5);}while(r==-11);
    if(r<0){sistema_console_fechar();printf("P ENTRADA: cancelada (%d).\n",r);sistema_sair(r==-125?130:1);}
    return (int)r;
}
static const char *pular_branco(const char *s){while(*s==' '||*s=='\t')s++;return s;}
static bool numero_usuario(const char *s,bool real,double *v){
    s=pular_branco(s);bool neg=*s=='-';if(*s=='-'||*s=='+')s++;
    double n=0,casas=0.1;unsigned dig=0;bool fracao=false;
    while(*s){
        if(real&&(*s=='.'||*s==',')&&!fracao){fracao=true;s++;continue;}
        if(*s<'0'||*s>'9')break;
        unsigned d=(unsigned)(*s++-'0');dig++;
        if(fracao){n+=(double)d*casas;casas*=0.1;}else{
            if(n>1.0e307)return false;
            n=n*10.0+d;
        }
    }
    if(!dig||*pular_branco(s)||n>1.7976931348623157e308||(!real&&n>(neg?2147483648.0:2147483647.0)))return false;
    *v=neg?-n:n;return true;
}
int scanf(const char *fmt,...){
    bool real=!strcmp(fmt,"%lf");
    if(!real&&strcmp(fmt,"%d")){printf("P ENTRADA: formato nao suportado.\n");sistema_sair(1);}
    char s[SISTEMA_CONSOLE_MAX+1];double n;
    for(;;){furya_lp_ler_linha(s);if(numero_usuario(s,real,&n))break;printf("P ENTRADA: numero invalido. Tente novamente.\n");}
    va_list ap;va_start(ap,fmt);
    if(real)*va_arg(ap,double*)=n;else *va_arg(ap,int*)=(int)n;
    va_end(ap);return 1;
}
void exit(int status){sistema_sair(status);}
void _exit(int status){sistema_sair(status);}
int rand(void){
    static uint32_t estado;
    if(!estado)estado=sistema_tempo()^sistema_pid()^0x8a7953abu;
    estado^=estado<<13;estado^=estado>>17;estado^=estado<<5;
    return (int)(estado&0x7fffffffu);
}
