#include "dns.h"
static uint16_t r16(const uint8_t *p){return (uint16_t)((p[0]<<8)|p[1]);}
static uint32_t r32(const uint8_t *p){return ((uint32_t)r16(p)<<16)|r16(p+2);}
static void w16(uint8_t *p,uint16_t v){p[0]=(uint8_t)(v>>8);p[1]=(uint8_t)v;}
static char baixa(char c){return c>='A'&&c<='Z'?(char)(c+32):c;}
static bool nome_igual(const char *a,const char *b){while(*a&&baixa(*a)==baixa(*b)){a++;b++;}return baixa(*a)==baixa(*b);}
static bool letra(char c){c=baixa(c);return c>='a'&&c<='z';}
static bool alnum(char c){return letra(c)||(c>='0'&&c<='9');}
bool dns_nome_valido(const char *nome){
    if(!nome)return false;
    unsigned n=0,rotulo=0;bool ponto=false;
    while(nome[n]){
        char c=nome[n];
        if(n>=DNS_NOME_MAX-1)return false;
        if(c=='.'){if(!rotulo||nome[n-1]=='-')return false;rotulo=0;ponto=true;}
        else{if(!alnum(c)&&!(c=='-'&&rotulo))return false;if(++rotulo>63)return false;}
        n++;
    }
    return ponto&&rotulo&&nome[n-1]!='-';
}
bool dns_ipv4_publico(const uint8_t p[4]){
    unsigned a=p[0],b=p[1],c=p[2];
    if(a==0||a==10||a==127||a>=224||(a==100&&b>=64&&b<=127)||
       (a==169&&b==254)||(a==172&&b>=16&&b<=31)||(a==192&&b==168)||
       (a==192&&b==0&&(c==0||c==2))||(a==192&&b==88&&c==99)||
       (a==198&&(b==18||b==19))||(a==198&&b==51&&c==100)||(a==203&&b==0&&c==113))return false;
    return true;
}
bool dns_ipv4_literal(const char *s,uint8_t ip[4]){
    if(!s||!ip)return false;
    uint8_t b[4];
    for(unsigned i=0;i<4;i++){
        unsigned v=0,n=0;
        while(*s>='0'&&*s<='9'){
            if(++n>3)return false;
            v=v*10+(unsigned)(*s++-'0');if(v>255)return false;
        }
        if(!n||(i<3?*s!='.':*s!=0))return false;
        b[i]=(uint8_t)v;if(i<3)s++;
    }
    memcpy(ip,b,4);return true;
}
unsigned dns_pedido(const char *nome,uint16_t id,uint8_t *saida,unsigned cap){
    if(!dns_nome_valido(nome)||!saida)return 0;
    /* QNAME: um byte adicional para comprimento, outro para raiz;
       o texto contém um ponto por separador. Cabeçalho12 e tipo/classe4. */
    unsigned tamanho=18u+(unsigned)comprimento(nome);
    if(cap<tamanho)return 0;
    memset(saida,0,12);w16(saida,id);w16(saida+2,0x0100);w16(saida+4,1);
    unsigned w=12;
    const char *p=nome;
    while(*p){
        unsigned k=0;while(p[k]&&p[k]!='.')k++;
        if(w+k+6>cap)return 0;
        saida[w++]=(uint8_t)k;
        for(unsigned i=0;i<k;i++)saida[w++]=(uint8_t)baixa(p[i]);
        p+=k;if(*p)p++;
    }
    saida[w++]=0;w16(saida+w,1);w+=2;w16(saida+w,1);w+=2;return w;
}
/* Nome DNS comprimido. Ponteiros para trás, no máximo 16 saltos, sem ciclos.
 * pos avança pelo nome codificado original, não pela expansão. */
