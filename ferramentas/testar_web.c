#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "web.h"
size_t comprimento(const char *s){return strlen(s);}
void copiar_texto(char *d,const char *s,size_t cap){if(!cap)return;size_t n=strlen(s);if(n>=cap)n=cap-1;memcpy(d,s,n);d[n]=0;}
int main(void){
    char url[WEB_URL_MAX],rota[WEB_ROTA_MAX];
    assert(web_url("http://10.0.2.100:8080/web",0,url,rota)&&!strcmp(rota,"/web"));
    assert(web_url("guia","http://10.0.2.100:8080/dir/web",url,rota)&&!strcmp(rota,"/dir/guia"));
    assert(!web_url("https://example.org",url,url,rota));
    assert(!web_url("http://10.0.2.100:8080evil",0,url,rota));
    assert(!web_url("//outro.com",0,url,rota));
    assert(!web_url("/a\r\nGET",0,url,rota));
    const char *html="<html><head><title>Teste</title><style>OMITIR</style></head><body><h1>Ola &amp; mundo</h1><script>NAO_RENDERIZAR</script><a href='/guia'>Guia</a><p>Texto.</p></body></html>";
    char resposta[512];int n=snprintf(resposta,sizeof resposta,"HTTP/1.0 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nContent-Length: %zu\r\n\r\n%s",strlen(html),html);
    web_resposta r;web_documento d;
    assert(web_http_resposta(resposta,n,&r)&&r.html&&r.codigo==200);
    assert(web_documento_ler(&d,&r)&&!strcmp(d.titulo,"Teste")&&d.total==3);
    assert(d.linhas[0].estilo==WEB_TITULO&&!strcmp(d.linhas[0].texto,"Ola & mundo"));
    assert(d.linhas[1].estilo==WEB_LINK&&!strcmp(d.linhas[1].href,"/guia"));
    assert(!web_http_resposta(resposta,n-1,&r));
    const char invalid[]="HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\nTransfer-Encoding: chunked\r\nContent-Length: 1\r\n\r\na";
    assert(!web_http_resposta(invalid,sizeof invalid-1,&r));
    const char duplicate[]="HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 1\r\nContent-Length: 1\r\n\r\na";
    assert(!web_http_resposta(duplicate,sizeof duplicate-1,&r));
    const char redirect[]="HTTP/1.0 302 Found\r\nContent-Type: text/plain\r\nContent-Length: 0\r\nLocation: /sobre\r\n\r\n";
    assert(web_http_resposta(redirect,sizeof redirect-1,&r)&&r.codigo==302&&!strcmp(r.localizacao,"/sobre"));
    puts("OK HTTP/HTML: framing, links locais, entidades, cabeçalhos e conteúdo ativo descartado.");
    return 0;
}
