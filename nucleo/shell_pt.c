#include "shell_pt.h"
static bool espaco(char c){return c==' '||c=='\t';}
static bool nome_char(char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_';}
static bool segmento(shell_sequencia *s,const char *p,unsigned inicio,unsigned fim,unsigned condicao){
    while(inicio<fim&&espaco(p[inicio]))inicio++;
    while(fim>inicio&&espaco(p[fim-1]))fim--;
    if(inicio==fim||s->total==SHELL_SEGMENTOS_MAX)return false;
    s->itens[s->total++]=(shell_segmento){inicio,fim,condicao};return true;
}
bool shell_separar(const char *p,shell_sequencia *s){
    if(!p||!s)return false;
    memset(s,0,sizeof *s);unsigned inicio=0,cond=SHELL_SEMPRE,n=0;char aspas=0;
    while(p[n]){
        if(n>=SHELL_LINHA_MAX-1)return false;
        char c=p[n];
        if(c=='\\'&&aspas!='\''){if(!p[n+1])return false;n+=2;continue;}
        if(aspas){if(c==aspas)aspas=0;n++;continue;}
        if(c=='\''||c=='"'){aspas=c;n++;continue;}
        if(c==';'||c=='&'||c=='|'){
            if(c!=';'&&p[n+1]!=c)return false; // pipe/segundo plano ainda não implementados.
            if(!segmento(s,p,inicio,n,cond))return false;
            cond=c==';'?SHELL_SEMPRE:c=='&'?SHELL_SUCESSO:SHELL_FALHA;n+=c==';'?1:2;inicio=n;continue;
        }
        n++;
    }
    if(aspas)return false;
    unsigned fim=n;while(inicio<fim&&espaco(p[inicio]))inicio++;
    if(inicio==fim)return !s->total||cond==SHELL_SEMPRE;
    return segmento(s,p,inicio,fim,cond);
}
static bool por(shell_palavras *p,char c){
    if(p->usado>=sizeof p->texto)return false;
    p->texto[p->usado++]=c;return true;
}
static bool por_texto(shell_palavras *p,const char *s){
    if(!s)return true;
    while(*s)if(!por(p,*s++))return false;
    return true;
}
static bool expandir(const char **atual,shell_palavras *p,shell_variavel obter,void *ctx){
    const char *s=*atual+1;char nome[32];unsigned n=0;
    if(*s=='?'||*s=='$'){nome[n++]=*s++;}
    else if(*s=='{'){
        s++;while(nome_char(*s)&&n+1<sizeof nome)nome[n++]=*s++;
        if(!n||*s!='}')return false;
        s++;
    }else if(nome_char(*s)){
        while(nome_char(*s)&&n+1<sizeof nome)nome[n++]=*s++;
        if(nome_char(*s))return false;
    }else{*atual=s;return por(p,'$');}
    nome[n]=0;*atual=s;
    return por_texto(p,obter?obter(nome,ctx):"");
}
bool shell_lexer(const char *s,shell_palavras *p,shell_variavel obter,void *ctx){
    if(!s||!p)return false;
    memset(p,0,sizeof *p);
    while(*s){
        while(espaco(*s))s++;
        if(!*s)break;
        if(p->argc==SHELL_PALAVRAS_MAX||p->usado>=sizeof p->texto)return false;
        p->argv[p->argc++]=p->texto+p->usado;char aspas=0;bool inicio=true;
        while(*s&&(aspas||!espaco(*s))){
            char c=*s;
            if(c=='\\'&&aspas!='\''){if(!s[1]||!por(p,s[1]))return false;s+=2;inicio=false;continue;}
            if(c=='\''||c=='"'){
                if(!aspas){aspas=c;s++;inicio=false;continue;}
                if(aspas==c){aspas=0;s++;continue;}
            }
            if(c=='$'&&aspas!='\''){if(!expandir(&s,p,obter,ctx))return false;inicio=false;continue;}
            if(c=='~'&&inicio&&!aspas&&(s[1]=='/'||!s[1]||espaco(s[1]))){
                if(!por_texto(p,obter?obter("HOME",ctx):"/"))return false;
                s++;inicio=false;continue;
            }
            if(!por(p,c))return false;
            s++;inicio=false;
        }
        if(aspas||!por(p,0))return false;
    }
    return true;
}
