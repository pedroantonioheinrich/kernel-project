#include "p_lexer.h"
#ifdef P_TESTE_I386
static __attribute__((noreturn)) void sair_teste(int c){__asm__ volatile("int $0x80"::"a"(1),"b"(c):"memory");__builtin_unreachable();}
#define assert(x) do{if(!(x))sair_teste((__LINE__%200)+1);}while(0)
#define puts(...) ((void)0)
#else
#include <assert.h>
#include <stdio.h>
#endif
static int letra(int c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_';}
static int digito(int c){return c>='0'&&c<='9';}
static int espaco(const char **pp){
    const char *p=*pp;
    for(;;){
        while(*p==' '||*p=='\t'||*p=='\r'||*p=='\n')p++;
        if(*p=='#'||(p[0]=='/'&&p[1]=='/')){while(*p&&*p!='\n')p++;}
        else if(p[0]=='/'&&p[1]=='*'){p+=2;while(*p&&!(p[0]=='*'&&p[1]=='/'))p++;if(!*p){*pp=p;return 0;}p+=2;}
        else{*pp=p;return 1;}
    }
}
static int casar(const char **pp,const char *s,int palavra){
    const char *p=*pp;while(*s&&*p==*s){s++;p++;}
    if(*s||(palavra&&(letra(*p)||digito(*p))))return 0;
    *pp=p;return 1;
}
static int nome(const char **pp,char *s){
    const char *p=*pp;unsigned n=0;
    if(!letra(*p))return 0;
    while(letra(*p)||digito(*p)){if(n==23){s[n]=0;*pp=p;return -1;}s[n++]=*p++;}
    s[n]=0;*pp=p;return 1;
}
static int numero(const char **pp,pl_u32 *v){
    const char *p=*pp;pl_u32 n=0;
    if(!digito(*p)){*v=0;return 0;}
    while(digito(*p)){pl_u32 d=(pl_u32)(*p++-'0');if(n>(2147483647u-d)/10){*v=n;*pp=p;return -1;}n=n*10+d;}
    *v=n;*pp=p;return 1;
}
static int decimal(const char *p){while(digito(*p))p++;return *p=='.'&&digito(p[1]);}
static pl_u32 seed=0x12345678;
static pl_u32 rand32(void){seed=seed*1664525u+1013904223u;return seed;}
static void comparar(const char *s){
    const char *a=s,*b=s;int x=p_lex_espaco(&a),y=espaco(&b);assert(x==y&&a==b);
    const char *tokens[]={"","inicio","inteiro","retorne","==","/","_","0","<=","real",0};
    for(unsigned i=0;tokens[i];i++)for(int p=0;p<2;p++){a=b=s;x=p_lex_casar(&a,tokens[i],p);y=casar(&b,tokens[i],p);assert(x==y&&a==b);}
    char n1[26],n2[26];for(unsigned i=0;i<26;i++)n1[i]=n2[i]=(char)0x7e;
    a=b=s;x=p_lex_nome(&a,n1+1);y=nome(&b,n2+1);assert(x==y&&a==b);
    for(unsigned i=0;i<26;i++)assert(n1[i]==n2[i]);
    pl_u32 v1=123,v2=123;a=b=s;x=p_lex_numero(&a,&v1);y=numero(&b,&v2);assert(x==y&&a==b&&v1==v2);
    assert(p_lex_decimal(s)==decimal(s));
}
int main(void){
    for(int c=-128;c<256;c++){assert(p_lex_letra(c)==letra(c));assert(p_lex_digito(c)==digito(c));}
    const char *testes[]={""," ",";","//","/*","/*/","/**/","/*x*/","/*a*//*b*/  #c\n\r\t inicio","//a\n#b\nfuncao","/","*","9","0","00000000000000000000000","2147483647","2147483648","21474836470","99999999999999999999999999","inicioX","inicio_","inicio0","inicio(","inteiro ","a1234567890123456789012","a12345678901234567890123","_","1.0",".3","0.","0.1","\xc3\xa9",0};
    for(unsigned i=0;testes[i];i++)comparar(testes[i]);
    char s[65];const char alfabeto[]=" //**#\n\r\tABCDEFGHIJKLMNOPQRSTUVWXYZ_01234567890123456789.<=aefgh";
    for(unsigned i=0;i<100000;i++){
        unsigned n=rand32()%64;
        for(unsigned j=0;j<n;j++)s[j]=alfabeto[(rand32()>>12)%(sizeof alfabeto-1)];
        s[n]=0;comparar(s);
        /* Concentra casos de números e nomes para testar limites. */
        n=rand32()%31;for(unsigned j=0;j<n;j++)s[j]=(char)('0'+((rand32()>>12)%10));s[n]=0;comparar(s);
        n=rand32()%35;for(unsigned j=0;j<n;j++)s[j]=(char)('a'+((rand32()>>12)%26));s[n]=0;comparar(s);
    }
    pl_u32 v=8;char nome_buf[24];assert(!p_lex_espaco(0)&&!p_lex_casar(0,"x",0)&&!p_lex_nome(0,nome_buf)&&!p_lex_numero(0,&v)&&v==8&&!p_lex_decimal(0));
    puts("OK Lexer Assembly: 300 mil fontes aleatórias, fronteiras, comentários, palavras, nomes, número e cursor; comparação diferencial.");
    return 0;
}
#ifdef P_TESTE_I386
void _start(void){sair_teste(main());}
#endif
