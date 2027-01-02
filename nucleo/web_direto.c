#include "web_direto.h"
#include "http_validacao.h"
static char baixa(char c){return c>='A'&&c<='Z'?(char)(c+32):c;}
static bool igual(const char *s,unsigned n,const char *t){
    unsigned m=(unsigned)comprimento(t);if(n!=m)return false;
    for(unsigned i=0;i<n;i++)if(baixa(s[i])!=t[i])return false;
    return true;
}
static bool prefixo(const char *s,const char *t){while(*t&&*s==*t){s++;t++;}return !*t;}
bool web_direto_partes(const char *url,char host[DNS_NOME_MAX],char caminho[WEB_URL_MAX]){
    if(!url||!prefixo(url,"http://")||comprimento(url)>=WEB_URL_MAX)return false;
    const char *p=url+7,*fim=p;while(*fim&&*fim!='/'&&*fim!='?'&&*fim!='#'&&*fim!=':')fim++;
    unsigned n=(unsigned)(fim-p);if(!n||n>=DNS_NOME_MAX)return false;
    memcpy(host,p,n);host[n]=0;
    uint8_t ip[4];
    if(dns_ipv4_literal(host,ip)){if(!dns_ipv4_publico(ip))return false;}
    else if(!dns_nome_valido(host))return false;
    if(*fim==':'){
        if(!prefixo(fim,":80")||(fim[3]&&fim[3]!='/'&&fim[3]!='?'&&fim[3]!='#'))return false;
        fim+=3;
    }
    if(*fim&&*fim!='/'&&*fim!='?')return false;
    unsigned k=0;if(*fim!='/')caminho[k++]='/';
    while(*fim){
        unsigned c=(uint8_t)*fim++;
        if(c<33||c>126||c=='#'||c=='\\'||k+1>=WEB_URL_MAX)return false;
        caminho[k++]=(char)c;
    }
    caminho[k]=0;return true;
}
static int hex(char c){c=baixa(c);if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;return -1;}
static bool cabecalho_nome(const char *d,unsigned a,unsigned b){
    if(a==b)return false;
    for(unsigned i=a;i<b;i++){char c=baixa(d[i]);if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'))return false;}
    return true;
}
static bool chunked(char *d,unsigned p,unsigned n,unsigned *tam){
    unsigned inicio=p,w=p;
    for(unsigned blocos=0;blocos<1024;blocos++){
        int l=http_crlf(d,p,n,p+98);if(l<0)return false;
        unsigned k=p,v=0,digitos=0;
        while(k<(unsigned)l&&d[k]!=';'){
            int h=hex(d[k++]);if(h<0||v>WEB_CAP/16u)return false;
            v=v*16+(unsigned)h;if(v>WEB_CAP)return false;digitos++;
        }
        if(!digitos)return false;
        for(;k<(unsigned)l;k++)if((uint8_t)d[k]<32||(uint8_t)d[k]>126)return false;
        p=(unsigned)l+2;
        if(!v){
            /* trailers inerentes, nunca interpretados como cabeçalhos de segurança */
            for(unsigned i=0;i<32;i++){
                l=http_crlf(d,p,n,p+1026);if(l<0)return false;
                if((unsigned)l==p){if(p+2!=n)return false;*tam=w-inicio;return true;}
                unsigned c=p;while(c<(unsigned)l&&d[c]!=':')c++;
                if(c==(unsigned)l||!cabecalho_nome(d,p,c)||!http_campo_valido(d,c+1,(unsigned)l))return false;
                /* Nunca permitir trailer redefinir framing, tipo ou destino. */
                if(igual(d+p,c-p,"content-length")||igual(d+p,c-p,"transfer-encoding")||
                   igual(d+p,c-p,"content-encoding")||igual(d+p,c-p,"content-type")||
                   igual(d+p,c-p,"location"))return false;
                p=(unsigned)l+2;
            }
            return false;
        }
        if(v>n-p||n-p-v<2||d[p+v]!='\r'||d[p+v+1]!='\n'||v>WEB_CAP-(w-inicio))return false;
        memmove(d+w,d+p,v);w+=v;p+=v+2;
    }
    return false;
}
bool web_direto_resposta(char *d,unsigned n,web_resposta *saida){
    if(!d||!saida||n<12||n>WEB_CAP)return false;
    web_resposta plano={0},*r=&plano;int e=http_crlf(d,0,n,130);
    if(e<12||e>128||(!prefixo(d,"HTTP/1.0 ")&&!prefixo(d,"HTTP/1.1 ")))return false;
    for(unsigned i=9;i<12;i++){if(d[i]<'0'||d[i]>'9')return false;r->codigo=r->codigo*10+(unsigned)(d[i]-'0');}
    if(r->codigo<200||r->codigo>599||(e>12&&d[12]!=' ')||!http_campo_valido(d,12,(unsigned)e))return false;
    unsigned p=(unsigned)e+2,tam=0;bool comprimento_ok=false,tipo=false,fim=false,te=false,ce=false;
    while(p<n&&p<4096){
        e=http_crlf(d,p,n,4096);if(e<0)return false;
        if((unsigned)e==p){p+=2;fim=true;break;}
        unsigned c=p;while(c<(unsigned)e&&d[c]!=':')c++;
        if(c==(unsigned)e||!cabecalho_nome(d,p,c))return false;
        unsigned v=c+1,z=(unsigned)e;while(v<z&&(d[v]==' '||d[v]=='\t'))v++;
        while(z>v&&(d[z-1]==' '||d[z-1]=='\t'))z--;
        if(!http_campo_valido(d,c+1,(unsigned)e))return false;
        if(igual(d+p,c-p,"content-length")){
            if(comprimento_ok||v==z)return false;
            for(unsigned i=v;i<z;i++){if(d[i]<'0'||d[i]>'9'||tam>WEB_CAP/10)return false;tam=tam*10+(unsigned)(d[i]-'0');if(tam>WEB_CAP)return false;}
            comprimento_ok=true;
        }else if(igual(d+p,c-p,"transfer-encoding")){
            if(te||!igual(d+v,z-v,"chunked"))return false;
            te=true;
        }else if(igual(d+p,c-p,"content-encoding")){
            if(ce||!igual(d+v,z-v,"identity"))return false;
            ce=true;
        }else if(igual(d+p,c-p,"content-type")){
            if(tipo)return false;
            unsigned t=v;while(t<z&&d[t]!=';'&&d[t]!=' '&&d[t]!='\t')t++;
            if(igual(d+v,t-v,"text/html"))r->html=true;
            else if(igual(d+v,t-v,"image/x-portable-pixmap"))r->imagem=WEB_PPM;
            else if(igual(d+v,t-v,"image/bmp"))r->imagem=WEB_BMP;
            else if(!igual(d+v,t-v,"text/plain")&&!igual(d+v,t-v,"application/json")&&!igual(d+v,t-v,"application/problem+json")){
                /* Alguns redirecionamentos possuem um corpo não textual: não o renderizar. */
                if(r->codigo<300||r->codigo>=400)return false;
            }
            tipo=true;
        }else if(igual(d+p,c-p,"location")){
            if(r->localizacao[0]||v==z||z-v>=WEB_URL_MAX)return false;
            for(unsigned i=v;i<z;i++)if((uint8_t)d[i]<33||(uint8_t)d[i]>126)return false;
            memcpy(r->localizacao,d+v,z-v);r->localizacao[z-v]=0;
        }
        /* Cabeçalhos X-Furya de servidor direto são ignorados: nunca autentica gateway. */
        p=(unsigned)e+2;
    }
    if(!fim||p>n||(te&&comprimento_ok))return false;
    if(te){if(!chunked(d,p,n,&tam))return false;}
    else if(comprimento_ok){if(tam!=n-p)return false;}
    else tam=n-p; /* FIN terminou o corpo em conexão HTTP/1.0 close. */
    if(r->codigo>=300&&r->codigo<400&&r->localizacao[0]){r->corpo=d+p;r->tamanho=0;*saida=plano;return true;}
    if(!tipo)return false;
    if(!r->imagem)for(unsigned i=0;i<tam;i++){uint8_t c=(uint8_t)d[p+i];if(c<32&&c!='\n'&&c!='\r'&&c!='\t')return false;}
    r->corpo=d+p;r->tamanho=tam;*saida=plano;return true;
}
