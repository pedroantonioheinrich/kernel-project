#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "p_real.h"
size_t comprimento(const char *s){return strlen(s);}
void copiar_texto(char *d,const char *s,size_t cap){if(!cap)return;size_t n=strlen(s);if(n>=cap)n=cap-1;memcpy(d,s,n);d[n]=0;}
void numero_texto(uint32_t n,char *s){snprintf(s,12,"%u",n);}
int main(void){
    int32_t a,b,r;char s[20];
    assert(p_real_ler("214748.3647",&r)&&r==INT32_MAX);
    assert(p_real_ler("-214748,3648",&r)&&r==INT32_MIN);
    p_real_texto(r,s);assert(!strcmp(s,"-214748.3648"));
    assert(!p_real_ler("214748.3648",&r));
    assert(!p_real_ler("214749",&r));
    assert(!p_real_ler("1.00001",&r));
    assert(!p_real_ler("1..0",&r));assert(!p_real_ler("nada",&r));
    assert(p_real_ler(" -1,25 ",&a)&&a==-12500);
    assert(p_real_ler("3.5",&b)&&b==35000);
    assert(p_real_calcular('+',a,b,&r)&&r==22500);
    assert(p_real_calcular('-',a,b,&r)&&r==-47500);
    assert(p_real_calcular('*',a,b,&r)&&r==-43750);
    assert(p_real_calcular('/',a,b,&r)&&r==-3571);
    p_real_texto(r,s);assert(!strcmp(s,"-0.3571"));
    assert(p_real_de_inteiro(120,&r)&&r==1200000);
    assert(!p_real_de_inteiro(214749,&r));
    assert(!p_real_calcular('/',a,0,&r));
    assert(!p_real_calcular('+',INT32_MAX,1,&r));
    assert(!p_real_calcular('-',INT32_MIN,1,&r));
    assert(!p_real_calcular('*',INT32_MAX,INT32_MAX,&r));
    assert(!p_real_calcular('/',INT32_MIN,1,&r));
    assert(p_real_calcular('*',INT32_MIN,10000,&r)&&r==INT32_MIN);
    assert(p_real_calcular('/',INT32_MIN,10000,&r)&&r==INT32_MIN);
    p_real_texto(0,s);assert(!strcmp(s,"0.0"));
    p_real_texto(1,s);assert(!strcmp(s,"0.0001"));
    p_real_texto(123450,s);assert(!strcmp(s,"12.345"));
    /* Propriedade para pares pseudoaleatórios: referência int64 hosted. */
    uint32_t seed=42;
    for(unsigned i=0;i<10000;i++){
        seed=seed*1664525u+1013904223u;a=(int32_t)seed;
        seed=seed*1664525u+1013904223u;b=(int32_t)seed;if(!b)b=1;
        int64_t ref=(int64_t)a*b/10000;
        bool ok=ref>=INT32_MIN&&ref<=INT32_MAX;
        assert(p_real_calcular('*',a,b,&r)==ok);if(ok)assert(r==ref);
        ref=(int64_t)a*10000/b;ok=ref>=INT32_MIN&&ref<=INT32_MAX;
        assert(p_real_calcular('/',a,b,&r)==ok);if(ok)assert(r==ref);
    }
    puts("OK real decimal: limites, operações, 10000 pares de referência, entrada e formatação.");
}
