#include "shell_formato.h"

/* Formatação decimal por dígitos: não usa FPU no núcleo nem libc.
 * A saída é construída com limites explícitos e descartada em erro. */
typedef struct {char *p;unsigned n,cap;bool ok;} escrita;
static void por(escrita *e,char c){if(e->n+1>=e->cap){e->ok=false;return;}e->p[e->n++]=c;e->p[e->n]=0;}
static void repetir(escrita *e,char c,unsigned n){while(n--&&e->ok)por(e,c);}
static void texto(escrita *e,const char *s,unsigned n){for(unsigned i=0;i<n&&e->ok;i++)por(e,s[i]);}
static bool digito(char c){return c>='0'&&c<='9';}
static bool numero_u(const char *s,uint32_t limite,uint32_t *v){
    *v=0;if(!*s)return false;
    for(;*s;s++){if(!digito(*s))return false;unsigned d=(unsigned)(*s-'0');if(*v>(limite-d)/10u)return false;*v=*v*10u+d;}
    return true;
}
static unsigned base(uint32_t v,unsigned radix,char *b){
    const char *d="0123456789ABCDEF";char r[32];unsigned n=0;
    do{r[n++]=d[v%radix];v/=radix;}while(v);
    for(unsigned i=0;i<n;i++)b[i]=r[n-1-i];
    b[n]=0;return n;
}
typedef struct {char d[96];unsigned n;int expo;bool negativo;} decimal;
static bool decimal_ler(const char *s,decimal *a){
    memset(a,0,sizeof *a);if(*s=='-'||*s=='+'){a->negativo=*s=='-';s++;}
    int antes=0,primeiro=-1,total=0,expo=0;bool ponto=false;
    while(digito(*s)||*s=='.'||*s==','){
        if(*s=='.'||*s==','){if(ponto)return false;ponto=true;s++;continue;}
        if(total>=96)return false;
        if(!ponto)antes++;
        if(primeiro<0&&*s!='0')primeiro=total;
        if(primeiro>=0)a->d[a->n++]=*s;
        total++;s++;
    }
    if(!total)return false;
    if(*s=='e'||*s=='E'){
        s++;bool neg=*s=='-';if(*s=='+'||*s=='-')s++;
        if(!digito(*s))return false;
        while(digito(*s)){expo=expo*10+(*s++-'0');if(expo>99)return false;}
        if(neg)expo=-expo;
    }
    if(*s)return false;
    if(primeiro<0){a->d[0]='0';a->n=1;a->expo=0;}
    else a->expo=antes-primeiro-1+expo;
    return true;
}
static void arredondar(decimal *a,int corte){
    if(corte<=0){
        bool um=corte==0&&a->d[0]>='5';
        a->d[0]=um?'1':'0';a->n=1;a->expo=um?a->expo+1:0;return;
    }
    if((unsigned)corte>=a->n)return;
    bool sobe=a->d[corte]>='5';a->n=(unsigned)corte;
    if(!sobe)return;
    for(int i=corte-1;i>=0;i--){if(a->d[i]<'9'){a->d[i]++;return;}a->d[i]='0';}
    a->d[0]='1';a->n=1;a->expo++;
}
static char digito_pos(const decimal *a,int pos){
    int i=a->expo-pos;return i>=0&&(unsigned)i<a->n?a->d[i]:'0';
}
static void fixo(escrita *e,const decimal *a,unsigned prec,bool alternativo){
    for(int p=a->expo>0?a->expo:0;p>=0;p--)por(e,digito_pos(a,p));
    if(prec||alternativo)por(e,'.');
    for(unsigned p=1;p<=prec;p++)por(e,digito_pos(a,-(int)p));
}
static void aparar(escrita *e){
    unsigned ponto=e->n;
    for(unsigned i=0;i<e->n;i++)if(e->p[i]=='.'){ponto=i;break;}
    if(ponto==e->n)return;
    while(e->n>ponto+1&&e->p[e->n-1]=='0')e->n--;
    if(e->n==ponto+1)e->n--;
    e->p[e->n]=0;
}
static void cientifico(escrita *e,const decimal *a,unsigned prec,bool alternativo,bool compacto){
    por(e,a->d[0]);if(prec||alternativo)por(e,'.');
    for(unsigned i=1;i<=prec;i++)por(e,i<a->n?a->d[i]:'0');
    if(compacto&&!alternativo)aparar(e);
    por(e,'E');por(e,a->expo<0?'-':'+');char b[32];unsigned n=base((uint32_t)(a->expo<0?-a->expo:a->expo),10,b);
    if(n<2)por(e,'0');
    texto(e,b,n);
}
unsigned shell_formatar(const char *modelo,unsigned n,char *const *args,char *saida,unsigned cap){
    if(!modelo||!saida||!cap)return SHELL_FMT_MODELO;
    escrita o={saida,0,cap,true};saida[0]=0;unsigned a=0,codigo=SHELL_FMT_OK;
    while(*modelo&&o.ok){
        if(*modelo!='%'){por(&o,*modelo++);continue;}
        modelo++;if(*modelo=='%'){por(&o,'%');modelo++;continue;}
        bool esquerda=false,mais=false,espaco=false,zero=false,alt=false;
        for(;;modelo++){
            if(*modelo=='-')esquerda=true;else if(*modelo=='+')mais=true;else if(*modelo==' ')espaco=true;
            else if(*modelo=='0')zero=true;else if(*modelo=='#')alt=true;else break;
        }
        unsigned largura=0,prec=0;bool tem_prec=false;
        while(digito(*modelo)){largura=largura*10u+(unsigned)(*modelo++-'0');if(largura>511){codigo=SHELL_FMT_LIMITE;goto falhou;}}
        if(*modelo=='.'){tem_prec=true;modelo++;while(digito(*modelo)){prec=prec*10u+(unsigned)(*modelo++-'0');if(prec>64){codigo=SHELL_FMT_LIMITE;goto falhou;}}}
        char t=*modelo;if(!t){codigo=SHELL_FMT_MODELO;goto falhou;}modelo++;
        if(t>='a'&&t<='z')t=(char)(t-'a'+'A');
        if(a>=n){codigo=SHELL_FMT_VALOR;goto falhou;}
        const char *s=args[a++];char v[512],prefixo[4];unsigned vn=0,pn=0,padzero=0;
        if(t=='S'){
            while(s[vn]&&(!tem_prec||vn<prec))vn++;
            if(vn>=sizeof v){codigo=SHELL_FMT_LIMITE;goto falhou;}
            memcpy(v,s,vn);v[vn]=0;zero=false;
        }else if(t=='D'||t=='U'||t=='O'||t=='X'){
            bool neg=t=='D'&&*s=='-';if(*s=='+'||neg)s++;
            uint32_t val,limite=t=='D'?(neg?2147483648u:2147483647u):UINT32_MAX;
            if(!numero_u(s,limite,&val)){codigo=SHELL_FMT_VALOR;goto falhou;}
            vn=base(val,t=='O'?8:t=='X'?16:10,v);
            if(tem_prec&&!prec&&!val){vn=0;v[0]=0;}
            if(t=='D'){if(neg)prefixo[pn++]='-';else if(mais)prefixo[pn++]='+';else if(espaco)prefixo[pn++]=' ';}
            if(alt&&t=='X'&&val){prefixo[pn++]='0';prefixo[pn++]='X';}
            if(alt&&t=='O'&&(val||!vn)&&(!tem_prec||prec<=vn)){prefixo[pn++]='0';}
            if(tem_prec&&prec>vn)padzero=prec-vn;
            if(tem_prec)zero=false;
        }else if(t=='F'||t=='E'||t=='G'){
            decimal d;if(!decimal_ler(s,&d)){codigo=SHELL_FMT_VALOR;goto falhou;}
            if(d.negativo)prefixo[pn++]='-';else if(mais)prefixo[pn++]='+';else if(espaco)prefixo[pn++]=' ';
            unsigned pr=tem_prec?prec:6;
            escrita campo={v,0,sizeof v,true};v[0]=0;
            if(t=='F'){arredondar(&d,d.expo+1+(int)pr);fixo(&campo,&d,pr,alt);}
            else if(t=='E'){arredondar(&d,(int)pr+1);cientifico(&campo,&d,pr,alt,false);}
            else{
                if(!pr)pr=1;
                arredondar(&d,(int)pr);
                if(d.expo<-4||d.expo>=(int)pr)cientifico(&campo,&d,pr-1,alt,true);
                else{int frac=(int)pr-1-d.expo;fixo(&campo,&d,frac>0?(unsigned)frac:0,alt);if(!alt)aparar(&campo);}
            }
            if(!campo.ok){codigo=SHELL_FMT_LIMITE;goto falhou;}vn=campo.n;
        }else{codigo=SHELL_FMT_MODELO;goto falhou;}
        unsigned total=pn+padzero+vn,pad=largura>total?largura-total:0;
        if(!esquerda&&!zero)repetir(&o,' ',pad);
        texto(&o,prefixo,pn);
        if(!esquerda&&zero)repetir(&o,'0',pad);
        repetir(&o,'0',padzero);texto(&o,v,vn);
        if(esquerda)repetir(&o,' ',pad);
    }
    if(!o.ok){codigo=SHELL_FMT_LIMITE;goto falhou;}
    if(a!=n){codigo=SHELL_FMT_VALOR;goto falhou;}
    return SHELL_FMT_OK;
falhou:
    saida[0]=0;return codigo;
}
