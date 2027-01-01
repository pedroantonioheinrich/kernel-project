#include "dns.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
size_t comprimento(const char *s){return strlen(s);}
void copiar_texto(char *d,const char *s,size_t cap){if(!cap)return;size_t n=strlen(s);if(n>=cap)n=cap-1;memcpy(d,s,n);d[n]=0;}
int main(void){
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
    d[2]=0x81;d[7]=2;
    /* CNAME example.com -> cdn.example.com, entrada A comprimida no alias. */
    uint8_t cname[]={0xc0,0x0c,0,5,0,1,0,0,0,1,0,6,3,'c','d','n',0xc0,0x0c};
    memcpy(d+n,cname,sizeof cname);unsigned m=n+sizeof cname;
    a[0]=0xc0;a[1]=(uint8_t)(n+12);memcpy(d+m,a,sizeof a);
    assert(dns_resposta_ttl(d,m+sizeof a,0x1234,"example.com",ip,&ttl)==0&&ip[0]==93&&ttl==1);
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
    puts("OK DNS: pergunta, A/CNAME, compressao, limites, origem da consulta e bloqueio IPv4 privado.");
}
