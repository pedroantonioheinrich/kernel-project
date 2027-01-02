#include "web_direto.h"
#include <stdio.h>
#include <string.h>
#include <assert.h>
size_t comprimento(const char *s){return strlen(s);}
void copiar_texto(char *d,const char *s,size_t cap){if(!cap)return;size_t n=strlen(s);if(n>=cap)n=cap-1;memcpy(d,s,n);d[n]=0;}
static char b[WEB_CAP+1];
static bool ler(const char *s,web_resposta *r){unsigned n=strlen(s);memcpy(b,s,n+1);return web_direto_resposta(b,n,r);}
int main(void){
    char host[DNS_NOME_MAX],c[WEB_URL_MAX];web_resposta r;
    assert(web_direto_partes("http://example.com/a?q=1",host,c)&&!strcmp(host,"example.com")&&!strcmp(c,"/a?q=1"));
    assert(web_direto_partes("http://example.com:80?q=x",host,c)&&!strcmp(c,"/?q=x"));
    assert(!web_direto_partes("https://example.com/",host,c));
    assert(!web_direto_partes("http://127.0.0.1/",host,c));
    assert(!web_direto_partes("http://example.com:22/",host,c));
    assert(!web_direto_partes("http://user@example.com/",host,c));
    assert(ler("HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 3\r\n\r\nola",&r)&&r.tamanho==3&&!memcmp(r.corpo,"ola",3));
    assert(ler("HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\n\r\nola",&r)&&r.tamanho==3);
    assert(ler("HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nTransfer-Encoding: chunked\r\nX-Furya-Url: https://fake.example/\r\n\r\n3\r\nabc\r\n2;z=x\r\nde\r\n0\r\nX-Trailer: ok\r\n\r\n",&r)&&r.html&&r.tamanho==5&&!memcmp(r.corpo,"abcde",5)&&!r.url_gateway[0]);
    assert(!ler("HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nTransfer-Encoding: chunked\r\nContent-Length: 3\r\n\r\n0\r\n\r\n",&r));
    assert(!ler("HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nTransfer-Encoding: chunked\r\n\r\n2\r\nabc\r\n0\r\n\r\n",&r));
    assert(!ler("HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\nContent-Encoding: gzip\r\n\r\nola",&r));
    assert(ler("HTTP/1.1 301 Moved\r\nLocation: https://example.com/\r\nContent-Length: 0\r\n\r\n",&r)&&r.codigo==301&&!strcmp(r.localizacao,"https://example.com/"));
    const char *invalidas[]={
        "HTTP/1.0 200 O\x7f" "K\r\nContent-Type: text/plain\r\nContent-Length: 1\r\n\r\na",
        "HTTP/1.0 200 O\nK\r\nContent-Type: text/plain\r\nContent-Length: 1\r\n\r\na",
        "HTTP/1.0 200 OK\r\nX-Teste: a\x7f\r\nContent-Type: text/plain\r\nContent-Length: 1\r\n\r\na",
        "HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\nTransfer-Encoding: chunked\r\n\r\n1\r\na\r\n0\r\nX-Fim: a\x01\r\n\r\n",
        "HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\nTransfer-Encoding: chunked\r\n\r\n1\r\na\r\n0\r\nContent-Length: 9\r\n\r\n",
        "HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\nTransfer-Encoding: chunked\r\n\r\n1\r\na\r\n0\r\nLocation: /outro\r\n\r\n",
    };
    for(unsigned i=0;i<sizeof invalidas/sizeof *invalidas;i++){
        web_resposta anterior;
        memset(&r,0x5a,sizeof r);memcpy(&anterior,&r,sizeof r);
        assert(!ler(invalidas[i],&r));
        assert(!memcmp(&r,&anterior,sizeof r));
    }
    assert(ler("HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nTransfer-Encoding: chunked\r\n\r\n1\r\na\r\n0\r\nX-Trailer: a\tb\r\nX-Furya-Url: https://fake.example/\r\n\r\n",&r)&&r.tamanho==1&&!r.url_gateway[0]);
    puts("OK HTTP direto: status/cabeçalhos/trailers, sem publicar metadados em caso de erro.");
    puts("OK HTTP direto: URL publica, porta 80, framing por tamanho/FIN/chunked, redirect e metadado de gateway ignorado.");
}
