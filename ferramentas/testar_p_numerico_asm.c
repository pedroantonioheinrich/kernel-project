/* Oráculo de desenvolvimento: nunca incluído no kernel. */
#ifndef P_TESTE_I386
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#endif
#include "p_real.h"
#include "p_alu_op.h"
#ifdef P_TESTE_I386
static __attribute__((noreturn)) void sair_teste(int c){__asm__ volatile("int $0x80"::"a"(1),"b"(c):"memory");__builtin_unreachable();}
#define assert(x) do{if(!(x))sair_teste((__LINE__%200)+1);}while(0)
#define fprintf(...) ((void)0)
#define puts(...) ((void)0)
int strcmp(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return (unsigned char)*a-(unsigned char)*b;}
#endif
bool ref_real_ler(const char*,int32_t*);
bool ref_real_de_inteiro(int32_t,int32_t*);
bool ref_real_calcular(char,int32_t,int32_t,int32_t*);
bool ref_real_raiz(int32_t,int32_t*);
bool ref_real_potencia(int32_t,int32_t,int32_t*);
int32_t ref_real_arredondar(int32_t);
void ref_real_texto(int32_t,char[20]);

static int32_t aleatorio(uint32_t *s){*s=*s*1664525u+1013904223u;return (int32_t)*s;}
static void verificar(int op,int32_t a,int32_t b){
    int status=PA_OK;
    int64_t ref=0;
    switch(op){
    case PA_SOMA:ref=(int64_t)a+b;break;
    case PA_SUB:ref=(int64_t)a-b;break;
    case PA_MUL:ref=(int64_t)a*b;break;
    case PA_DIV:if(!b)status=PA_ZERO;else ref=(a==INT32_MIN&&b==-1)?2147483648LL:a/b;break;
    case PA_MOD:if(!b)status=PA_ZERO;else ref=(a==INT32_MIN&&b==-1)?0:a%b;break;
    case PA_NEG:ref=-(int64_t)a;break;
    case PA_ABS:ref=a<0?-(int64_t)a:a;break;
    case PA_NAO:ref=!a;break;
    case PA_BOOL:ref=!!a;break;
    case PA_EQ:ref=a==b;break;
    case PA_NE:ref=a!=b;break;
    case PA_LT:ref=a<b;break;
    case PA_GT:ref=a>b;break;
    case PA_LE:ref=a<=b;break;
    case PA_GE:ref=a>=b;break;
    default:status=PA_INVALIDO;break;
    }
    if(status==PA_OK&&(ref<INT32_MIN||ref>INT32_MAX))status=PA_OVERFLOW;
    int32_t r=0x13579246;
    assert(p_alu_exec(op,a,b,&r)==status);
    assert(r==(status==PA_OK?(int32_t)ref:0x13579246));
}
#define COMPARE(call,refcall) do {int32_t x=0x13579246,y=x;bool ok=(call),ok2=(refcall);if(ok!=ok2||x!=y){fprintf(stderr,"P divergência linha %d, a=%d b=%d x=%d y=%d status=%d/%d\n",__LINE__,a,b,x,y,ok,ok2);return 1;}}while(0)
int main(void){
    static const int ops[]={PA_SOMA,PA_SUB,PA_MUL,PA_DIV,PA_MOD,PA_NEG,PA_ABS,PA_NAO,PA_BOOL,PA_EQ,PA_NE,PA_LT,PA_GT,PA_LE,PA_GE,99};
    static const int32_t fronteiras[]={INT32_MIN,INT32_MIN+1,-10000,-5000,-1,0,1,4999,5000,10000,INT32_MAX-1,INT32_MAX};
    int32_t a=0,b=0;
    for(unsigned i=0;i<sizeof fronteiras/sizeof *fronteiras;i++)for(unsigned j=0;j<sizeof fronteiras/sizeof *fronteiras;j++)
        for(unsigned k=0;k<sizeof ops/sizeof *ops;k++)verificar(ops[k],fronteiras[i],fronteiras[j]);
    const char *textos[]={""," ","-","+","214748.3647","214748.3648","-214748,3648","-214748,3649","-0","-.4",".0001","12.","12,","00000001.10","1.00000","1..2","1 a","\t+12,345\n","1e3","214749","9999999999999999999",NULL};
    for(unsigned i=0;i<sizeof textos/sizeof *textos;i++)COMPARE(p_real_ler(textos[i],&x),ref_real_ler(textos[i],&y));
    assert(!p_real_de_inteiro(0,NULL)&&!p_real_calcular('+',1,2,NULL)&&!p_real_raiz(1,NULL)&&!p_real_potencia(1,2,NULL));
    assert(p_alu_exec(PA_SOMA,1,2,NULL)==PA_INVALIDO);
    uint32_t seed=0x5a47b321;
    for(unsigned i=0;i<25000;i++){
        a=aleatorio(&seed);b=aleatorio(&seed);
        for(unsigned k=0;k<sizeof ops/sizeof *ops;k++)verificar(ops[k],a,b);
        for(int flags=1;flags<=3;flags++){
            int64_t x=flags&1?a:(int64_t)a*10000,y=flags&2?b:(int64_t)b*10000;
            for(int op=PA_EQ;op<=PA_GE;op++){
                int32_t z=99;
                int ref=op==PA_EQ?x==y:op==PA_NE?x!=y:op==PA_LT?x<y:op==PA_GT?x>y:op==PA_LE?x<=y:x>=y;
                assert(p_alu_comparar_misto(op,a,b,flags,&z)==PA_OK&&z==ref);
            }
        }
        for(const char *op="+-*/?";*op;op++)COMPARE(p_real_calcular(*op,a,b,&x),ref_real_calcular(*op,a,b,&y));
        COMPARE(p_real_de_inteiro(a,&x),ref_real_de_inteiro(a,&y));
        COMPARE(p_real_raiz(a,&x),ref_real_raiz(a,&y));
        int32_t e=b%36;
        COMPARE(p_real_potencia(a,e,&x),ref_real_potencia(a,e,&y));
        /* Casos em que potência cabe, inclusive negativos e subunidade. */
        int32_t pequeno=a%20001;
        COMPARE(p_real_potencia(pequeno,e,&x),ref_real_potencia(pequeno,e,&y));
        assert(p_real_arredondar(a)==ref_real_arredondar(a));
        char s[20],r[20];p_real_texto(a,s);ref_real_texto(a,r);assert(!strcmp(s,r));
        COMPARE(p_real_ler(s,&x),ref_real_ler(s,&y));
    }
    puts("OK P Assembly: 400 mil operações inteiras, 450 mil comparações mistas, 25 mil pares reais, todas as APIs e resultados em falha.");
}

#ifdef P_TESTE_I386
void _start(void){sair_teste(main());}
#endif
