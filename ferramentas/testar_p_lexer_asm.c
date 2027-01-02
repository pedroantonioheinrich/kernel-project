#ifndef P_TESTE_I386
#define _GNU_SOURCE
#endif
#include "p_lexer.h"
#ifdef P_TESTE_I386
static __attribute__((noreturn)) void sair_teste(int c){__asm__ volatile("int $0x80"::"a"(1),"b"(c):"memory");__builtin_unreachable();}
#define assert(x) do{if(!(x))sair_teste((__LINE__%200)+1);}while(0)
#define puts(...) ((void)0)
#else
#include <assert.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>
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
static void testar_relocacoes(void){
    pl_relocacao a[10],b[10];unsigned char *pa=(unsigned char *)a,*pb=(unsigned char *)b;
    for(unsigned rodada=0;rodada<100000;rodada++){
        for(unsigned k=0;k<sizeof a;k++)pa[k]=pb[k]=(unsigned char)rand32();
        pl_u32 usados=rand32()%10,n=usados,cap=rand32()%9,codigo=rand32()%33000;
        pl_relocacao_entrada r={rand32()%34000,rand32()%70000,rand32()%3};
        int ok=n<cap&&codigo<=32768&&codigo>=4&&r.pos<=codigo-4&&r.alvo<=65535&&r.absoluto<=1;
        if(ok)b[1+n++]=(pl_relocacao){(__UINT16_TYPE__)r.pos,(__UINT16_TYPE__)r.alvo,(unsigned char)r.absoluto,0};
        assert(p_x86_registrar(a+1,&usados,cap,codigo,&r)==ok&&usados==n);
        for(unsigned k=0;k<sizeof a;k++)assert(pa[k]==pb[k]);
    }
    pl_u32 n=0;pl_relocacao_entrada r={0,65535,1};
    assert(p_x86_registrar(a,&n,1,4,&r)&&n==1&&a[0].alvo==65535&&a[0].absoluto==1&&!a[0].reservado);
    assert(!p_x86_registrar(a,&n,1,4,&r)&&n==1);
    n=0;assert(!p_x86_registrar(a,&n,4097,4,&r)&&!n);
    assert(!p_x86_registrar(a,&n,1,3,&r)&&!n);
    assert(!p_x86_registrar(a,&n,1,32769,&r)&&!n);
    assert(!p_x86_registrar(a,&n,1,4,0)&&!n);
}
typedef struct {const char *tok;unsigned familia,codigo,palavra;} op_esperado;
static const op_esperado ops_lex[]={
    {"*",0,1,0},{"/",0,2,0},{"%",0,3,0},{"+",1,4,0},{"-",1,5,0},
    {"==",2,6,0},{"!=",2,7,0},{"<=",2,8,0},{">=",2,9,0},{"<",2,10,0},{">",2,11,0},
    {"&&",3,12,0},{"e",3,12,1},{"E",3,12,1},{"||",4,13,0},{"ou",4,13,1},{"OU",4,13,1},
    {"++",5,14,0},{"--",5,15,0},{"+=",5,16,0},{"-=",5,17,0},{"*=",5,18,0},{"/=",5,19,0},{"%=",5,20,0},{"=",5,21,0}
};
static int operar(const char **p,unsigned familia){
    for(unsigned i=0;i<sizeof ops_lex/sizeof ops_lex[0];i++){
        const op_esperado *r=&ops_lex[i];
        if(r->familia==familia&&casar(p,r->tok,(int)r->palavra))return (int)r->codigo;
    }return 0;
}
typedef struct {int v[8],op[7];unsigned n,leu,operou,combinou,consultou,falha_leitura,preparou;int erro;} ctx_bin;
static int cb_ler(void *p){
    ctx_bin *c=p;assert(c->leu<c->n);
    if(c->leu==c->falha_leitura)c->erro=1;
    return c->v[c->leu++];
}
static int cb_op(void *p){ctx_bin *c=p;return c->operou+1<c->n?c->op[c->operou++]:-1;}
static int cb_combinar(void *p,int a,int b,int op){
    ctx_bin *c=p;c->combinou++;
    return (a*37+b*13+op*19)%10007;
}
static int cb_continuar(void *p){ctx_bin *c=p;c->consultou++;return !c->erro;}
static int cb_preparar(void *p,int a,int op){
    ctx_bin *c=p;assert(c->leu==c->combinou+1&&c->preparou==c->combinou);
    c->preparou++;return (a*7+op*17)%10007;
}
static void testar_expressoes(void){
    const char alfabeto[]="*/%+-=!<>|&eEoOuU_123abc ";
    char s[12];
    for(unsigned i=0;i<100000;i++){
        unsigned n=rand32()%11;
        for(unsigned j=0;j<n;j++)s[j]=alfabeto[(rand32()>>12)%(sizeof alfabeto-1)];
        s[n]=0;
        if(i&1){
            const char *tok=ops_lex[(rand32()>>12)%(sizeof ops_lex/sizeof ops_lex[0])].tok;
            unsigned j=0;while(tok[j]){s[j]=tok[j];j++;}if(j>n)s[j]=0;
        }
        unsigned g=(rand32()>>12)%7;const char *a=s,*b=s;
        assert(p_lex_operador(&a,g)==operar(&b,g)&&a==b);
    }
    /* Bytes arbitrários, inclusive NUL na primeira/segunda posição,
       100 mil lexemas de atribuição focais com cauda sintética. */
    for(unsigned i=0;i<100000;i++){
        unsigned n=rand32()%7;
        for(unsigned j=0;j<n;j++)s[j]=(char)((rand32()>>12)&255);
        s[n]=0;
        if(i&1){const char *tok=ops_lex[17+((rand32()>>12)%8)].tok;
            unsigned j=0;while(tok[j]){s[j]=tok[j];j++;}if(j>n)s[j]=0;}
        const char *a=s,*b=s;
        assert(p_lex_operador(&a,5)==operar(&b,5)&&a==b);
    }
    const char *atrib[]={"","=","==","++","--","+=","-=","*=","/=","%=","+","-","*","/","%","!","++=","+ =","+\0="," x",0};
    for(unsigned i=0;atrib[i];i++){const char *a=atrib[i],*b=a;assert(p_lex_operador(&a,5)==operar(&b,5)&&a==b);}
    const pl_parse_cadeia r={cb_ler,cb_op,cb_combinar,cb_continuar,0};
    for(unsigned i=0;i<100000;i++){
        ctx_bin a={0};a.n=1+(rand32()>>8)%8;
        for(unsigned j=0;j<a.n;j++)a.v[j]=(int)((rand32()>>8)%10007);
        for(unsigned j=0;j+1<a.n;j++)a.op[j]=(int)((rand32()>>8)%11);
        a.falha_leitura=(rand32()>>8)%10;ctx_bin b=a;
        int esperado=cb_ler(&b);
        while(cb_continuar(&b)){int op=cb_op(&b);if(op<0)break;int v=cb_ler(&b);esperado=cb_combinar(&b,esperado,v,op);}
        assert(p_parse_binarios(&a,&r)==esperado);
        assert(a.leu==b.leu&&a.operou==b.operou&&a.combinou==b.combinou&&a.consultou==b.consultou&&a.erro==b.erro);
    }
    const pl_parse_cadeia q={cb_ler,cb_op,cb_combinar,cb_continuar,cb_preparar};
    for(unsigned i=0;i<100000;i++){
        ctx_bin a={0};a.n=1+(rand32()>>8)%8;
        for(unsigned j=0;j<a.n;j++)a.v[j]=(int)((rand32()>>8)%10007);
        for(unsigned j=0;j+1<a.n;j++)a.op[j]=(int)((rand32()>>8)%11);
        a.falha_leitura=(rand32()>>8)%10;ctx_bin b=a;
        int esperado=cb_ler(&b);
        while(cb_continuar(&b)){int op=cb_op(&b);if(op<0)break;op=cb_preparar(&b,esperado,op);int v=cb_ler(&b);esperado=cb_combinar(&b,esperado,v,op);}
        assert(p_parse_binarios(&a,&q)==esperado);
        assert(a.leu==b.leu&&a.operou==b.operou&&a.combinou==b.combinou&&a.consultou==b.consultou&&a.preparou==b.preparou&&a.erro==b.erro);
    }
    ctx_bin a={0};pl_parse_cadeia sem={0};
    assert(!p_lex_operador(0,0)&&p_parse_binarios(0,&r)==-1&&p_parse_binarios(&a,0)==-1&&p_parse_binarios(&a,&sem)==-1);
}
static void testar_lacos(void){
    pl_laco a[10],b[10];pl_u32 pa[66],pb[66];
    for(unsigned i=0;i<100000;i++){
        for(unsigned j=0;j<10;j++){pl_u32 inicio=(rand32()>>8)%4?rand32()%65537:(pl_u32)-1;a[j]=b[j]=(pl_laco){inicio,rand32()%65};}
        pl_u32 n=rand32()%10,m=n,pares=rand32()%67,primeiro=rand32()%67,p=pares;
        pl_u32 ini=(i%4)?rand32()%66000:(pl_u32)-1;
        int ok=m<8&&primeiro<=64&&(ini<=65536||ini==(pl_u32)-1);
        if(ok)b[1+m++]=(pl_laco){ini,primeiro};
        assert(p_front_laco_abrir(a+1,&n,ini,primeiro)==ok&&n==m);
        for(unsigned j=0;j<10;j++)assert(a[j].inicio==b[j].inicio&&a[j].primeiro==b[j].primeiro);
        int cont=-1;
        if(m<=8)for(unsigned j=m;j;j--){if(b[j].inicio!=(pl_u32)-1){cont=b[j].inicio<=65536?(int)b[j].inicio:-1;break;}}
        assert(p_front_laco_continue(a+1,n)==cont);
        if(i%2==0&&m&&m<=8)primeiro=b[m].primeiro;
        ok=m>0&&m<=8&&p<=64&&primeiro<=p&&b[m].primeiro==primeiro;
        if(ok){b[m--]=(pl_laco){0,0};p=primeiro;}
        assert(p_front_laco_fechar(a+1,&n,&pares,primeiro)==ok&&n==m&&pares==p);
        for(unsigned j=0;j<10;j++)assert(a[j].inicio==b[j].inicio&&a[j].primeiro==b[j].primeiro);
        for(unsigned j=0;j<66;j++)pa[j]=pb[j]=rand32();
        pl_u32 idx=rand32()%66000;ok=p<64&&idx<=65535;
        if(ok)pb[1+p++]=idx;
        assert(p_front_pare_anexar(pa+1,&pares,idx)==ok&&pares==p);
        for(unsigned j=0;j<66;j++)assert(pa[j]==pb[j]);
    }
    assert(!p_front_laco_abrir(0,0,0,0)&&p_front_laco_continue(0,0)==-1&&!p_front_laco_fechar(0,0,0,0)&&!p_front_pare_anexar(0,0,0));
}
static void testar_corrigir_lista(void){
    pl_u32 a[66],b[66],lista[64];
    for(unsigned i=0;i<100000;i++){
        for(unsigned k=0;k<66;k++)a[k]=b[k]=rand32();
        pl_u32 usados=rand32()%17,n=rand32()%65,alvo=rand32()%18;
        int ok=alvo<=usados;
        for(unsigned j=0;j<n;j++){lista[j]=(i&1)&&usados?(rand32()>>8)%usados:(rand32()>>8)%18;if(lista[j]>=usados)ok=0;}
        if(ok)for(unsigned j=0;j<n;j++)b[2+lista[j]*4]=alvo;
        assert(p_front_corrigir_lista(a+1,usados,lista,n,alvo)==ok);
        for(unsigned j=0;j<66;j++)assert(a[j]==b[j]);
    }
    assert(!p_front_corrigir_lista(a,16,0,1,1)&&!p_front_corrigir_lista(a,16,lista,65,1)&&p_front_corrigir_lista(a,16,0,0,16));
}
static int inteiro_ref(const char *s,__INT32_TYPE__ *v){
    while(*s==' '||*s=='\t')s++;
    int neg=*s=='-';if(*s=='-'||*s=='+')s++;
    unsigned n=0;pl_u32 x=0,lim=neg?2147483648u:2147483647u;
    while(*s>='0'&&*s<='9'){
        unsigned d=(unsigned)(*s++-'0');if(x>(lim-d)/10u)return 0;x=x*10u+d;n++;
    }
    while(*s==' '||*s=='\t')s++;
    if(!n||*s)return 0;
    *v=(__INT32_TYPE__)(neg?0u-x:x);return 1;
}
static int logico_ref(const char *s,__INT32_TYPE__ *v){
    while(*s==' '||*s=='\t')s++;
    char buf[64];unsigned n=0;while(*s&&n<63){char c=*s++;buf[n++]=c>='A'&&c<='Z'?(char)(c+32):c;}
    if(*s)return 0;
    while(n&&(buf[n-1]==' '||buf[n-1]=='\t'))n--;
    buf[n]=0;
    const char *t[]={"0","1","falso","verdadeiro"};
    for(unsigned j=0;j<4;j++){unsigned i=0;while(buf[i]&&buf[i]==t[j][i])i++;if(!buf[i]&&!t[j][i]){*v=j&1;return 1;}}
    return 0;
}
static void comparar_entrada(const char *s){
    __INT32_TYPE__ a=0x12345678,b=0x12345678;
    assert(p_vm_entrada_inteiro(s,&a)==inteiro_ref(s,&b)&&a==b);
    a=b=0x12345678;
    assert(p_vm_entrada_logica(s,&a)==logico_ref(s,&b)&&a==b);
}
static void testar_entrada(void){
    const char *casos[]={""," ","+","-","-2147483648","-2147483649","2147483647","2147483648","+0000000000000000000000001"," -0\t"," - 1 ","1\n","  VERDADEIRO\t","FALSO","falsoX","1","0","verdadeiro falso","verdadeiro\n",0};
    for(unsigned i=0;casos[i];i++)comparar_entrada(casos[i]);
    const char alfabeto[]=" \t+-0123456789FfAaLlSsOoVvEeRrDdIi\r\n";
    char s[64];
    for(unsigned i=0;i<100000;i++){
        unsigned n=rand32()%63;
        if(i%4==0){for(unsigned j=0;j<n;j++)s[j]=alfabeto[(rand32()>>8)%(sizeof alfabeto-1)];s[n]=0;}
        else if(i%4==1){n=rand32()%18;s[0]=" +- "[rand32()>>30];for(unsigned j=1;j<=n;j++)s[j]=(char)('0'+(rand32()>>8)%10);s[n+1]=0;}
        else {const char *t=(i&1)?"verdadeiro":"falso";unsigned j=0;s[j++]=' ';for(unsigned k=0;t[k];k++)s[j++]=(rand32()>>31)?(char)(t[k]-32):t[k];s[j++]='\t';if((rand32()>>29)==0)s[j++]='x';s[j]=0;}
        comparar_entrada(s);
    }
    __INT32_TYPE__ z=55;assert(!p_vm_entrada_inteiro(0,&z)&&!p_vm_entrada_logica(0,&z)&&z==55);
    assert(!p_vm_entrada_inteiro("42",0)&&!p_vm_entrada_logica("falso",0));
}
/* Oráculo calcula valor escalar e compara largura mínima, independente
 * das quatro restrições de byte de continuação do decoder Assembly. */
