#include "dns.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
size_t comprimento(const char *s){return strlen(s);}
void copiar_texto(char *d,const char *s,size_t cap){if(!cap)return;size_t n=strlen(s);if(n>=cap)n=cap-1;memcpy(d,s,n);d[n]=0;}
/* Cada rótulo wire precisa corresponder a um rótulo do nome textual.
 * Ponto/NUL embutidos não podem fabricar outra pergunta ou dono. */
static unsigned pergunta_wire(uint8_t *d,const uint8_t *wire,unsigned nw){
    memset(d,0,512);d[0]=0x12;d[1]=0x34;d[2]=0x81;d[3]=0x80;d[5]=1;d[7]=1;
    memcpy(d+12,wire,nw);unsigned n=12+nw;
    d[n++]=0;d[n++]=1;d[n++]=0;d[n++]=1;
    return n;
}
static void testar_rotulos_wire(void){
    uint8_t d[512],ip[4],a[]={0xc0,0x0c,0,1,0,1,0,0,0,60,0,4,93,184,215,14};
    const uint8_t ponto[]={11,'e','x','a','m','p','l','e','.','c','o','m',0};
    const uint8_t nul[]={7,'e','x','a','m','p','l','e',8,'c','o','m',0,'e','v','i','l',0};
    const uint8_t *casos[]={ponto,nul};
    const unsigned tamanhos[]={sizeof ponto,sizeof nul};
    for(unsigned i=0;i<2;i++){
        unsigned n=pergunta_wire(d,casos[i],tamanhos[i]);memcpy(d+n,a,sizeof a);
        memset(ip,0x55,4);uint32_t ttl=99;
        assert(dns_resposta_ttl(d,n+sizeof a,0x1234,"example.com",ip,&ttl)==-22&&ttl==0&&!memcmp(ip,"UUUU",4));
        /* Pergunta legítima, nome dono da resposta com o rótulo falso. */
        n=dns_pedido("example.com",0x1234,d,sizeof d);d[2]=0x81;d[3]=0x80;d[7]=1;
        memcpy(d+n,casos[i],tamanhos[i]);memcpy(d+n+tamanhos[i],a+2,sizeof a-2);
        ttl=99;assert(dns_resposta_ttl(d,n+tamanhos[i]+sizeof a-2,0x1234,"example.com",ip,&ttl)==-22&&ttl==0&&!memcmp(ip,"UUUU",4));
    }
    /* Todos os 256 octetos no interior do rótulo, com pergunta coerente
       apenas para alfanumérico ou hífen; caixa ASCII permanece equivalente. */
    for(unsigned x=0;x<256;x++){
        uint8_t wire[]={3,'a',(uint8_t)x,'b',3,'c','o','m',0};
        char nome[]={'a',(char)x,'b','.','c','o','m',0};
        unsigned n=pergunta_wire(d,wire,sizeof wire);memcpy(d+n,a,sizeof a);
        bool ok=(x>='a'&&x<='z')||(x>='A'&&x<='Z')||(x>='0'&&x<='9')||x=='-';
        uint32_t ttl=99;memset(ip,0x55,4);
        int r=dns_resposta_ttl(d,n+sizeof a,0x1234,ok?nome:"a-b.com",ip,&ttl);
        assert(ok?(r==0&&ttl==60&&ip[0]==93):(r==-22&&ttl==0&&!memcmp(ip,"UUUU",4)));
    }
    puts("OK DNS rótulos wire: ponto/NUL embutidos, dono falso e todos 256 octetos.");
}
int main(void){
    testar_rotulos_wire();
    uint32_t ttl;uint8_t d[512],ip[4];unsigned n=dns_pedido("example.com",0x1234,d,sizeof d);
    assert(n==29&&d[0]==0x12&&d[1]==0x34&&d[2]==1);
    assert(dns_nome_valido("WwW.Example.com")&&!dns_nome_valido("-bad.com")&&!dns_nome_valido("a..b")&&!dns_nome_valido("localhost")&&!dns_nome_valido("http://example.com"));
    d[2]=0x81;d[3]=0x80;d[7]=1;
    uint8_t a[]={0xc0,0x0c,0,1,0,1,0,0,0,60,0,4,93,184,215,14};
    memcpy(d+n,a,sizeof a);assert(dns_resposta_ttl(d,n+sizeof a,0x1234,"Example.COM",ip,&ttl)==0&&ip[0]==93&&ip[3]==14&&ttl==60);
    assert(dns_resposta(d,n+sizeof a,0x1235,"example.com",ip)==-22);
    assert(dns_resposta(d,n+sizeof a,0x1234,"other.example",ip)==-22);
    assert(dns_resposta(d,n+sizeof a-1,0x1234,"example.com",ip)==-22);
    d[n+12]=127;assert(dns_resposta(d,n+sizeof a,0x1234,"example.com",ip)==-2);
    d[n+12]=93;d[n]=0xc0;d[n+1]=(uint8_t)n;assert(dns_resposta(d,n+sizeof a,0x1234,"example.com",ip)==-22);
    d[n+1]=12;d[2]|=2;assert(dns_resposta(d,n+sizeof a,0x1234,"example.com",ip)==-11);
    assert(dns_resposta(d,n+sizeof a,0x1234,"other.example",ip)==-22);
    assert(dns_resposta(d,n-1,0x1234,"example.com",ip)==-22);
    d[2]=0x81;d[7]=2;
    /* RRset multiplo: TTL mínimo e primeiro endereço público. */
    uint8_t a2[sizeof a];memcpy(a2,a,sizeof a);a2[9]=3;a2[12]=8;a2[13]=8;a2[14]=8;a2[15]=8;
    memcpy(d+n,a,sizeof a);memcpy(d+n+sizeof a,a2,sizeof a2);
    assert(dns_resposta_ttl(d,n+sizeof a+sizeof a2,0x1234,"example.com",ip,&ttl)==0&&ip[0]==93&&ttl==3);
    memcpy(d+n,a2,sizeof a2);memcpy(d+n+sizeof a2,a,sizeof a);
    assert(dns_resposta_ttl(d,n+sizeof a+sizeof a2,0x1234,"example.com",ip,&ttl)==0&&ip[0]==8&&ttl==3);
    /* CNAME example.com -> cdn.example.com, entrada A comprimida no alias. */
    uint8_t cname[]={0xc0,0x0c,0,5,0,1,0,0,0,1,0,6,3,'c','d','n',0xc0,0x0c};
    memcpy(d+n,cname,sizeof cname);unsigned m=n+sizeof cname;
    a[0]=0xc0;a[1]=(uint8_t)(n+12);memcpy(d+m,a,sizeof a);
    assert(dns_resposta_ttl(d,m+sizeof a,0x1234,"example.com",ip,&ttl)==0&&ip[0]==93&&ttl==1);
    /* CNAME + A no mesmo dono: erro em ambas as ordens, sem alterar IP. */
    a[1]=12;memset(ip,0x55,4);
    memcpy(d+n,cname,sizeof cname);memcpy(d+n+sizeof cname,a,sizeof a);
    assert(dns_resposta_ttl(d,n+sizeof cname+sizeof a,0x1234,"example.com",ip,&ttl)==-22&&ttl==0&&ip[0]==0x55);
    memcpy(d+n,a,sizeof a);memcpy(d+n+sizeof a,cname,sizeof cname);
    assert(dns_resposta_ttl(d,n+sizeof cname+sizeof a,0x1234,"example.com",ip,&ttl)==-22&&ttl==0&&ip[0]==0x55);
    /* Dados de tamanho aleatório não devem sair dos buffers nem publicar IP ao falhar. */
    uint32_t rng=0x13372027u;
    for(unsigned rodada=0;rodada<100000;rodada++){
        rng=rng*1664525u+1013904223u;unsigned len=rng%sizeof d;
        for(unsigned k=0;k<len;k++){rng=rng*1664525u+1013904223u;d[k]=(uint8_t)(rng>>24);}
        memset(ip,0x55,4);ttl=99;
        int r=dns_resposta_ttl(d,len,0x1234,"example.com",ip,&ttl);
        assert(r<0&&ttl==0&&ip[0]==0x55&&ip[1]==0x55&&ip[2]==0x55&&ip[3]==0x55);
    }
    /* Mutação dirigida de resposta válida: alcança validação de nomes,
       flags, RDLENGTH e compressão, sem depender do acaso acertar o ID. */
    uint8_t modelo[512];unsigned base=dns_pedido("example.com",0x1234,modelo,sizeof modelo);
    modelo[2]=0x81;modelo[3]=0x80;modelo[7]=1;memcpy(modelo+base,a,sizeof a);
    unsigned total=base+sizeof a;
    for(unsigned rodada=0;rodada<100000;rodada++){
        memcpy(d,modelo,total);rng=rng*1664525u+1013904223u;
        unsigned pos=2u+rng%(total-2u);rng=rng*1664525u+1013904223u;d[pos]=(uint8_t)(rng>>24);
        unsigned len=rodada%4u?total:rodada%total;
        memset(ip,0x55,4);ttl=99;
        int r=dns_resposta_ttl(d,len,0x1234,"example.com",ip,&ttl);
        if(r==0)assert(dns_ipv4_publico(ip));
        else assert(ttl==0&&ip[0]==0x55&&ip[1]==0x55&&ip[2]==0x55&&ip[3]==0x55);
    }
    dns_cache c={0};uint8_t publico[]={93,184,215,14},privado[]={127,0,0,1};
    dns_cache_gravar(&c,"Example.com",publico,UINT32_MAX-20,100);
    assert(dns_cache_ler(&c,"example.COM",10,ip)&&ip[0]==93&&dns_cache_total(&c,10)==1);
    assert(!dns_cache_ler(&c,"example.com",79,ip)&&dns_cache_total(&c,79)==0);
    dns_cache_gravar(&c,"example.com",publico,100,3000000);
    assert(dns_cache_ler(&c,"example.com",30099,ip)&&!dns_cache_ler(&c,"example.com",30100,ip));
    dns_cache_gravar(&c,"example.com",publico,40,10);dns_cache_gravar(&c,"example.com",publico,41,0);
    dns_cache_gravar(&c,"private.example",privado,40,100);
    assert(dns_cache_total(&c,41)==0);
    dns_cache_gravar(&c,"example.com",publico,50,60);dns_cache_limpar(&c);assert(!dns_cache_ler(&c,"example.com",51,ip));
    assert(!dns_ipv4_publico((uint8_t[]){10,0,0,1})&&!dns_ipv4_publico((uint8_t[]){100,64,0,1})&&!dns_ipv4_publico((uint8_t[]){169,254,1,1})&&!dns_ipv4_publico((uint8_t[]){192,168,1,1})&&!dns_ipv4_publico((uint8_t[]){203,0,113,1})&&dns_ipv4_publico((uint8_t[]){8,8,8,8}));
    puts("OK DNS: pergunta, A/CNAME, compressao, limites, TTL minimo, conflito de RRset, 200 mil pacotes fuzz e bloqueio IPv4 privado.");
}