static bool ler_nome(const uint8_t *d,unsigned n,unsigned *pos,char *out){
    unsigned p=*pos,w=0,saltos=0;bool pulou=false;
    while(p<n){
        unsigned k=d[p++];
        if((k&0xc0)==0xc0){
            if(p>=n||++saltos>16)return false;
            unsigned alvo=((k&63u)<<8)|d[p++];
            if(alvo>=p-2||alvo<12)return false;
            if(!pulou){*pos=p;pulou=true;}p=alvo;continue;
        }
        if(k>63||k>n-p)return false;
        if(!k){
            if(!pulou)*pos=p;
            out[w]=0;return w&&dns_nome_valido(out);
        }
        if(w){if(w+1>=DNS_NOME_MAX)return false;out[w++]='.';}
        if(k>=DNS_NOME_MAX-w)return false;
        /* Não permitir que caracteres de um rótulo alterem a estrutura
         * textual: ponto e NUL wire não equivalem a separador/terminador.
         * Política LDH já adotada no pedido, aplicada antes da cópia. */
        for(unsigned i=0;i<k;i++){
            char c=(char)d[p++];
            if(!alnum(c)&&!(c=='-'&&i&&i+1<k))return false;
            out[w++]=baixa(c);
        }
    }
    return false;
}
typedef struct {char nome[DNS_NOME_MAX],alias[DNS_NOME_MAX];uint8_t ip[4];bool a;uint32_t ttl;} registro_dns;
int dns_resposta_ttl(const uint8_t *d,unsigned n,uint16_t id,const char *nome,uint8_t ip[4],uint32_t *ttl){
    if(ttl)*ttl=0;
    if(!d||!ip||!dns_nome_valido(nome)||n<12||n>DNS_PACOTE_MAX||r16(d)!=id)return -22;
    unsigned flags=r16(d+2),qtd=r16(d+6);
    if(!(flags&0x8000)||(flags&0x7800)||r16(d+4)!=1||qtd>32)return -22;
    unsigned rcode=flags&15;
    unsigned p=12;char q[DNS_NOME_MAX];
    if(!ler_nome(d,n,&p,q)||!nome_igual(q,nome)||p+4>n||r16(d+p)!=1||r16(d+p+2)!=1)return -22;
    p+=4;
    /* TC só é significativo depois de validar a pergunta inteira. */
    if(flags&0x0200)return -11;
    if(rcode==3)return -2;
    if(rcode)return -22;
    registro_dns reg[16];unsigned usados=0;
    for(unsigned i=0;i<qtd;i++){
        char a[DNS_NOME_MAX];
        if(!ler_nome(d,n,&p,a)||p+10>n)return -22;
        unsigned tipo=r16(d+p),classe=r16(d+p+2),tam=r16(d+p+8);uint32_t segundos=r32(d+p+4);p+=10;
        if(tam>n-p)return -22;
        if(classe==1&&(tipo==1||tipo==5)){
            if(usados>=16)return -22;
            registro_dns *r=&reg[usados++];
            copiar_texto(r->nome,a,sizeof r->nome);r->a=tipo==1;r->ttl=segundos;
            if(r->a){if(tam!=4)return -22;memcpy(r->ip,d+p,4);}
            else{unsigned fim=p;if(!ler_nome(d,n,&fim,r->alias)||fim!=p+tam)return -22;}
        }
        p+=tam;
    }
    copiar_texto(q,nome,sizeof q);uint32_t menor=UINT32_MAX;
    for(unsigned passo=0;passo<8;passo++){
        const char *alias=0;const uint8_t *publico=0;
        uint32_t ttl_conjunto=UINT32_MAX;bool tem_a=false;
        for(unsigned i=0;i<usados;i++)if(nome_igual(reg[i].nome,q)){
            if(reg[i].ttl<ttl_conjunto)ttl_conjunto=reg[i].ttl;
            if(reg[i].a){
                tem_a=true;
                if(!publico&&dns_ipv4_publico(reg[i].ip))publico=reg[i].ip;
            }else{
                if(alias&&!nome_igual(alias,reg[i].alias))return -22;
                alias=reg[i].alias;
            }
        }
        /* A e CNAME não podem coexistir no mesmo nome. Não publicar um A
           antes de verificar todo o conjunto; a ordem do pacote é irrelevante. */
        if(tem_a&&alias)return -22;
        if(ttl_conjunto<menor)menor=ttl_conjunto;
        if(publico){memcpy(ip,publico,4);if(ttl)*ttl=menor;return 0;}
        if(!alias)return -2;
        copiar_texto(q,alias,sizeof q);
    }
    return -22;
}


int dns_resposta(const uint8_t *d,unsigned n,uint16_t id,const char *nome,uint8_t ip[4]){
    return dns_resposta_ttl(d,n,id,nome,ip,0);
}
void dns_cache_limpar(dns_cache *c){if(c)memset(c,0,sizeof *c);}
static bool cache_viva(dns_cache_entrada *e,uint32_t agora){
    if(e->usado&&(int32_t)(agora-e->expira)>=0)e->usado=false;
    return e->usado;
}
bool dns_cache_ler(dns_cache *c,const char *nome,uint32_t agora,uint8_t ip[4]){
    if(!c||!ip||!dns_nome_valido(nome))return false;
    for(unsigned i=0;i<DNS_CACHE_MAX;i++){
        dns_cache_entrada *e=&c->entradas[i];
        if(cache_viva(e,agora)&&nome_igual(nome,e->nome)&&dns_ipv4_publico(e->ip)){memcpy(ip,e->ip,4);return true;}
    }return false;
}
void dns_cache_gravar(dns_cache *c,const char *nome,const uint8_t ip[4],uint32_t agora,uint32_t duracao){
    if(!c||!ip||!dns_nome_valido(nome)||!dns_ipv4_publico(ip))return;
    unsigned livre=DNS_CACHE_MAX,igual=DNS_CACHE_MAX;
    for(unsigned i=0;i<DNS_CACHE_MAX;i++){
        dns_cache_entrada *e=&c->entradas[i];
        if(!cache_viva(e,agora)){if(livre==DNS_CACHE_MAX)livre=i;continue;}
        if(nome_igual(nome,e->nome)){igual=i;break;}
    }
    /* TTL zero invalida um resultado anterior; não guarda negativos. */
    if(!duracao){if(igual<DNS_CACHE_MAX)c->entradas[igual].usado=false;return;}
    unsigned i=igual<DNS_CACHE_MAX?igual:livre<DNS_CACHE_MAX?livre:(c->proxima++%DNS_CACHE_MAX);
    dns_cache_entrada *e=&c->entradas[i];e->usado=true;e->expira=agora+(duracao>30000u?30000u:duracao);
    copiar_texto(e->nome,nome,sizeof e->nome);memcpy(e->ip,ip,4);
}
unsigned dns_cache_total(dns_cache *c,uint32_t agora){
    unsigned n=0;if(c)for(unsigned i=0;i<DNS_CACHE_MAX;i++)if(cache_viva(&c->entradas[i],agora))n++;
    return n;
}