static unsigned utf8_ref(const unsigned char *s,unsigned n){
    if(!s||!n)return 0;
    unsigned k=1,x=s[0],minimo=0;
    if(x<128)return 1;
    if((x&0xe0)==0xc0){k=2;x&=31;minimo=128;}
    else if((x&0xf0)==0xe0){k=3;x&=15;minimo=2048;}
    else if((x&0xf8)==0xf0){k=4;x&=7;minimo=65536;}
    else return 0;
    if(n<k)return 0;
    for(unsigned i=1;i<k;i++){if((s[i]&0xc0)!=0x80)return 0;x=(x<<6)|(s[i]&63);}
    return x<minimo||x>0x10ffff||(x>=0xd800&&x<=0xdfff)?0:k;
}
static unsigned utf8_codificar(unsigned x,unsigned char *s){
    if(x<128){s[0]=(unsigned char)x;return 1;}
    if(x<2048){s[0]=0xc0|(x>>6);s[1]=0x80|(x&63);return 2;}
    if(x<65536){s[0]=0xe0|(x>>12);s[1]=0x80|((x>>6)&63);s[2]=0x80|(x&63);return 3;}
    s[0]=0xf0|(x>>18);s[1]=0x80|((x>>12)&63);s[2]=0x80|((x>>6)&63);s[3]=0x80|(x&63);return 4;
}
static void testar_utf8(void){
    unsigned char s[4];
    for(unsigned x=0;x<=0x10ffff;x++){
        unsigned k=utf8_codificar(x,s);
        unsigned esperado=x>=0xd800&&x<=0xdfff?0:k;
        assert(p_vm_utf8_passo((const char*)s,k)==esperado);
        for(unsigned n=0;n<k;n++)assert(!p_vm_utf8_passo((const char*)s,n));
    }
    for(unsigned i=0;i<65536;i++){
        s[0]=i>>8;s[1]=i;s[2]=0x80;s[3]=0xbf;
        for(unsigned n=0;n<=4;n++)assert(p_vm_utf8_passo((const char*)s,n)==utf8_ref(s,n));
    }
    for(unsigned i=0;i<100000;i++){
        unsigned n=rand32()%5;
        for(unsigned j=0;j<4;j++)s[j]=(unsigned char)(rand32()>>16);
        assert(p_vm_utf8_passo((const char*)s,n)==utf8_ref(s,n));
    }
    assert(!p_vm_utf8_passo(0,4));
#ifndef P_TESTE_I386
    /* Prova de não-leitura após extensão: página imediatamente seguinte PROT_NONE. */
    long pg=sysconf(_SC_PAGESIZE);assert(pg>0);
    unsigned char *m=mmap(0,(size_t)pg*2,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    assert(m!=MAP_FAILED&&mprotect(m+pg,(size_t)pg,PROT_NONE)==0);
    assert(!p_vm_utf8_passo((const char*)m+pg,0));
    for(unsigned n=1;n<=4;n++){
        unsigned char *d=m+pg-n;
        for(unsigned a=0;a<256;a++){
            d[0]=(unsigned char)a;
            for(unsigned j=1;j<n;j++)d[j]=0x80;
            assert(p_vm_utf8_passo((const char*)d,n)==utf8_ref(d,n));
        }
    }
    assert(munmap(m,(size_t)pg*2)==0);
#endif
    puts("OK UTF-8 Assembly: 1.114.112 códigos incluindo surrogates e truncamentos, 327.680 prefixos/limites, 100 mil sequências aleatórias; guard page host.");
}
/* Oráculo simples, sem NUL mágico: bytes e extensões independentes. */
static int buscar_ref(const char *s,unsigned n,const char *t,unsigned m){
    if(!s||!t||n>0x7fffffff||m>n)return -1;
    for(unsigned i=0;i<=n-m;i++){
        unsigned j=0;while(j<m&&s[i+j]==t[j])j++;
        if(j==m)return (int)i;
    }
    return -1;
}
static void testar_busca_bytes(void){
    char s[128],t[128];
    for(unsigned i=0;i<100000;i++){
        unsigned n=rand32()%129,m=rand32()%129;
        for(unsigned j=0;j<n;j++)s[j]=(char)(rand32()>>24);
        for(unsigned j=0;j<m;j++)t[j]=(char)(rand32()>>24);
        if(i%4==0&&m<=n){unsigned k=(rand32()>>16)%(n-m+1);for(unsigned j=0;j<m;j++)t[j]=s[k+j];}
        if(i%4==1){for(unsigned j=0;j<n;j++)s[j]=(char)(rand32()&3);for(unsigned j=0;j<m;j++)t[j]=(char)(rand32()&3);}
        assert(p_vm_buscar_bytes(s,n,t,m)==buscar_ref(s,n,t,m));
    }
    assert(p_vm_buscar_bytes("aaaa",4,"aa",2)==0);
    assert(p_vm_buscar_bytes("abcab",5,"ab",2)==0);
    assert(p_vm_buscar_bytes("abca",4,"ca",2)==2);
    assert(p_vm_buscar_bytes("abc",3,"bcx",3)==-1);
    assert(p_vm_buscar_bytes("a\0b",3,"\0b",2)==1);
    assert(!p_vm_buscar_bytes("",0,"",0)&&!p_vm_buscar_bytes("a",1,"",0));
    assert(p_vm_buscar_bytes(0,0,"",0)==-1&&p_vm_buscar_bytes("",0,0,0)==-1);
    assert(p_vm_buscar_bytes("",0xffffffffu,"",0)==-1);
#ifndef P_TESTE_I386
    long pg=sysconf(_SC_PAGESIZE);assert(pg>0);
    char *a=mmap(0,(size_t)pg*2,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    char *b=mmap(0,(size_t)pg*2,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    assert(a!=MAP_FAILED&&b!=MAP_FAILED&&mprotect(a+pg,(size_t)pg,PROT_NONE)==0&&mprotect(b+pg,(size_t)pg,PROT_NONE)==0);
    for(unsigned n=0;n<=32;n++)for(unsigned m=0;m<=32;m++){
        char *x=a+pg-n,*y=b+pg-m;
        for(unsigned j=0;j<n;j++)x[j]='a';
        for(unsigned j=0;j<m;j++)y[j]='a';
        if(m)y[m-1]='b';
        assert(p_vm_buscar_bytes(x,n,y,m)==buscar_ref(x,n,y,m));
        if(n)x[n-1]='b';
        assert(p_vm_buscar_bytes(x,n,y,m)==buscar_ref(x,n,y,m));
    }
    assert(munmap(a,(size_t)pg*2)==0&&munmap(b,(size_t)pg*2)==0);
#endif
    puts("OK busca de bytes Assembly: 100 mil oráculos, NUL embutido, limites/termo vazio e 2178 provas guard pages host.");
}
/* Oráculo C decodifica escalar e registra cada fronteira independente. */
static int recorte_ref(const unsigned char *s,unsigned n,unsigned off,unsigned max){
    if(!s||off>n||max>0x7fffffff)return -1;
    unsigned fim=off,lim=max>n-off?n:off+max;
    int fronteira=off==n;
    for(unsigned p=0;p<n;){
        unsigned k=utf8_ref(s+p,n-p);
        if(!s[p]||!k)return -1;
        if(p==off)fronteira=1;
        if(p>=off&&p+k<=lim)fim=p+k;
        p+=k;
    }
    return !fronteira||(max&&off<n&&fim==off)?-1:(int)(fim-off);
}
static void testar_recorte_utf8(void){
    unsigned char s[128];
    for(unsigned i=0;i<100000;i++){
        unsigned n=rand32()%129;
        if(i&1){
            n=0;unsigned alvos=(rand32()>>16)%32;
            for(unsigned j=0;j<alvos;j++){
                unsigned x=1+(rand32()>>8)%0x10ffff;
                if(x>=0xd800&&x<=0xdfff)x='a';
                unsigned char tmp[4];unsigned k=utf8_codificar(x,tmp);
                if(k>sizeof s-n)break;
                for(unsigned t=0;t<k;t++)s[n++]=tmp[t];
            }
            if(n&&(i%7==1))s[(rand32()>>16)%n]=0;
        }else for(unsigned j=0;j<n;j++)s[j]=(unsigned char)(rand32()>>16);
        unsigned off=(rand32()>>8)%(n+2),max=(rand32()>>16)%130;
        assert(p_vm_utf8_recorte((const char*)s,n,off,max)==recorte_ref(s,n,off,max));
        assert(p_vm_utf8_recorte((const char*)s,n,0,max)==recorte_ref(s,n,0,max));
    }
    const unsigned char exemplo[]={0x61,0xc3,0xa7,0xf0,0x9f,0x98,0x80,0x62};
    for(unsigned off=0;off<=9;off++)for(unsigned max=0;max<=9;max++)
        assert(p_vm_utf8_recorte((const char*)exemplo,sizeof exemplo,off,max)==recorte_ref(exemplo,sizeof exemplo,off,max));
    assert(!p_vm_utf8_recorte("",0,0,0)&&!p_vm_utf8_recorte("",0,0,8));
    assert(p_vm_utf8_recorte("a\0b",3,0,1)==-1&&p_vm_utf8_recorte("",0,0,0xffffffffu)==-1);
    assert(p_vm_utf8_recorte(0,0,0,0)==-1);
#ifndef P_TESTE_I386
    long pg=sysconf(_SC_PAGESIZE);assert(pg>0);
    unsigned char *m=mmap(0,(size_t)pg*2,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    assert(m!=MAP_FAILED&&mprotect(m+pg,(size_t)pg,PROT_NONE)==0);
    for(unsigned n=0;n<=sizeof exemplo;n++){
        unsigned char *d=m+pg-n;
        for(unsigned j=0;j<n;j++)d[j]=exemplo[j];
        for(unsigned off=0;off<=n+1;off++)for(unsigned max=0;max<=9;max++)
            assert(p_vm_utf8_recorte((const char*)d,n,off,max)==recorte_ref(d,n,off,max));
    }
    assert(munmap(m,(size_t)pg*2)==0);
#endif
    puts("OK recorte UTF-8 Assembly: 200 mil consultas diferenciais por ABI, bordas, NUL, truncamento e guard page host.");
}
static int marcas_ref(const unsigned char *s,unsigned n,pl_u32 *m,unsigned cap){
    if(!s||n>0x7fffffff)return -1;
    unsigned num=0,p=0;
    while(p<n){unsigned k=utf8_ref(s+p,n-p);if(!s[p]||!k)return -1;p+=k;num++;}
    if(!m)return (int)num;
    if(num>=cap)return -1;
    p=0;num=0;
    while(p<n){m[num++]=p;p+=utf8_ref(s+p,n-p);}
    m[num]=p;return (int)num;
}
static void testar_marcas_utf8(void){
    unsigned char s[128];pl_u32 a[130],b[130];
    for(unsigned i=0;i<100000;i++){
        unsigned n=rand32()%129;
        if(i&1){
            n=0;unsigned qtd=(rand32()>>16)%48;
            for(unsigned j=0;j<qtd;j++){
                unsigned x=1+(rand32()>>8)%0x10ffff;
                if(x>=0xd800&&x<=0xdfff)x='a';
                unsigned char tmp[4];unsigned k=utf8_codificar(x,tmp);
                if(k>sizeof s-n)break;
                for(unsigned t=0;t<k;t++)s[n++]=tmp[t];
            }
            if(n&&(i%7==1))s[(rand32()>>16)%n]=0;
        }else for(unsigned j=0;j<n;j++)s[j]=(unsigned char)(rand32()>>16);
        unsigned cap=(rand32()>>16)%130;
        if(i%4==1)cap=129;
        for(unsigned j=0;j<130;j++)a[j]=b[j]=0x5a5a5a5a;
        assert(p_vm_utf8_marcas((const char*)s,n,a,cap)==marcas_ref(s,n,b,cap));
        for(unsigned j=0;j<130;j++)assert(a[j]==b[j]);
        assert(p_vm_utf8_marcas((const char*)s,n,0,0)==marcas_ref(s,n,0,0));
    }
    a[0]=0x55;a[1]=0x66;
    assert(p_vm_utf8_marcas("a",1,a,1)==-1&&a[0]==0x55&&a[1]==0x66);
    assert(p_vm_utf8_marcas("a\0b",3,a,2)==-1&&a[0]==0x55&&a[1]==0x66);
    assert(p_vm_utf8_marcas("",0,a,1)==0&&a[0]==0&&a[1]==0x66);
    assert(p_vm_utf8_marcas(0,0,a,2)==-1&&p_vm_utf8_marcas("",0xffffffffu,0,0)==-1);
#ifndef P_TESTE_I386
    long pg=sysconf(_SC_PAGESIZE);assert(pg>0);
    unsigned char *m=mmap(0,(size_t)pg*2,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    unsigned char *d=mmap(0,(size_t)pg*2,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    assert(m!=MAP_FAILED&&d!=MAP_FAILED&&mprotect(m+pg,(size_t)pg,PROT_NONE)==0&&mprotect(d+pg,(size_t)pg,PROT_NONE)==0);
    for(unsigned n=0;n<=32;n++){
        unsigned char *x=m+pg-n;
        for(unsigned j=0;j<n;j++)x[j]='a';
        for(unsigned cap=0;cap<=n+1;cap++){
            pl_u32 *y=(pl_u32*)(d+pg-cap*4);
            for(unsigned j=0;j<cap;j++)y[j]=0x55;
            assert(p_vm_utf8_marcas((const char*)x,n,y,cap)==(cap>n?(int)n:-1));
            for(unsigned j=0;j<cap;j++)assert(y[j]==(cap>n?j:0x55u));
        }
    }
    assert(munmap(m,(size_t)pg*2)==0&&munmap(d,(size_t)pg*2)==0);
#endif
    puts("OK fronteiras UTF-8 Assembly: 200 mil consultas por ABI, capacidade transacional e guard pages de entrada/saída.");
}
/* Oráculo C byte a byte, memória de saída só após resultado completo. */
static int substituir_ref(const char *s,unsigned n,const char *t,unsigned m,const char *d,unsigned k,char *out,unsigned cap){
    if(!s||!t||!d||!out||!m||!cap||cap>129||n>128||k>128)return -1;
    char tmp[129];unsigned w=0;
    for(unsigned i=0;i<n;){
        unsigned j=0;while(j<m&&j<n-i&&s[i+j]==t[j])j++;
        if(j==m){
            if(k>=cap-w)return -1;
            for(unsigned z=0;z<k;z++)tmp[w++]=d[z];
            i+=m;
        }else{
            if(w+1>=cap)return -1;
            tmp[w++]=s[i++];
        }
    }
    tmp[w]=0;for(unsigned j=0;j<=w;j++)out[j]=tmp[j];
    return (int)w;
}
static void testar_substituir_bytes(void){
    char s[128],t[128],d[128],a[130],b[130];
    for(unsigned i=0;i<100000;i++){
        unsigned n=rand32()%129,m=rand32()%129,k=rand32()%129,cap=rand32()%130;
        for(unsigned j=0;j<n;j++)s[j]=(char)(rand32()&3);
        for(unsigned j=0;j<m;j++)t[j]=(char)(rand32()&3);
        for(unsigned j=0;j<k;j++)d[j]=(char)(rand32()>>24);
        if(i%4==0){m=1+rand32()%4;for(unsigned j=0;j<m;j++)t[j]=(char)(rand32()&3);}
        if(i%4==1&&n&&m<=n){unsigned p=(rand32()>>16)%(n-m+1);for(unsigned j=0;j<m;j++)t[j]=s[p+j];}
        if(i%4==2)k=rand32()%8;
        for(unsigned j=0;j<130;j++)a[j]=b[j]=0x5a;
        assert(p_vm_substituir_bytes(s,n,t,m,d,k,a,cap)==substituir_ref(s,n,t,m,d,k,b,cap));
        for(unsigned j=0;j<130;j++)assert(a[j]==b[j]);
    }
    a[0]=0x55;a[1]=0x66;
    assert(p_vm_substituir_bytes("aaa",3,"aa",2,"z",1,a,2)==-1&&a[0]==0x55&&a[1]==0x66);
    assert(p_vm_substituir_bytes("aaa",3,"aa",2,"z",1,a,3)==2&&a[0]=='z'&&a[1]=='a'&&!a[2]);
    assert(p_vm_substituir_bytes("aaa",3,"a",1,"",0,a,1)==0&&!a[0]);
    assert(p_vm_substituir_bytes("",0,"a",1,"b",1,a,1)==0&&!a[0]);
    assert(p_vm_substituir_bytes("a",1,"",0,"b",1,a,3)==-1);
    assert(p_vm_substituir_bytes(0,0,"a",1,"b",1,a,3)==-1);
#ifndef P_TESTE_I386
    long pg=sysconf(_SC_PAGESIZE);assert(pg>0);
    char *x=mmap(0,(size_t)pg*2,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    char *y=mmap(0,(size_t)pg*2,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    assert(x!=MAP_FAILED&&y!=MAP_FAILED&&mprotect(x+pg,(size_t)pg,PROT_NONE)==0&&mprotect(y+pg,(size_t)pg,PROT_NONE)==0);
    for(unsigned n=0;n<=32;n++){
        char *src=x+pg-n;
        for(unsigned j=0;j<n;j++)src[j]='x';
        for(unsigned cap=0;cap<=65;cap++){
            char *dst=y+pg-cap;
            for(unsigned j=0;j<cap;j++)dst[j]=0x5a;
            int esperado=cap>=n*2+1?(int)(n*2):-1;
            assert(p_vm_substituir_bytes(src,n,"x",1,"ab",2,dst,cap)==esperado);
            for(unsigned j=0;j<cap;j++)assert(dst[j]==(esperado<0?0x5a:j<(unsigned)esperado?(j%2?'b':'a'):j==(unsigned)esperado?0:0x5a));
        }
    }
    assert(munmap(x,(size_t)pg*2)==0&&munmap(y,(size_t)pg*2)==0);
#endif
    puts("OK substituição P Assembly: 100 mil casos/ABI, expansão/remoção/overlap e saída transacional com guard pages.");
}
static int aparar_branco(char c){return c==' '||c==9||c==10||c==13;}
static int aparar_ref(const char *s,unsigned n,char *out,unsigned cap){
    if(!s||!out||n>0x7fffffff||!cap||cap>0x7fffffff)return -1;
    unsigned a=0,b=n;while(a<b&&aparar_branco(s[a]))a++;while(b>a&&aparar_branco(s[b-1]))b--;
    unsigned k=b-a;if(k>=cap)return -1;
    for(unsigned i=0;i<k;i++)out[i]=s[a+i];
    out[k]=0;return (int)k;
}
static void testar_aparar_bytes(void){
    char s[128],a[130],b[130];
    for(unsigned i=0;i<100000;i++){
        unsigned n=rand32()%129,cap=rand32()%130;
        for(unsigned j=0;j<n;j++){
            unsigned c=(rand32()>>16)%8;s[j]=c<4?" \t\r\n"[c]:(char)(rand32()>>24);
        }
        if(i%4==0)for(unsigned j=0;j<n;j++)s[j]=' ';
        for(unsigned j=0;j<130;j++)a[j]=b[j]=0x5a;
        assert(p_vm_aparar_bytes(s,n,a,cap)==aparar_ref(s,n,b,cap));
        for(unsigned j=0;j<130;j++)assert(a[j]==b[j]);
    }
    a[0]=0x55;a[1]=0x66;
    assert(p_vm_aparar_bytes(" a ",3,a,1)==-1&&a[0]==0x55&&a[1]==0x66);
    assert(p_vm_aparar_bytes(" a ",3,a,2)==1&&a[0]=='a'&&!a[1]);
    assert(p_vm_aparar_bytes("",0,a,1)==0&&!a[0]);
    assert(p_vm_aparar_bytes(0,0,a,1)==-1&&p_vm_aparar_bytes("a",1,0,2)==-1);
    assert(p_vm_aparar_bytes("a",0xffffffffu,a,2)==-1&&p_vm_aparar_bytes("a",1,a,0xffffffffu)==-1);
#ifndef P_TESTE_I386
    long pg=sysconf(_SC_PAGESIZE);assert(pg>0);
    char *x=mmap(0,(size_t)pg*2,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    char *y=mmap(0,(size_t)pg*2,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    assert(x!=MAP_FAILED&&y!=MAP_FAILED&&mprotect(x+pg,(size_t)pg,PROT_NONE)==0&&mprotect(y+pg,(size_t)pg,PROT_NONE)==0);
    for(unsigned n=0;n<=32;n++){
        char *src=x+pg-n;
        for(unsigned j=0;j<n;j++)src[j]=j%2?'x':' ';
        for(unsigned cap=0;cap<=33;cap++){
            char *dst=y+pg-cap;
            for(unsigned j=0;j<cap;j++)dst[j]=b[j]=0x5a;
            assert(p_vm_aparar_bytes(src,n,dst,cap)==aparar_ref(src,n,b,cap));
            for(unsigned j=0;j<cap;j++)assert(dst[j]==b[j]);
        }
    }
    assert(munmap(x,(size_t)pg*2)==0&&munmap(y,(size_t)pg*2)==0);
#endif
    puts("OK aparar P Assembly: 100 mil casos/ABI, somente quatro brancos ASCII, capacidade transacional e guard pages.");
}
/* Oráculo por escalar: recodifica o código Unicode, não imita a rotina byte a byte. */
static unsigned caixa_escalar(unsigned x,unsigned modo){
    if(modo){if((x>='a'&&x<='z')||(x>=0xe0&&x<=0xfe&&x!=0xf7))return x-32;}
    else if((x>='A'&&x<='Z')||(x>=0xc0&&x<=0xde&&x!=0xd7))return x+32;
    return x;
}
static void testar_caixa_bytes(void){
    unsigned char s[128],b[129],a[130],tmp[4];
    for(unsigned x=1;x<=0x10ffff;x++){
        if(x>=0xd800&&x<=0xdfff)continue;
        unsigned n=utf8_codificar(x,s);
        for(unsigned modo=0;modo<2;modo++){
            unsigned k=utf8_codificar(caixa_escalar(x,modo),b);assert(k==n);
            a[n+1]=0x5a;
            assert(p_vm_caixa_bytes((char*)s,n,(char*)a,n+1,modo)==(int)n);
            for(unsigned j=0;j<n;j++)assert(a[j]==b[j]);
            assert(!a[n]&&a[n+1]==0x5a);
        }
    }
    for(unsigned i=0;i<100000;i++){
        unsigned n=0,modo=i&1u;
        for(unsigned j=0;j<24;j++){
            unsigned x=j%3?1+rand32()%255:1+rand32()%0x10ffff;
            if(x>=0xd800&&x<=0xdfff)x='A';
            unsigned k=utf8_codificar(x,tmp);if(k>sizeof s-n)break;
            for(unsigned z=0;z<k;z++)s[n+z]=tmp[z];
            assert(utf8_codificar(caixa_escalar(x,modo),b+n)==k);n+=k;
        }
        unsigned cap=rand32()%130;for(unsigned j=0;j<130;j++)a[j]=0x5a;
        int r=p_vm_caixa_bytes((char*)s,n,(char*)a,cap,modo);
        assert(r==(cap>n?(int)n:-1));
        for(unsigned j=0;j<130;j++)assert(a[j]==(r<0?0x5a:j<n?b[j]:j==n?0:0x5a));
    }
    assert(p_vm_caixa_bytes("a",1,(char*)a,2,2)==-1);
    assert(p_vm_caixa_bytes("",0,(char*)a,1,0)==0&&!a[0]);
    assert(p_vm_caixa_bytes(0,0,(char*)a,1,1)==-1&&p_vm_caixa_bytes("A",1,0,2,0)==-1);
#ifndef P_TESTE_I386
    long pg=sysconf(_SC_PAGESIZE);assert(pg>0);
    char *x=mmap(0,(size_t)pg*2,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    char *y=mmap(0,(size_t)pg*2,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    assert(x!=MAP_FAILED&&y!=MAP_FAILED&&mprotect(x+pg,(size_t)pg,PROT_NONE)==0&&mprotect(y+pg,(size_t)pg,PROT_NONE)==0);
    x[pg-2]=(char)0xc3;x[pg-1]=(char)0xa3;
    assert(p_vm_caixa_bytes(x+pg-2,2,y+pg-3,3,1)==2&&(unsigned char)y[pg-2]==0x83&&!y[pg-1]);
    x[pg-1]=(char)0xc3; /* byte truncado: helper não faz leitura além de n; VM rejeita UTF-8 antes */
    assert(p_vm_caixa_bytes(x+pg-1,1,y+pg-2,2,1)==1&&(unsigned char)y[pg-2]==0xc3&&!y[pg-1]);
    assert(p_vm_caixa_bytes(x+pg-1,1,y+pg,0,1)==-1);
    assert(munmap(x,(size_t)pg*2)==0&&munmap(y,(size_t)pg*2)==0);
#endif
    puts("OK caixa P Assembly: todos os escalares Unicode não NUL e 100 mil cadeias/ABI, capacidade transacional e guard pages.");
}
/* Oráculo limita por divisão antes de somar; não depende de MUL. */
static int repetir_ref(const char *s,unsigned n,unsigned qtd,char *out,unsigned cap){
    if(!s||!out||!cap||cap>0x7fffffff||n>0x7fffffff||qtd>0x7fffffff||(n&&qtd>(cap-1)/n))return -1;
    unsigned w=0;if(n)for(unsigned i=0;i<qtd;i++)for(unsigned j=0;j<n;j++)out[w++]=s[j];
    out[w]=0;return (int)w;
}
static void testar_repetir_bytes(void){
    char s[128],a[130],b[130];
    for(unsigned i=0;i<100000;i++){
        unsigned n=rand32()%129,qtd=rand32()%150,cap=rand32()%130;
        if(i%4==0)qtd=rand32()%4;
        if(i%4==1)n=rand32()%4;
        for(unsigned j=0;j<n;j++)s[j]=(char)(rand32()>>24);
        for(unsigned j=0;j<130;j++)a[j]=b[j]=0x5a;
        assert(p_vm_repetir_bytes(s,n,qtd,a,cap)==repetir_ref(s,n,qtd,b,cap));
        for(unsigned j=0;j<130;j++)assert(a[j]==b[j]);
    }
    a[0]=0x55;a[1]=0x66;
    assert(p_vm_repetir_bytes("x",0x7fffffff,3,a,2)==-1&&a[0]==0x55&&a[1]==0x66);
    assert(p_vm_repetir_bytes("x",0x10000,0x10000,a,2)==-1&&a[0]==0x55&&a[1]==0x66);
    assert(p_vm_repetir_bytes("x",1,0xffffffffu,a,2)==-1&&a[0]==0x55);
    assert(p_vm_repetir_bytes("",0,0x7fffffffu,a,1)==0&&!a[0]);
    assert(p_vm_repetir_bytes("x",1,0,a,1)==0&&!a[0]);
    assert(p_vm_repetir_bytes("x",1,1,a,0xffffffffu)==-1);
    assert(p_vm_repetir_bytes(0,0,0,a,1)==-1&&p_vm_repetir_bytes("x",1,1,0,2)==-1);
#ifndef P_TESTE_I386
    long pg=sysconf(_SC_PAGESIZE);assert(pg>0);
    char *x=mmap(0,(size_t)pg*2,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    char *y=mmap(0,(size_t)pg*2,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    assert(x!=MAP_FAILED&&y!=MAP_FAILED&&mprotect(x+pg,(size_t)pg,PROT_NONE)==0&&mprotect(y+pg,(size_t)pg,PROT_NONE)==0);
    for(unsigned n=0;n<=32;n++){
        char *src=x+pg-n;for(unsigned j=0;j<n;j++)src[j]=(char)j;
        for(unsigned cap=0;cap<=70;cap++){
            char *dst=y+pg-cap;for(unsigned j=0;j<cap;j++)dst[j]=b[j]=0x5a;
            assert(p_vm_repetir_bytes(src,n,2,dst,cap)==repetir_ref(src,n,2,b,cap));
            for(unsigned j=0;j<cap;j++)assert(dst[j]==b[j]);
        }
    }
    assert(munmap(x,(size_t)pg*2)==0&&munmap(y,(size_t)pg*2)==0);
#endif
    puts("OK repetir P Assembly: 100 mil casos/ABI, produto alto, vazio, capacidade transacional e guard pages.");
}
int main(void){
    testar_tabelas();testar_emissao();testar_backend();testar_relocacoes();testar_expressoes();testar_lacos();testar_corrigir_lista();testar_entrada();testar_utf8();testar_busca_bytes();testar_recorte_utf8();testar_marcas_utf8();testar_substituir_bytes();testar_aparar_bytes();testar_caixa_bytes();testar_repetir_bytes();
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
    puts("OK Lexer Assembly: 300 mil fontes + 100 mil textos + 100 mil numéricos + 100 mil tabelas de nomes + 100 mil emissões + 100 mil blocos/correções + 100 mil registros de relocalização + 100 mil operadores + 100 mil atribuições + 100 mil cadeias associativas + 100 mil cadeias com preparação antes de RHS + 100 mil pilhas de laço + 100 mil correções de saídas + 100 mil entradas/conversões VM, escapes, posição e capacidade; comparação diferencial dual ABI.");
    return 0;
}
#ifdef P_TESTE_I386
void _start(void){sair_teste(main());}
#endif
