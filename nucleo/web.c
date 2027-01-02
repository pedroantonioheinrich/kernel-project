#include "web.h"
#include "http_validacao.h"
static int web_memcmp(const void *a,const void *b,size_t n){const uint8_t *x=a,*y=b;while(n--){if(*x!=*y)return (int)*x-(int)*y;x++;y++;}return 0;}
static const char host[]="http://10.0.2.100:8080";
static char minusculo(char c){return c>='A'&&c<='Z'?(char)(c+32):c;}
static bool comeca(const char *p,const char *s){while(*s&&*p==*s){p++;s++;}return !*s;}
static bool igual_n(const char *p,unsigned n,const char *s){if(n!=comprimento(s))return false;for(unsigned i=0;i<n;i++)if(minusculo(p[i])!=s[i])return false;return true;}
static bool branco(char c){return c==' '||c=='\t'||c=='\r'||c=='\n';}
static bool rota_valida(const char *p){
    size_t n=comprimento(p);if(!n||n>=WEB_ROTA_LOCAL_MAX||*p!='/'||p[1]=='/')return false;
    for(unsigned i=0;i<n;i++){
        char c=p[i];if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='/'||c=='_'||c=='-'||c=='.'||c=='?'||c=='='||c=='&'||c=='%'||c=='+'))return false;
    }
    return true;
}
static bool web_url_local(const char *entrada,const char *base,char *url,char *rota){
    if(!entrada||!*entrada)return false;
    char caminho[WEB_ROTA_LOCAL_MAX];const char *p=entrada;
    if(comeca(p,host)){p+=sizeof host-1;if(!*p)p="/";if(*p!='/')return false;}
    else if(*p!='/'){
        // Link relativo à pasta da página atual. Outros esquemas/hosts não são permitidos.
        if(!base||!comeca(base,host))return false;
        const char *atual=base+sizeof host-1;unsigned n=0,dir=0;
        while(atual[n]&&atual[n]!='?'){if(atual[n]=='/')dir=n+1;n++;}
        if(!dir||dir+comprimento(p)>=sizeof caminho)return false;
        memcpy(caminho,atual,dir);copiar_texto(caminho+dir,p,sizeof caminho-dir);p=caminho;
    }
    if(!rota_valida(p))return false;
    copiar_texto(rota,p,WEB_ROTA_MAX);copiar_texto(url,host,WEB_URL_MAX);
    copiar_texto(url+sizeof host-1,p,WEB_URL_MAX-(sizeof host-1));return true;
}
bool web_url_externa(const char *url){return url&&(comeca(url,"https://")||(comeca(url,"http://")&&!comeca(url,host)));}
static bool caracteres_url(const char *p){
    unsigned n=0;for(;*p;p++,n++)if((uint8_t)*p<33||(uint8_t)*p>126||*p=='\\'||n>=WEB_URL_MAX-1)return false;
    return n>0;
}
static bool externa_valida(const char *p){
    if(!caracteres_url(p)||!web_url_externa(p))return false;
    const char *a=p+(comeca(p,"https://")?8:7),*q=a;
    while(*q&&*q!='/'&&*q!='?'&&*q!='#'){
        if(!((*q>='a'&&*q<='z')||(*q>='A'&&*q<='Z')||(*q>='0'&&*q<='9')||*q=='.'||*q=='-'||*q==':'))return false;
        q++;
    }
    return q!=a;
}
static bool juntar(char *dest,const char *prefixo,unsigned n,const char *s){
    if(n+comprimento(s)>=WEB_URL_MAX)return false;
    memcpy(dest,prefixo,n);copiar_texto(dest+n,s,WEB_URL_MAX-n);return true;
}
bool web_url(const char *entrada,const char *base,char *url,char *rota){
    if(!entrada||!*entrada||!caracteres_url(entrada))return false;
    char alvo[WEB_URL_MAX];
    if(comeca(entrada,host))return web_url_local(entrada,base,url,rota);
    if(web_url_externa(entrada))copiar_texto(alvo,entrada,sizeof alvo);
    else if(web_url_externa(base)){
        unsigned inicio=comeca(base,"https://")?8:7,origem=inicio;
        while(base[origem]&&base[origem]!='/'&&base[origem]!='?'&&base[origem]!='#')origem++;
        if(comeca(entrada,"//")){if(!juntar(alvo,base,inicio-2,entrada))return false;}
        else if(*entrada=='/'){if(!juntar(alvo,base,origem,entrada))return false;}
        else if(*entrada=='?'||*entrada=='#'){
            unsigned n=origem;while(base[n]&&base[n]!='?'&&base[n]!='#')n++;
            if(!juntar(alvo,base,n,entrada))return false;
        }else{
            // Esquemas não HTTP não são tratados como caminhos.
            for(const char *p=entrada;*p&&*p!='/';p++)if(*p==':')return false;
            unsigned n=origem,dir=origem;
            while(base[n]&&base[n]!='?'&&base[n]!='#'){if(base[n]=='/')dir=n+1;n++;}
            if(dir==origem){
                if(origem+1+comprimento(entrada)>=WEB_URL_MAX)return false;
                memcpy(alvo,base,origem);alvo[origem]='/';copiar_texto(alvo+origem+1,entrada,WEB_URL_MAX-origem-1);
            }else if(!juntar(alvo,base,dir,entrada))return false;
        }
    }else return web_url_local(entrada,base,url,rota);
    if(!externa_valida(alvo))return false;
    for(unsigned i=0;alvo[i];i++)if(alvo[i]=='#'){alvo[i]=0;break;}
    static const char hex[]="0123456789ABCDEF",ini[]="/abrir?url=";
    unsigned k=sizeof ini-1;memcpy(rota,ini,k);
    for(unsigned i=0;alvo[i];i++){
        unsigned c=(uint8_t)alvo[i];
        if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='.'||c=='-'||c=='_'||c=='~'){
            if(k+1>=WEB_ROTA_MAX)return false;
            rota[k++]=(char)c;
        }else{
            if(k+3>=WEB_ROTA_MAX)return false;
            rota[k++]='%';rota[k++]=hex[c>>4];rota[k++]=hex[c&15];
        }
    }
    rota[k]=0;copiar_texto(url,alvo,WEB_URL_MAX);return true;
}
bool web_pesquisa_url(const char *consulta,bool wiki,char saida[WEB_URL_MAX]){
    if(!consulta||!saida)return false;
    while(*consulta==' ')consulta++;
    unsigned n=(unsigned)comprimento(consulta);while(n&&consulta[n-1]==' ')n--;
    if(!n)return false;
    const char *prefixo=wiki?"https://pt.wikipedia.org/w/index.php?search=":"https://lite.duckduckgo.com/lite/?q=";
    unsigned w=(unsigned)comprimento(prefixo);memcpy(saida,prefixo,w);
    static const char hex[]="0123456789ABCDEF";
    for(unsigned i=0;i<n;i++){
        unsigned c=(uint8_t)consulta[i];if(c<32||c==127)return false;
        if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'||c=='~'){
            if(w+1>=WEB_URL_MAX)return false;
            saida[w++]=(char)c;
        }else{
            if(w+3>=WEB_URL_MAX)return false;
            saida[w++]='%';saida[w++]=hex[c>>4];saida[w++]=hex[c&15];
        }
    }
    saida[w]=0;return true;
}
bool web_http_resposta(const char *d,unsigned n,web_resposta *saida){
    if(!d||!saida||n>WEB_CAP||n<16)return false;
    web_resposta plano={0},*r=&plano;int e=http_crlf(d,0,n,130);
    if(e<12||e>128||(!comeca(d,"HTTP/1.0 ")&&!comeca(d,"HTTP/1.1 ")))return false;
    for(unsigned i=9;i<12;i++){if(d[i]<'0'||d[i]>'9')return false;r->codigo=r->codigo*10+(unsigned)(d[i]-'0');}
    if(r->codigo<200||r->codigo>599||(e>12&&d[12]!=' ')||!http_campo_valido(d,12,(unsigned)e))return false;
    unsigned pos=(unsigned)e+2,tam=0;bool tamanho=false,tipo=false,final=false,truncado_visto=false;
    while(pos<n&&pos<1024){
        e=http_crlf(d,pos,n,1024);if(e<0)return false;
        if((unsigned)e==pos){pos+=2;final=true;break;}
        unsigned i=pos;while(i<(unsigned)e&&d[i]!=':'){
            char c=d[i];if(!((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'))return false;i++;
        }
        if(i==pos||i==(unsigned)e)return false;
        unsigned v=i+1,z=(unsigned)e;while(v<z&&(d[v]==' '||d[v]=='\t'))v++;
        while(z>v&&(d[z-1]==' '||d[z-1]=='\t'))z--;
        if(!http_campo_valido(d,i+1,(unsigned)e))return false;
        if(igual_n(d+pos,i-pos,"content-length")){
            if(tamanho||v==z)return false;
            for(unsigned k=v;k<z;k++){if(d[k]<'0'||d[k]>'9'||tam>WEB_CAP/10)return false;tam=tam*10+(unsigned)(d[k]-'0');if(tam>WEB_CAP)return false;}tamanho=true;
        }else if(igual_n(d+pos,i-pos,"content-type")){
            if(tipo)return false;
            unsigned fim=v;while(fim<z&&d[fim]!=';'&&!branco(d[fim]))fim++;
            if(igual_n(d+v,fim-v,"text/html"))r->html=true;
            else if(igual_n(d+v,fim-v,"image/x-portable-pixmap"))r->imagem=WEB_PPM;
            else if(igual_n(d+v,fim-v,"image/bmp"))r->imagem=WEB_BMP;
            else if(!igual_n(d+v,fim-v,"text/plain")&&!igual_n(d+v,fim-v,"application/json")&&!igual_n(d+v,fim-v,"application/problem+json"))return false;
            tipo=true;
        }else if(igual_n(d+pos,i-pos,"transfer-encoding")||igual_n(d+pos,i-pos,"content-encoding"))return false;
        else if(igual_n(d+pos,i-pos,"x-furya-url")){
            if(r->url_gateway[0]||z-v>=WEB_URL_MAX||v==z)return false;
            memcpy(r->url_gateway,d+v,z-v);r->url_gateway[z-v]=0;
            if(!externa_valida(r->url_gateway))return false;
        }else if(igual_n(d+pos,i-pos,"x-furya-truncated")){
            if(truncado_visto||z-v!=1||(d[v]!='0'&&d[v]!='1'))return false;
            truncado_visto=true;r->truncado_gateway=d[v]=='1';
        }else if(igual_n(d+pos,i-pos,"x-furya-reader")){
            if(r->leitura_gateway||z-v!=1||d[v]!='1')return false;
            r->leitura_gateway=true;
        }else if(igual_n(d+pos,i-pos,"location")){
            if(r->localizacao[0]||z-v>=WEB_URL_MAX||v==z)return false;
            for(unsigned k=v;k<z;k++)if((uint8_t)d[k]<33||(uint8_t)d[k]>126)return false;
            memcpy(r->localizacao,d+v,z-v);r->localizacao[z-v]=0;
        }
        pos=(unsigned)e+2;
    }
    if(!final||!tamanho||!tipo||pos>n||n-pos!=tam)return false;
    if(!r->imagem)for(unsigned i=0;i<tam;i++){uint8_t c=(uint8_t)d[pos+i];if(c<32&&c!='\n'&&c!='\r'&&c!='\t')return false;}
    r->corpo=d+pos;r->tamanho=tam;*saida=plano;return true;
}
typedef struct {web_documento *doc;char atual[WEB_COLUNAS+1],href[WEB_URL_MAX];unsigned n,estilo,formulario;bool espaco,pre;} editor_web;
static void linha(editor_web *w){
    if(!w->n)return;
    if(w->doc->total>=WEB_LINHAS){w->doc->truncado=true;w->n=0;w->espaco=false;return;}
    web_linha *l=&w->doc->linhas[w->doc->total++];w->atual[w->n]=0;copiar_texto(l->texto,w->atual,sizeof l->texto);
    copiar_texto(l->href,w->href,sizeof l->href);l->estilo=w->estilo;l->formulario=w->formulario;w->n=0;w->espaco=false;
}
static unsigned utf8_n(const char *p,unsigned n){
    unsigned c=(uint8_t)*p,k=c<128?1:c>=0xc2&&c<=0xdf?2:c>=0xe0&&c<=0xef?3:c>=0xf0&&c<=0xf4?4:1;
    if(k>n)return 1;
    for(unsigned i=1;i<k;i++)if(((uint8_t)p[i]&0xc0)!=0x80)return 1;
    return k;
}
static void grafema(editor_web *w,const char *p,unsigned k){
    if(w->pre){
        if(k==1&&*p=='\r')return;
        if(k==1&&*p=='\n'){if(!w->n)w->atual[w->n++]=' ';linha(w);return;}
        if(k==1&&*p=='\t'){
            unsigned n=4-w->n%4;
            while(n--){if(w->n>=WEB_COLUNAS)linha(w);w->atual[w->n++]=' ';}
            return;
        }
        if(k==1&&(uint8_t)*p<32)return;
        if(w->n+k>WEB_COLUNAS)linha(w);
        memcpy(w->atual+w->n,p,k);w->n+=k;return;
    }
    if(k==1&&branco(*p)){w->espaco=w->n>0;return;}
    if(w->espaco&&w->n+1+k>WEB_COLUNAS)linha(w);
    if(w->espaco&&w->n)w->atual[w->n++]=' ';
    w->espaco=false;
    if(w->n+k>WEB_COLUNAS){
        unsigned pos=w->n;while(pos&&w->atual[pos-1]!=' ')pos--;
        if(pos){
            char resto[WEB_COLUNAS+1];unsigned tam=w->n-pos;
            memcpy(resto,w->atual+pos,tam);w->n=pos-1;linha(w);
            memcpy(w->atual,resto,tam);w->n=tam;
        }else linha(w);
    }
    if(w->n+k>WEB_COLUNAS)linha(w);
    memcpy(w->atual+w->n,p,k);w->n+=k;
}
static void letra(editor_web *w,char c){grafema(w,&c,1);}
static int entidade_digito(char c,unsigned base){
    unsigned n;if(c>='0'&&c<='9')n=(unsigned)(c-'0');else if(c>='a'&&c<='f')n=(unsigned)(c-'a'+10);else if(c>='A'&&c<='F')n=(unsigned)(c-'A'+10);else return -1;
    return n<base?(int)n:-1;
}
static unsigned entidade_numero(const char *s,unsigned n,char saida[4],unsigned *bytes){
    if(n<4||s[0]!='&'||s[1]!='#')return 0;
    unsigned i=2,base=10,v=0,digitos=0;
    if(i<n&&(s[i]=='x'||s[i]=='X')){base=16;i++;}
    while(i<n&&s[i]!=';'){
        int d=entidade_digito(s[i],base);if(d<0||++digitos>7||v>(0x10ffffu-(unsigned)d)/base)return 0;
        v=v*base+(unsigned)d;i++;
    }
    if(!digitos||i==n||!v||(v>=0xd800u&&v<=0xdfffu)||(v<32&&v!=9&&v!=10&&v!=13)||v==127)return 0;
    if(v<128){saida[0]=(char)v;*bytes=1;}
    else if(v<2048){saida[0]=(char)(0xc0|(v>>6));saida[1]=(char)(0x80|(v&63));*bytes=2;}
    else if(v<65536){saida[0]=(char)(0xe0|(v>>12));saida[1]=(char)(0x80|((v>>6)&63));saida[2]=(char)(0x80|(v&63));*bytes=3;}
    else{saida[0]=(char)(0xf0|(v>>18));saida[1]=(char)(0x80|((v>>12)&63));saida[2]=(char)(0x80|((v>>6)&63));saida[3]=(char)(0x80|(v&63));*bytes=4;}
    return i+1;
}
static void texto(editor_web *w,const char *p,unsigned n){
    for(unsigned i=0;i<n;i++){
        if(p[i]=='&'){
            char u[4];unsigned bytes=0,knum=entidade_numero(p+i,n-i,u,&bytes);
            if(knum){grafema(w,u,bytes);i+=knum-1;continue;}
            struct entidade{const char *s;char c;};
            static const struct entidade ent[]={{"amp;",'&'},{"lt;",'<'},{"gt;",'>'},{"quot;",'"'},{"apos;",'\''},{"nbsp;",' '}};
            bool achou=false;for(unsigned j=0;j<sizeof ent/sizeof ent[0];j++){
                size_t k=comprimento(ent[j].s);
                if(k<=n-i-1&&!web_memcmp(p+i+1,ent[j].s,k)){letra(w,ent[j].c);i+=(unsigned)k;achou=true;break;}
            }if(achou)continue;
        }unsigned k=utf8_n(p+i,n-i);grafema(w,p+i,k);i+=k-1;
    }
}
/* Parser estático: script e estilo são descartados; consultas GET textuais são descritas, nunca enviadas pelo parser. */
static void atributo(const char *p,unsigned n,const char *nome,char *saida,unsigned cap){
    unsigned i=0;
    while(i<n){
        while(i<n&&branco(p[i]))i++;
        unsigned a=i;
        while(i<n&&!branco(p[i])&&p[i]!='=')i++;
        bool chave=igual_n(p+a,i-a,nome);
        while(i<n&&branco(p[i]))i++;
        if(i==n)break;
        if(p[i]!='='){if(i==a)i++;continue;}i++;
        while(i<n&&branco(p[i]))i++;
        if(i==n)break;
        char q=p[i];bool com_aspas=q=='"'||q=='\'';if(com_aspas)i++;
        unsigned inicio=i;while(i<n&&(com_aspas?p[i]!=q:!branco(p[i])))i++;
        if(chave&&i>inicio&&i-inicio<cap){
            unsigned k=0;for(unsigned j=inicio;j<i;j++){
                if(i-j>=5&&!web_memcmp(p+j,"&amp;",5)){saida[k++]='&';j+=4;}
                else saida[k++]=p[j];
            }
            saida[k]=0;return;
        }
        if(com_aspas&&i<n)i++;
    }
}
/* Apenas consultas GET explícitas de um campo textual. Nenhuma credencial,
 * campo oculto, submissão automática ou mudança de origem é suportada. */
static bool form_nome(const char *s){
    if(!*s)return false;
    for(;*s;s++)if(!((*s>='a'&&*s<='z')||(*s>='A'&&*s<='Z')||(*s>='0'&&*s<='9')||*s=='_'||*s=='-'))return false;
    return true;
}
static unsigned origem_n(const char *s){
    unsigned i=comeca(s,"https://")?8:comeca(s,"http://")?7:0;if(!i)return 0;
    while(s[i]&&s[i]!='/'&&s[i]!='?'&&s[i]!='#')i++;
    return i;
}
bool web_form_url(const web_form *f,const char *base,const char *valor,char *saida){
    if(!f||!base||!valor||!saida||!form_nome(f->nome))return false;
    char normal[WEB_URL_MAX],rota[WEB_ROTA_MAX],alvo[WEB_URL_MAX];
    if(f->acao[0]=='?'||f->acao[0]=='#'||!web_url(f->acao[0]?f->acao:base,base,normal,rota))return false;
    unsigned a=origem_n(normal),b=origem_n(base);if(!a||a!=b||web_memcmp(normal,base,a))return false;
    unsigned n=0;while(normal[n]&&normal[n]!='?'&&normal[n]!='#'){alvo[n]=normal[n];n++;}
    if(n+comprimento(f->nome)+3>=sizeof alvo)return false;
    alvo[n++]='?';memcpy(alvo+n,f->nome,comprimento(f->nome));n+=(unsigned)comprimento(f->nome);alvo[n++]='=';
    static const char hex[]="0123456789ABCDEF";
    for(unsigned i=0;valor[i];i++){
        unsigned c=(uint8_t)valor[i];if(c<32||c==127)return false;
        bool simples=(c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='.'||c=='-'||c==' ';
        if(n+(simples?1:3)>=sizeof alvo)return false;
        if(simples)alvo[n++]=c==' '?'+':(char)c;else{alvo[n++]='%';alvo[n++]=hex[c>>4];alvo[n++]=hex[c&15];}
    }
    alvo[n]=0;return web_url(alvo,base,saida,rota);
}
/* Presença e valor: distingue atributos booleanos, vazios e inválidos. */
static int form_atributo(const char *p,unsigned n,const char *nome,char *saida,unsigned cap){
    unsigned i=0;int achou=0;
    while(i<n){
        while(i<n&&branco(p[i]))i++;
        if(i==n)break;
        unsigned ini=i;while(i<n&&!branco(p[i])&&p[i]!='=')i++;
        if(i==ini)return -1;
        bool chave=igual_n(p+ini,i-ini,nome);
        while(i<n&&branco(p[i]))i++;
        unsigned a=i,z=i;
        if(i<n&&p[i]=='='){
            i++;while(i<n&&branco(p[i]))i++;if(i==n)return -1;
            char q=p[i];bool aspas=q=='"'||q=='\'';if(aspas)i++;
            a=i;while(i<n&&(aspas?p[i]!=q:!branco(p[i])))i++;z=i;
            if(aspas){if(i==n)return -1;i++;}
        }
        if(chave){if(achou||z-a>=cap)return -1;memcpy(saida,p+a,z-a);saida[z-a]=0;achou=1;}
    }
    return achou;
}
bool web_ancora_valida(const char *nome){
    if(!nome)return false;
    unsigned n=0;for(;nome[n];n++){
        char c=nome[n];if(n>=WEB_ANCORA_MAX-1||!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'||c==':'))return false;
    }
    return true;
}
bool web_ancora_linha(const web_documento *doc,const char *nome,unsigned *l){
    if(!doc||!l||!doc->total||!web_ancora_valida(nome))return false;
    if(!*nome){*l=0;return true;}
    for(unsigned i=0;i<doc->total_ancoras;i++)if(!strcmp(doc->ancoras[i].nome,nome)){
        *l=doc->ancoras[i].linha<doc->total?doc->ancoras[i].linha:doc->total-1;return true;
    }
    return false;
}
static void ancora_registrar(editor_web *w,const char *nome){
    if(!nome[0]||!web_ancora_valida(nome)||w->doc->total_ancoras>=WEB_ANCORAS)return;
    for(unsigned i=0;i<w->doc->total_ancoras;i++)if(!strcmp(w->doc->ancoras[i].nome,nome))return;
    linha(w);unsigned i=w->doc->total_ancoras++;
    copiar_texto(w->doc->ancoras[i].nome,nome,sizeof w->doc->ancoras[i].nome);w->doc->ancoras[i].linha=w->doc->total;
}
bool web_documento_ler(web_documento *doc,const web_resposta *r){
    if(!doc||!r||!r->corpo||r->imagem||r->tamanho>WEB_CAP)return false;
    memset(doc,0,sizeof *doc);editor_web w={.doc=doc};
    if(!r->html){copiar_texto(doc->titulo,"Documento de texto",sizeof doc->titulo);
        for(unsigned i=0;i<r->tamanho;i++){char c=r->corpo[i];if(c=='\n')linha(&w);else if(c!='\r'){unsigned k=utf8_n(r->corpo+i,r->tamanho-i);grafema(&w,r->corpo+i,k);i+=k-1;}}linha(&w);return true;}
    const char *p=r->corpo;unsigned n=r->tamanho,i=0;
    bool em_titulo=false,em_head=false;unsigned titulo_n=0;char ignorar[8]="";
    bool form_aberto=false,form_valido=false;web_form f={0};unsigned campos=0;
    while(i<n){
        if(p[i]!='<'){
            unsigned inicio=i;while(i<n&&p[i]!='<')i++;
            if(em_titulo){for(unsigned j=inicio;j<i&&titulo_n<64;j++)if((uint8_t)p[j]>=32)doc->titulo[titulo_n++]=p[j];}
            else if(!em_head&&!ignorar[0])texto(&w,p+inicio,i-inicio);
            continue;
        }
        if(i+4<=n&&!web_memcmp(p+i,"<!--",4)){
            i+=4;while(i+3<=n&&web_memcmp(p+i,"-->",3))i++;i=i+3<=n?i+3:n;continue;
        }
        unsigned fim=i+1;char aspas=0;
        while(fim<n){char c=p[fim];if(aspas){if(c==aspas)aspas=0;}else if(c=='"'||c=='\'')aspas=c;else if(c=='>')break;fim++;}
        if(fim==n)break;
        unsigned inicio=i+1;bool fecha=inicio<fim&&p[inicio]=='/';if(fecha)inicio++;
        unsigned j=inicio;while(j<fim&&!branco(p[j])&&p[j]!='/')j++;
        unsigned k=j-inicio;const char *tag=p+inicio;i=fim+1;
        if(ignorar[0]){if(fecha&&igual_n(tag,k,ignorar))ignorar[0]=0;continue;}
        if(igual_n(tag,k,"script")||igual_n(tag,k,"style")){if(!fecha)copiar_texto(ignorar,igual_n(tag,k,"script")?"script":"style",sizeof ignorar);continue;}
        if(igual_n(tag,k,"title")){em_titulo=!fecha;continue;}
        if(igual_n(tag,k,"head")){em_head=!fecha;continue;}
        if(em_head||em_titulo)continue;
        if(igual_n(tag,k,"pre")){
            linha(&w);w.pre=!fecha;w.estilo=fecha?WEB_TEXTO:WEB_CODIGO;continue;
        }
        if(w.pre){if(igual_n(tag,k,"br"))letra(&w,'\n');continue;}
        if(!fecha&&!form_aberto){
            char id[WEB_ANCORA_MAX]="";
            int existe=form_atributo(p+j,fim-j,"id",id,sizeof id);
            if(existe==1)ancora_registrar(&w,id);
            else if(existe==0&&igual_n(tag,k,"a")&&form_atributo(p+j,fim-j,"name",id,sizeof id)==1)ancora_registrar(&w,id);
        }
        if(igual_n(tag,k,"form")){
            linha(&w);
            if(!fecha){
                if(form_aberto){form_valido=false;continue;}
                form_aberto=true;form_valido=true;campos=0;memset(&f,0,sizeof f);
                char metodo[16]="";
                int m=form_atributo(p+j,fim-j,"method",metodo,sizeof metodo);
                int a=form_atributo(p+j,fim-j,"action",f.acao,sizeof f.acao);
                if(m<0||a<0||(m>0&&!igual_n(metodo,(unsigned)comprimento(metodo),"get")))form_valido=false;
            }else if(form_aberto){
                if(form_valido&&campos==1&&doc->total_forms<WEB_FORMS){
                    unsigned id=doc->total_forms++;doc->forms[id]=f;
                    w.estilo=WEB_FORM;w.formulario=id;w.href[0]=0;
                    texto(&w,"[Consulta GET] ",15);texto(&w,f.nome,(unsigned)comprimento(f.nome));linha(&w);w.estilo=WEB_TEXTO;
                }else{w.estilo=WEB_TEXTO;w.href[0]=0;const char *msg="[Formulario nao suportado]";texto(&w,msg,(unsigned)comprimento(msg));linha(&w);}
                form_aberto=false;
            }
            continue;
        }
        if(form_aberto&&!fecha&&(igual_n(tag,k,"input")||igual_n(tag,k,"button")||igual_n(tag,k,"select")||igual_n(tag,k,"textarea"))){
            char tipo[24]="",nome[32]="",flag[2]="";
            int t=form_atributo(p+j,fim-j,"type",tipo,sizeof tipo);
            int m=form_atributo(p+j,fim-j,"name",nome,sizeof nome);
            int d=form_atributo(p+j,fim-j,"disabled",flag,sizeof flag);
            int a=form_atributo(p+j,fim-j,"formaction",flag,sizeof flag);
            int fm=form_atributo(p+j,fim-j,"formmethod",flag,sizeof flag);
            int fo=form_atributo(p+j,fim-j,"form",flag,sizeof flag);
            if(t<0||m<0||d!=0||a!=0||fm!=0||fo!=0){form_valido=false;continue;}
            bool entrada=igual_n(tag,k,"input");
            bool botao=igual_n(tag,k,"button");
            if((entrada||botao)&&(!m||!nome[0])&&((botao&&!t)||igual_n(tipo,(unsigned)comprimento(tipo),"submit")))continue;
            if(!entrada||!form_nome(nome)||(t>0&&!igual_n(tipo,(unsigned)comprimento(tipo),"text")&&!igual_n(tipo,(unsigned)comprimento(tipo),"search"))||++campos>1)form_valido=false;
            else copiar_texto(f.nome,nome,sizeof f.nome);
            continue;
        }
        if(igual_n(tag,k,"a")){
            linha(&w);w.href[0]=0;w.estilo=WEB_TEXTO;
            if(!fecha){atributo(p+j,fim-j,"href",w.href,sizeof w.href);if(w.href[0])w.estilo=WEB_LINK;}
        }else if(!fecha&&igual_n(tag,k,"img")){
            char src[WEB_URL_MAX]="",alt[128]="",href_anterior[WEB_URL_MAX];
            unsigned estilo_anterior=w.estilo;
            atributo(p+j,fim-j,"src",src,sizeof src);atributo(p+j,fim-j,"alt",alt,sizeof alt);
            linha(&w);copiar_texto(href_anterior,w.href,sizeof href_anterior);
            if(!w.href[0]&&src[0]&&!comeca(src,"data:")){copiar_texto(w.href,src,sizeof w.href);w.estilo=WEB_LINK;}
            else if(!w.href[0])w.estilo=WEB_TEXTO;
            texto(&w,"[Imagem] ",9);
            const char *legenda=alt[0]?alt:"Abrir imagem";
            texto(&w,legenda,(unsigned)comprimento(legenda));linha(&w);
            copiar_texto(w.href,href_anterior,sizeof w.href);w.estilo=estilo_anterior;
        }else if(igual_n(tag,k,"h1")||igual_n(tag,k,"h2")||igual_n(tag,k,"h3")||igual_n(tag,k,"h4")||igual_n(tag,k,"h5")||igual_n(tag,k,"h6")){
            linha(&w);w.estilo=fecha?WEB_TEXTO:WEB_TITULO;
        }else if(igual_n(tag,k,"td")||igual_n(tag,k,"th")){
            if(!fecha&&w.n)texto(&w," | ",3);
        }else if(igual_n(tag,k,"tr")||igual_n(tag,k,"table"))linha(&w);
        else if(igual_n(tag,k,"blockquote")){
            linha(&w);if(!fecha)texto(&w,"> ",2);
        }else if(igual_n(tag,k,"p")||igual_n(tag,k,"div")||igual_n(tag,k,"br")||igual_n(tag,k,"li")||igual_n(tag,k,"ul")||igual_n(tag,k,"section")||igual_n(tag,k,"article")||igual_n(tag,k,"hr")){
            linha(&w);if(!fecha&&igual_n(tag,k,"li"))texto(&w,"- ",2);
        }
    }
    linha(&w);if(!doc->titulo[0])copiar_texto(doc->titulo,"Documento HTML",sizeof doc->titulo);return true;
}

unsigned web_buscar(const web_documento *doc,const char *consulta,unsigned ordem,unsigned *linha_saida,unsigned *coluna_saida){
    if(linha_saida)*linha_saida=UINT32_MAX;
    if(coluna_saida)*coluna_saida=UINT32_MAX;
    if(!doc||!consulta||!*consulta)return 0;
    unsigned k=(unsigned)comprimento(consulta),total=0;
    if(k>WEB_COLUNAS)return 0;
    for(unsigned i=0;i<doc->total&&i<WEB_LINHAS;i++){
        const char *s=doc->linhas[i].texto;unsigned n=(unsigned)comprimento(s);
        if(k>n)continue;
        for(unsigned p=0;p+k<=n;p++){
            unsigned j=0;
            while(j<k&&minusculo(s[p+j])==minusculo(consulta[j]))j++;
            if(j==k){
                total++;
                if(total==ordem){if(linha_saida)*linha_saida=i;if(coluna_saida)*coluna_saida=p;}
            }
        }
    }
    return total;
}
