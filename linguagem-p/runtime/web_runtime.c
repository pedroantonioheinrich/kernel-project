/* O mesmo validador HTTP e de URLs usado pelo Furya Web, sem rede do host
 * diretamente. Apenas o socket protegido do guest acessa o laboratório. */
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "abi.h"
#include "lp_gc.h"
#include "../../nucleo/web.c"

size_t comprimento(const char *s){return strlen(s);}
void copiar_texto(char *dest,const char *src,size_t cap){
    if(!cap)return;
    size_t i=0;while(i+1<cap&&src[i]){dest[i]=src[i];i++;}dest[i]=0;
}
static char *falha_http(const char *msg,int32_t codigo){
    printf("P REDE: %s (%d).\n",msg,codigo);return lp_gc_duplicar_texto("");
}
static int32_t receber(const char *rota,char *buf,unsigned *total){
    static const char inicio[]="GET ",fim[]=" HTTP/1.0\r\nHost: 10.0.2.100:8080\r\nConnection: close\r\n\r\n";
    char pedido[SISTEMA_SOCKET_PEDIDO_MAX];
    unsigned a=sizeof inicio-1,b=(unsigned)strlen(rota),c=sizeof fim-1;
    if(a+b+c>sizeof pedido)return -22;
    memcpy(pedido,inicio,a);memcpy(pedido+a,rota,b);memcpy(pedido+a+b,fim,c);
    int32_t d=socket_abrir();if(d<0)return d;
    int32_t r=-110;
    for(unsigned i=0;i<150;i++){
        r=socket_estado(d);if(r!=0)break;sistema_dormir(5);r=-110;
    }
    if(r!=1){socket_fechar(d);return r<0?r:-5;}
    r=socket_enviar(d,pedido,a+b+c);
    if(r!=(int32_t)(a+b+c)){socket_fechar(d);return r<0?r:-5;}
    *total=0;r=-110;
    for(unsigned i=0;i<600;i++){
        unsigned cap=WEB_CAP-*total;unsigned k=cap>SISTEMA_SOCKET_LEITURA_MAX?SISTEMA_SOCKET_LEITURA_MAX:cap;
        char resto;
        int32_t n=socket_ler(d,k?buf+*total:&resto,k?k:1);
        if(n==-11){sistema_dormir(5);continue;}
        if(n<0){r=n;break;}
        if(!n){r=0;break;}
        if((unsigned)n>cap){r=-75;break;}
        *total+=(unsigned)n;
    }
    socket_fechar(d);return r;
}
char *furya_lp_http_get(const char *entrada){
    char url[WEB_URL_MAX],rota[WEB_ROTA_MAX],proxima[WEB_URL_MAX],nova_rota[WEB_ROTA_MAX];
    if(!web_url(entrada,0,url,rota))return falha_http("endereco invalido",-22);
    char *buf=lp_gc_alocar(WEB_CAP+1u);if(!buf)return falha_http("memoria insuficiente",-12);
    for(unsigned salto=0;salto<=3;salto++){
        unsigned n=0;int32_t r=receber(rota,buf,&n);
        if(r<0)return falha_http(r==-100?"rede indisponivel":r==-16?"socket ocupado":"falha na conexao",r);
        buf[n]=0;
        web_resposta resposta;
        if(!web_http_resposta(buf,n,&resposta))return falha_http("resposta HTTP invalida",-5);
        if(resposta.codigo>=300&&resposta.codigo<400&&resposta.localizacao[0]){
            if(salto==3||!web_url(resposta.localizacao,url,proxima,nova_rota))return falha_http("redirecionamento recusado",-22);
            copiar_texto(url,proxima,sizeof url);copiar_texto(rota,nova_rota,sizeof rota);continue;
        }
        if(resposta.imagem)return falha_http("requisitar aceita somente texto",-22);
        printf("P REDE: HTTP %u\n",resposta.codigo);
        if(resposta.codigo<200||resposta.codigo>=300)return lp_gc_duplicar_texto("");
        if(resposta.truncado_gateway||resposta.leitura_gateway)return falha_http("resposta parcial ou reduzida recusada",-75);
        char *texto=lp_gc_alocar((size_t)resposta.tamanho+1u);
        if(!texto)return falha_http("memoria insuficiente",-12);
        memcpy(texto,resposta.corpo,resposta.tamanho);texto[resposta.tamanho]=0;
        return texto;
    }
    return falha_http("redirecionamentos demais",-22);
}
