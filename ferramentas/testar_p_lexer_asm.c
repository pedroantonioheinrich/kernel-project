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
static int texto(const char **pp,char *out,pl_u32 cap,pl_u32 *n){
    const char *p=*pp;*n=0;if(!cap)return -1;
    while(*p&&*p!='"'){
        char c=*p++;
        if(c==92){c=*p;if(!c){*pp=p;return -3;}p++;
            if(c=='n')c=10;else if(c=='t')c=9;else if(c!=92&&c!='"'){*pp=p;return -2;}}
        if(*n+1>=cap){*pp=p;return -1;}
        out[(*n)++]=c;
    }
    if(!*p){*pp=p;return 0;}out[*n]=0;*pp=p+1;return 1;
}
static pl_u32 posicao(const char *s,const char *p){
    pl_u32 l=1,c=1;for(;s<p&&*s;s++){if(*s==10){l++;c=1;}else c++;}
    return (l&65535u)|(c<<16);
}
static int numero_sinal(const char **pp,pl_u32 *v,int neg){
    const char *p=*pp;pl_u32 n=0,lim=neg?2147483648u:2147483647u;
    if(!digito(*p)){*v=0;return 0;}
    while(digito(*p)){pl_u32 d=(pl_u32)(*p++-'0');if(n>(lim-d)/10){*v=n;*pp=p;return -1;}n=n*10+d;}
    *v=neg?0u-n:n;*pp=p;return 1;
}
static int literal_num(const char **pp,char *out,int flags){
    const char *p=*pp;unsigned n=0;int r=1;
    if(!digito(*p))return 0;
    if(flags&1)out[n++]='-';
    while(digito(*p)){if(n==31){*pp=p;return -1;}out[n++]=*p++;}
    if(*p=='.'&&digito(p[1])){
        if(!(flags&2)){*pp=p;return -2;}
        if(n==31){*pp=p;return -1;}
        out[n++]=*p++;r=2;
        while(digito(*p)){if(n==31){*pp=p;return -1;}out[n++]=*p++;}
    }
    *pp=p;out[n]=0;return r;
}
static void comparar_num(const char *s){
    for(int flags=0;flags<4;flags++){
        const char *a=s,*b=s;char x[34],y[34];for(unsigned j=0;j<34;j++)x[j]=y[j]=(char)0x7e;
        int u=p_lex_literal_num(&a,x+1,flags),v=literal_num(&b,y+1,flags);assert(a==b&&u==v);
        for(unsigned j=0;j<34;j++)assert(x[j]==y[j]);
        pl_u32 nx=999,ny=999;a=b=s;u=p_lex_numero_sinal(&a,&nx,flags&1);v=numero_sinal(&b,&ny,flags&1);
        assert(a==b&&u==v&&nx==ny);
    }
}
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
static void comparar_texto(const char *s,unsigned cap){
    const char *a=s,*b=s;char x[66],y[66];for(unsigned j=0;j<66;j++)x[j]=y[j]=(char)0x7e;
    pl_u32 nx=999,ny=999;
    int u=p_lex_texto(&a,x+1,cap,&nx),v=texto(&b,y+1,cap,&ny);
    assert(a==b&&u==v&&nx==ny);
    for(unsigned j=0;j<66;j++)assert(x[j]==y[j]);
    for(const char *p=s;*p;p++)assert(p_lex_posicao(s,p)==posicao(s,p));
    const char *e=s;while(*e)e++;assert(p_lex_posicao(s,e)==posicao(s,e));
}
static int iguais24(const char *a,const char *b){
    for(unsigned i=0;i<24;i++){if(a[i]!=b[i])return 0;if(!a[i])return 1;}return 0;
}
static void testar_tabelas(void){
    const char *nomes[]={"inicio","usar","registro","funcao","efeitos","blood","test","prover","afirmar","mover","emprestar","modelo","estado","transicao","quando","invariante","verificar","inteiro","real","texto","cadeia","logico","vazio","constante","exibir","ler","retorne","retorno","se","senao","enquanto","sempre","para","de","ate","escolha","caso","padrao","pare","continue","verdadeiro","falso","e","ou","nao",0};
    for(unsigned j=0;nomes[j];j++)assert(p_lex_reservada(nomes[j]));
    assert(!p_lex_reservada("INICIO")&&!p_lex_reservada("iniciox")&&!p_lex_reservada("")&&!p_lex_reservada(0));
    struct registro{char nome[24];pl_u32 dado[3];} tabela[32];
    char alvo[24];
    for(unsigned i=0;i<100000;i++){
        unsigned n=rand32()%33;
        for(unsigned j=0;j<n;j++){unsigned k=rand32()%24;for(unsigned a=0;a<k;a++)tabela[j].nome[a]=(char)('a'+((rand32()>>12)%5));tabela[j].nome[k]=0;}
        if(n&&(i&1)){unsigned j=rand32()%n;for(unsigned a=0;a<24;a++){alvo[a]=tabela[j].nome[a];if(!alvo[a])break;}}
        else{unsigned k=rand32()%24;for(unsigned a=0;a<k;a++)alvo[a]=(char)('a'+((rand32()>>12)%5));alvo[k]=0;}
        int prim=-1,ult=-1;for(unsigned j=0;j<n;j++)if(iguais24(tabela[j].nome,alvo)){if(prim<0)prim=(int)j;ult=(int)j;}
        assert(p_lex_buscar_nome(tabela,n,sizeof tabela[0],alvo,0)==prim);
        assert(p_lex_buscar_nome(tabela,n,sizeof tabela[0],alvo,1)==ult);
        int reserv=0;for(unsigned j=0;nomes[j];j++)if(iguais24(nomes[j],alvo))reserv=1;
        assert(p_lex_reservada(alvo)==reserv);
    }
    for(unsigned j=0;j<24;j++)tabela[0].nome[j]=alvo[j]='x';
    assert(p_lex_buscar_nome(tabela,1,sizeof tabela[0],alvo,0)==-1);
    assert(p_lex_buscar_nome(tabela,257,sizeof tabela[0],"x",0)==-1&&p_lex_buscar_nome(tabela,1,23,"x",0)==-1);
}
static void testar_emissao(void){
    pl_u32 a[34],b[34];
    for(unsigned j=0;j<100000;j++){
        for(unsigned i=0;i<34;i++)a[i]=b[i]=rand32();
        pl_emissao e={rand32(),rand32(),rand32(),rand32()%300};
        pl_u32 n=rand32()%10,m=n,lim=rand32()%9;
        int r=p_front_emitir(a+1,&n,lim,&e),esperado=-1;
        if(m<lim&&e.unidade<=255){esperado=(int)m;b[1+4*m]=e.op;b[2+4*m]=e.arg;b[3+4*m]=e.pos;b[4+4*m]=e.unidade;m++;}
        assert(r==esperado&&n==m);
        for(unsigned i=0;i<34;i++)assert(a[i]==b[i]);
        pl_u32 ind=rand32()%10,alvo=rand32();
        /* Para corrigir, usado deve estar dentro dos oito registros reais. */
        if(n>8)n=8;
        r=p_front_corrigir(a+1,n,ind,alvo);
        if(ind<n)b[2+4*ind]=alvo;
        assert(r==(ind<n));
        for(unsigned i=0;i<34;i++)assert(a[i]==b[i]);
    }
    pl_u32 n=0;pl_emissao e={1,2,3,0};
    assert(p_front_emitir(a,&n,65537,&e)==-1&&n==0&&p_front_corrigir(a,65537,0,1)==0);
}
static void testar_backend(void){
    unsigned char a[70],b[70],fonte[64];
    for(unsigned j=0;j<100000;j++){
        for(unsigned k=0;k<70;k++)a[k]=b[k]=(unsigned char)rand32();
        for(unsigned k=0;k<64;k++)fonte[k]=(unsigned char)rand32();
        pl_u32 usados=rand32()%70,n=usados,cap=rand32()%65,len=rand32()%65;
        int ok=n<=cap&&len<=cap-n;
        if(ok){for(unsigned k=0;k<len;k++)b[3+n+k]=fonte[k];n+=len;}
        assert(p_x86_anexar(a+3,&usados,cap,fonte,len)==ok&&usados==n);
        for(unsigned k=0;k<70;k++)assert(a[k]==b[k]);
        pl_u32 pos=rand32()%70,value=rand32();
        /* O chamador fornece extensão real do buffer, máximo64. */
        if(n>64)n=64;
        ok=n>=4&&pos<=n-4;
        if(ok)for(unsigned k=0;k<4;k++)b[3+pos+k]=(unsigned char)(value>>(8*k));
        assert(p_x86_fix32(a+3,n,pos,value)==ok);
        for(unsigned k=0;k<70;k++)assert(a[k]==b[k]);
    }
    pl_u32 n=0;assert(p_x86_anexar(a,&n,64,0,0)&&!n);
    assert(!p_x86_anexar(a,&n,32769,fonte,1)&&!n);
    assert(!p_x86_anexar(a,&n,64,0,1)&&!n&&!p_x86_fix32(a,64,0xffffffffu,1));
}
int main(void){
    testar_tabelas();testar_emissao();testar_backend();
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
    const char alfabeto_texto[]={34,92,'n','t','x','a',10,(char)0xc3,(char)0xa7,0};
    for(unsigned i=0;i<100000;i++){
        unsigned n=rand32()%64;for(unsigned j=0;j<n;j++)s[j]=alfabeto_texto[(rand32()>>12)%9];s[n]=0;
        comparar_texto(s,rand32()%65);
    }
    const char nums[]="0123456789..";
    for(unsigned i=0;i<100000;i++){unsigned n=rand32()%64;for(unsigned j=0;j<n;j++)s[j]=nums[(rand32()>>12)%12];s[n]=0;comparar_num(s);}
    comparar_num("2147483647");comparar_num("2147483648");comparar_num("2147483649");comparar_num("1..2");comparar_num("1.25");comparar_num("0000000000000000000000000000000.1");
    comparar_texto("abc",0);comparar_texto("\"resto",1);
    comparar_texto("a\"resto",1);comparar_texto("a\"resto",2);
    pl_u32 v=8;char nome_buf[24];assert(!p_lex_espaco(0)&&!p_lex_casar(0,"x",0)&&!p_lex_nome(0,nome_buf)&&!p_lex_numero(0,&v)&&v==8&&!p_lex_decimal(0));
    assert(!p_lex_texto(0,nome_buf,24,&v)&&v==8&&p_lex_posicao(0,0)==0x10001);
    puts("OK Lexer Assembly: 300 mil fontes + 100 mil textos + 100 mil numéricos + 100 mil tabelas de nomes + 100 mil emissões + 100 mil blocos/relocalizações, escapes, posição e capacidade; comparação diferencial dual ABI.");
    return 0;
}
#ifdef P_TESTE_I386
void _start(void){sair_teste(main());}
#endif
