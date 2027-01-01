/* Oráculo da implementação C anterior, exclusivamente para testes diferenciais. */
#define p_real_ler ref_real_ler
#define p_real_de_inteiro ref_real_de_inteiro
#define p_real_calcular ref_real_calcular
#define p_real_raiz ref_real_raiz
#define p_real_potencia ref_real_potencia
#define p_real_arredondar ref_real_arredondar
#define p_real_texto ref_real_texto
#include "p_real.h"

static bool digito(char c){return c>='0'&&c<='9';}
static bool espaco(char c){return c==' '||c=='\t'||c=='\n'||c=='\r';}
static bool caber(int64_t n,int32_t *r){
    if(n<INT32_MIN||n>INT32_MAX)return false;
    *r=(int32_t)n;return true;
}
bool p_real_ler(const char *s,int32_t *valor){
    if(!s||!valor)return false;
    while(espaco(*s))s++;
    bool negativo=*s=='-';if(*s=='-'||*s=='+')s++;
    uint32_t parte=0,frac=0,casas=0,n=0;
    while(digito(*s)){
        unsigned d=(unsigned)(*s++-'0');
        if(parte>(214748u-d)/10u)return false;
        parte=parte*10u+d;n++;
    }
    if(*s=='.'||*s==','){
        s++;
        while(digito(*s)){
            if(casas==4)return false;
            frac=frac*10u+(unsigned)(*s++-'0');casas++;n++;
        }
    }
    if(!n)return false;
    while(espaco(*s))s++;
    if(*s)return false;
    while(casas++<4)frac*=10u;
    uint32_t bruto=parte*P_REAL_ESCALA+frac;
    if(bruto>(negativo?2147483648u:2147483647u))return false;
    *valor=negativo?(int32_t)(0u-bruto):(int32_t)bruto;return true;
}
bool p_real_de_inteiro(int32_t n,int32_t *valor){
    return valor&&caber((int64_t)n*P_REAL_ESCALA,valor);
}
/* Divisão longa por deslocamentos: não depende de __divdi3/libgcc no i386.
 * Numerador máximo é 2^62 e denominador ocupa até 32 bits. */
static uint64_t dividir_u(uint64_t n,uint32_t d){
    uint64_t r=0;uint32_t rem=0;
    for(int bit=63;bit>=0;bit--){
        uint64_t proximo=((uint64_t)rem<<1)|((n>>(unsigned)bit)&1u);
        if(proximo>=d){proximo-=d;r|=1ull<<(unsigned)bit;}
        rem=(uint32_t)proximo;
    }
    return r;
}
static int64_t dividir(int64_t n,int32_t d){
    bool neg=(n<0)!=(d<0);
    uint64_t nn=n<0?0ull-(uint64_t)n:(uint64_t)n;
    uint32_t dd=d<0?0u-(uint32_t)d:(uint32_t)d;
    uint64_t q=dividir_u(nn,dd);
    return neg?-(int64_t)q:(int64_t)q;
}
bool p_real_calcular(char op,int32_t a,int32_t b,int32_t *valor){
    if(!valor)return false;
    switch(op){
        case '+':return caber((int64_t)a+b,valor);
        case '-':return caber((int64_t)a-b,valor);
        case '*':return caber(dividir((int64_t)a*b,P_REAL_ESCALA),valor);
        case '/':return b&&caber(dividir((int64_t)a*P_REAL_ESCALA,b),valor);
        default:return false;
    }
}
void p_real_texto(int32_t n,char saida[20]){
    char *s=saida;
    uint32_t a=n<0?0u-(uint32_t)n:(uint32_t)n;
    if(n<0)*s++='-';
    uint32_t inteiro=a/P_REAL_ESCALA,frac=a%P_REAL_ESCALA;
    char b[12];unsigned k=0;
    do{b[k++]=(char)('0'+inteiro%10u);inteiro/=10u;}while(inteiro);
    while(k)*s++=b[--k];
    *s++='.';
    unsigned escala=1000;
    do{
        *s++=(char)('0'+frac/escala);
        frac%=escala;escala/=10;
    }while(escala&&frac);
    *s=0;
}

bool p_real_raiz(int32_t n,int32_t *valor){
    if(!valor||n<0)return false;
    uint64_t alvo=(uint64_t)(uint32_t)n*P_REAL_ESCALA;
    uint32_t lo=0,hi=4634096u;
    while(lo<hi){
        uint32_t meio=lo+(hi-lo+1u)/2u;
        if((uint64_t)meio*meio<=alvo)lo=meio;else hi=meio-1u;
    }
    *valor=(int32_t)lo;return true;
}
bool p_real_potencia(int32_t n,int32_t exp,int32_t *valor){
    if(!valor||exp<-31||exp>31)return false;
    if(exp<0){if(!p_real_calcular('/',P_REAL_ESCALA,n,&n))return false;exp=-exp;}
    int32_t r=P_REAL_ESCALA;
    while(exp){
        if(exp&1&&!p_real_calcular('*',r,n,&r))return false;
        exp>>=1;if(exp&&!p_real_calcular('*',n,n,&n))return false;
    }
    *valor=r;return true;
}
int32_t p_real_arredondar(int32_t n){
    int32_t q=n/P_REAL_ESCALA,r=n%P_REAL_ESCALA;
    if(r>=P_REAL_ESCALA/2)q++;else if(r<=-P_REAL_ESCALA/2)q--;
    return q;
}
