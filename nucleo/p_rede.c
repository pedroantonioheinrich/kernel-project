#include "p_interno.h"
#include "rede.h"
#include "web.h"
#define DONO_HTTP_P 0x20000u
/* Não há socket arbitrário na VM P. O mesmo validador/gateway do navegador
 * fornece apenas GET para URLs HTTP/HTTPS, e apenas um pedido P por vez. */
static struct {
    uint32_t pid,prazo;
    bool enviado;
    unsigned recebidos,redirecoes;
    char url[WEB_URL_MAX],rota[WEB_ROTA_MAX],buf[WEB_CAP+1];
} http;
void p_http_cancelar(uint32_t pid){
    if(!pid||http.pid!=pid)return;
    rede_socket_liberar(DONO_HTTP_P);http.pid=0;http.enviado=false;http.recebidos=0;
}
static int32_t terminar(int32_t r){uint32_t pid=http.pid;p_http_cancelar(pid);return r;}
int32_t p_http_iniciar(uint32_t pid,const char *url){
    if(!pid||!url)return -22;
    if(http.pid)return -16;
    if(!web_url(url,0,http.url,http.rota))return -22;
    int32_t r=rede_socket_abrir(DONO_HTTP_P);if(r<0)return r;
    http.pid=pid;http.prazo=p_tempo_pulsos()+1500u;http.enviado=false;http.recebidos=http.redirecoes=0;
    return 0;
}
static int32_t redirecionar(const char *local){
    if(web_url_externa(http.url)||local[0]!='/'||local[1]=='/'||++http.redirecoes>3)return terminar(-22);
    char u[WEB_URL_MAX],r[WEB_ROTA_MAX];
    if(!web_url(local,http.url,u,r))return terminar(-22);
    rede_socket_liberar(DONO_HTTP_P);
    int32_t d=rede_socket_abrir(DONO_HTTP_P);if(d<0)return terminar(d);
    copiar_texto(http.url,u,sizeof http.url);copiar_texto(http.rota,r,sizeof http.rota);
    http.recebidos=0;http.enviado=false;return -11;
}
int32_t p_http_atualizar(uint32_t pid,char *saida,unsigned cap,bool permitir_trecho,bool *parcial){
    if(!pid||http.pid!=pid||!saida||!cap||!parcial)return -22;
    *parcial=false;
    if((int32_t)(p_tempo_pulsos()-http.prazo)>=0)return terminar(-110);
    int32_t estado=rede_socket_estado(DONO_HTTP_P,1);
    if(estado<0)return terminar(estado);
    if(!estado)return -11;
    if(!http.enviado){
        char pedido[WEB_PEDIDO_MAX];static const char ini[]="GET ",fim[]=" HTTP/1.0\r\nHost: 10.0.2.100:8080\r\nConnection: close\r\n\r\n";
        unsigned a=sizeof ini-1,b=(unsigned)comprimento(http.rota),c=sizeof fim-1;
        if(a+b+c>sizeof pedido)return terminar(-22);
        memcpy(pedido,ini,a);memcpy(pedido+a,http.rota,b);memcpy(pedido+a+b,fim,c);
        int32_t r=rede_socket_enviar(DONO_HTTP_P,1,(const uint8_t*)pedido,a+b+c);
        if(r==-11)return -11;
        if(r!=(int32_t)(a+b+c))return terminar(r<0?r:-5);
        http.enviado=true;
    }
    for(unsigned i=0;i<8;i++){
        uint8_t buf[256];int32_t n=rede_socket_ler(DONO_HTTP_P,1,buf,sizeof buf);
        if(n==-11)return -11;
        if(n<0)return terminar(n);
        if(n==0){
            web_resposta resposta;http.buf[http.recebidos]=0;
            if(!web_http_resposta(http.buf,http.recebidos,&resposta)||resposta.imagem)return terminar(-22);
            if(resposta.codigo>=300&&resposta.codigo<400&&resposta.localizacao[0])return redirecionar(resposta.localizacao);
            if(resposta.codigo<200||resposta.codigo>=300)return terminar(-(int32_t)resposta.codigo);
            if((resposta.tamanho>=cap||resposta.truncado_gateway||resposta.leitura_gateway)&&!permitir_trecho)return terminar(-75);
            unsigned k=resposta.tamanho;
            if(k>=cap){k=cap-1;while(k&&((uint8_t)resposta.corpo[k]&0xc0)==0x80)k--;*parcial=true;}
            if(resposta.truncado_gateway||resposta.leitura_gateway)*parcial=true;
            memcpy(saida,resposta.corpo,k);saida[k]=0;return terminar((int32_t)k);
        }
        if((unsigned)n>WEB_CAP-http.recebidos)return terminar(-75);
        memcpy(http.buf+http.recebidos,buf,(unsigned)n);http.recebidos+=(unsigned)n;
    }
    return -11;
}
