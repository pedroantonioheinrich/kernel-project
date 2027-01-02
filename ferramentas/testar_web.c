#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "web.h"
size_t comprimento(const char *s){return strlen(s);}
void copiar_texto(char *d,const char *s,size_t cap){if(!cap)return;size_t n=strlen(s);if(n>=cap)n=cap-1;memcpy(d,s,n);d[n]=0;}
int main(void){
    char busca_url[WEB_URL_MAX];assert(web_pesquisa_url("  ação & café  ",false,busca_url));
    assert(!strcmp(busca_url,"https://lite.duckduckgo.com/lite/?q=a%C3%A7%C3%A3o%20%26%20caf%C3%A9"));
    assert(web_pesquisa_url("Furya OS",true,busca_url)&&!strcmp(busca_url,"https://pt.wikipedia.org/w/index.php?search=Furya%20OS"));
    assert(!web_pesquisa_url(" ",false,busca_url)&&!web_pesquisa_url("x\n",false,busca_url));

    char url[WEB_URL_MAX],rota[WEB_ROTA_MAX];
    assert(web_url("http://10.0.2.100:8080/web",0,url,rota)&&!strcmp(rota,"/web"));
    assert(web_url("guia","http://10.0.2.100:8080/dir/web",url,rota)&&!strcmp(rota,"/dir/guia"));
    assert(web_url("https://example.org",url,url,rota)&&!strcmp(rota,"/abrir?url=https%3A%2F%2Fexample.org"));
    assert(web_url("/pagina?q=1&x=2","https://example.org/a/b",url,rota)&&!strcmp(url,"https://example.org/pagina?q=1&x=2"));
    assert(web_url("guia","https://example.org/a/b",url,rota)&&!strcmp(url,"https://example.org/a/guia"));
    assert(web_url("//example.net/a","https://example.org/a/b",url,rota)&&!strcmp(url,"https://example.net/a"));
    assert(!web_url("https://user:pass@example.org",0,url,rota));
    assert(!web_url("javascript:alert(1)","https://example.org",url,rota));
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
    const char *malformadas[]={
        "HTTP/1.0 200 O\x7f" "K\r\nContent-Type: text/plain\r\nContent-Length: 1\r\n\r\na",
        "HTTP/1.0 200 O\nK\r\nContent-Type: text/plain\r\nContent-Length: 1\r\n\r\na",
        "HTTP/1.0 200 OK\r\nContent-Type: text/plain; x=\x01\r\nContent-Length: 1\r\n\r\na",
        "HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\nX-Teste: a\rb\r\nContent-Length: 1\r\n\r\na",
        "HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\nX-Furya-Truncated: 1\r\nX-Furya-Truncated: 0\r\nContent-Length: 1\r\n\r\na",
        "HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\nX-Furya-Truncated: 0\r\nX-Furya-Truncated: 0\r\nContent-Length: 1\r\n\r\na",
        "HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\nX-Teste: a\x7f\r\nContent-Length: 1\r\n\r\na",
        "HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\nX-Furya-Reader: 1\r\nX-Furya-Reader: 1\r\nContent-Length: 1\r\n\r\na",
    };
    for(unsigned i=0;i<sizeof malformadas/sizeof *malformadas;i++){
        web_resposta anterior;
        memset(&r,0x5a,sizeof r);memcpy(&anterior,&r,sizeof r);
        assert(!web_http_resposta(malformadas[i],strlen(malformadas[i]),&r));
        assert(!memcmp(&r,&anterior,sizeof r));
    }
    const char url_nula[]="HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\nX-Furya-Url: https://example.com/\0lixo\r\nContent-Length: 1\r\n\r\na";
    web_resposta antes_nulo;
    memcpy(&antes_nulo,&r,sizeof r);
    assert(!web_http_resposta(url_nula,sizeof url_nula-1,&r)&&!memcmp(&r,&antes_nulo,sizeof r));
    const char bom[]="HTTP/1.1 200 OK\r\nContent-Type: text/plain; charset=utf-8\r\nX-Teste: a\tb\r\nX-Furya-Truncated: 0\r\nContent-Length: 1\r\n\r\na";
    assert(web_http_resposta(bom,sizeof bom-1,&r)&&!r.truncado_gateway&&r.tamanho==1);
    static char incompleto[WEB_CAP];
    memset(incompleto,'x',sizeof incompleto);
    memcpy(incompleto,"HTTP/1.0 200 OK",15);
    web_resposta anterior;
    memcpy(&anterior,&r,sizeof r);
    assert(!web_http_resposta(incompleto,sizeof incompleto,&r)&&!memcmp(&anterior,&r,sizeof r));
    memcpy(incompleto,"HTTP/1.0 200 OK\r\nX-Longo: ",26);
    assert(!web_http_resposta(incompleto,sizeof incompleto,&r)&&!memcmp(&anterior,&r,sizeof r));
    puts("OK HTTP gateway: controles, duplicatas, limite de cabeçalho e resposta transacional.");
    const char redirect[]="HTTP/1.0 302 Found\r\nContent-Type: text/plain\r\nContent-Length: 0\r\nLocation: /sobre\r\n\r\n";
    assert(web_http_resposta(redirect,sizeof redirect-1,&r)&&r.codigo==302&&!strcmp(r.localizacao,"/sobre"));
    const char longo[]="Texto com várias palavras, para que o navegador não corte palavras ao formar uma linha.";
    web_resposta texto_longo={.corpo=longo,.tamanho=sizeof longo-1,.html=false};
    assert(web_documento_ler(&d,&texto_longo)&&d.total==2);
    assert(strstr(d.linhas[1].texto,"palavras")||strstr(d.linhas[0].texto,"palavras"));
    const char link_externo[]="<a href='https://example.com/?a=1&amp;b=2'>Teste</a>";
    web_resposta href_r={.corpo=link_externo,.tamanho=sizeof link_externo-1,.html=true};
    assert(web_documento_ler(&d,&href_r)&&!strcmp(d.linhas[0].href,"https://example.com/?a=1&b=2"));
    const char galeria[]="<img src='/foto.ppm' alt='Foto &amp; marca'><img src='data:image/png,x' alt='Dados'><a href='/guia'><img src='/imagem.ppm' alt='Guia'></a>";
    web_resposta rg={.corpo=galeria,.tamanho=sizeof galeria-1,.html=true};
    assert(web_documento_ler(&d,&rg)&&d.total==3);
    assert(d.linhas[0].estilo==WEB_LINK&&!strcmp(d.linhas[0].href,"/foto.ppm")&&!strcmp(d.linhas[0].texto,"[Imagem] Foto & marca"));
    assert(d.linhas[1].estilo==WEB_TEXTO&&!d.linhas[1].href[0]);
    assert(d.linhas[2].estilo==WEB_LINK&&!strcmp(d.linhas[2].href,"/guia"));
    const unsigned char imagem[]={'P','6','\n','1',' ','1','\n','2','5','5','\n',0,255,0};
    n=snprintf(resposta,sizeof resposta,"HTTP/1.0 200 OK\r\nContent-Type: image/x-portable-pixmap\r\nContent-Length: %zu\r\n\r\n",sizeof imagem);
    memcpy(resposta+n,imagem,sizeof imagem);n+=(int)sizeof imagem;
    assert(web_http_resposta(resposta,n,&r)&&r.imagem==WEB_PPM&&r.tamanho==sizeof imagem);
    assert(!web_documento_ler(&d,&r));
    assert(!web_http_resposta(resposta,n-1,&r));
    const char svg[]="HTTP/1.0 200 OK\r\nContent-Type: image/svg+xml\r\nContent-Length: 1\r\n\r\na";
    assert(!web_http_resposta(svg,sizeof svg-1,&r));
    const char busca_html[]="<p>Furya furya FURYA</p><p>Outra linha furya</p>";
    web_resposta busca_r={.corpo=busca_html,.tamanho=sizeof busca_html-1,.html=true};
    assert(web_documento_ler(&d,&busca_r));
    unsigned linha,col;
    assert(web_buscar(&d,"FuRyA",2,&linha,&col)==4&&linha==0&&col==6);
    assert(web_buscar(&d,"furya",4,&linha,&col)==4&&linha==1&&col==12);
    assert(web_buscar(&d,"inexistente",1,&linha,&col)==0&&linha==UINT32_MAX);
    const char formulario[]="<form action='/resultado' method='GET'><input type='search' name='q'><button>Buscar</button></form><form method='post'><input name='x'></form><form><input type='password' name='segredo'></form><form><input name='a'><input name='b'></form><form><input name='a' disabled></form>";
    web_resposta rf={.corpo=formulario,.tamanho=sizeof formulario-1,.html=true};
    assert(web_documento_ler(&d,&rf)&&d.total_forms==1);
    char saida[WEB_URL_MAX];
    assert(web_form_url(&d.forms[0],"http://10.0.2.100:8080/consulta","a b&c",saida));
    assert(!strcmp(saida,"http://10.0.2.100:8080/resultado?q=a+b%26c"));
    assert(web_form_url(&d.forms[0],"https://example.com/consulta","a b&c",saida));
    assert(!strcmp(saida,"https://example.com/resultado?q=a+b%26c"));
    web_form outro={.acao="https://other.example/",.nome="q"};assert(!web_form_url(&outro,"https://example.com/","x",saida));
    assert(!web_form_url(&d.forms[0],"https://example.com/consulta","\n",saida));
    puts("OK formulários: GET textual, codificação, bloqueio de POST e campos sensíveis e mesma origem.");
    puts("OK HTTP/HTML: framing, links locais, entidades, cabeçalhos e conteúdo ativo descartado.");
    const char ancoras[]="<head><title>Índice</title></head><a href='#cap'>Capítulo</a><h2 id='cap'>Destino</h2><p id='cap'>Duplicado</p><a name='fim'></a><p>Última seção</p><script><div id='omitido'>Oculto</div></script>";
    web_resposta ra={.corpo=ancoras,.tamanho=sizeof ancoras-1,.html=true};unsigned l;
    assert(web_documento_ler(&d,&ra)&&d.total_ancoras==2);
    assert(web_ancora_linha(&d,"cap",&l)&&!strcmp(d.linhas[l].texto,"Destino"));
    assert(web_ancora_linha(&d,"fim",&l)&&!strcmp(d.linhas[l].texto,"Última seção"));
    assert(web_ancora_linha(&d,"",&l)&&l==0);
    assert(!web_ancora_linha(&d,"Cap",&l)&&!web_ancora_linha(&d,"omitido",&l));
    assert(!web_ancora_valida("a\n")&&!web_ancora_valida("a/b")&&web_ancora_valida("secao-1"));
    char utf[100];memset(utf,'x',63);strcpy(utf+63,"é conteúdo");
    web_resposta ru={.corpo=utf,.tamanho=strlen(utf),.html=true};assert(web_documento_ler(&d,&ru)&&d.total==2);
    assert(strlen(d.linhas[0].texto)==63&&!strcmp(d.linhas[1].texto,"é conteúdo"));
    puts("OK HTML âncoras: id/nome, primeira duplicata, caso, topo, ocultos, inválidos e UTF-8 sem cortar bytes.");
    const char pagina_codigo[]="<h4>Guia &#231; &#x1f600;</h4><pre>inicio(){\n    exibir(&quot;OI&quot;);\n\n\tretorne 0;\n}</pre><table><tr><th>A</th><th>B</th></tr><tr><td>1</td><td>2</td></tr></table><blockquote>Citação</blockquote>";
    web_resposta rc={.corpo=pagina_codigo,.tamanho=sizeof pagina_codigo-1,.html=true};
    assert(web_documento_ler(&d,&rc));
    assert(d.linhas[0].estilo==WEB_TITULO&&!strcmp(d.linhas[0].texto,"Guia ç 😀"));
    assert(d.linhas[1].estilo==WEB_CODIGO&&!strcmp(d.linhas[1].texto,"inicio(){"));
    assert(d.linhas[2].estilo==WEB_CODIGO&&!strcmp(d.linhas[2].texto,"    exibir(\"OI\");"));
    assert(d.linhas[3].estilo==WEB_CODIGO&&!strcmp(d.linhas[3].texto," "));
    assert(d.linhas[4].estilo==WEB_CODIGO&&!strcmp(d.linhas[4].texto,"    retorne 0;"));
    assert(!strcmp(d.linhas[6].texto,"A | B")&&!strcmp(d.linhas[7].texto,"1 | 2")&&!strcmp(d.linhas[8].texto,"> Citação"));
    const char invalido_ent[]="<p>&#xD800; &#x110000; &#0; &#x3c;</p>";
    web_resposta re={.corpo=invalido_ent,.tamanho=sizeof invalido_ent-1,.html=true};assert(web_documento_ler(&d,&re)&&!strcmp(d.linhas[0].texto,"&#xD800; &#x110000; &#0; <"));
    puts("OK HTML leitura: pre com espaços/quebras/tab, entidades numéricas UTF-8, tabela, citação e inválidas.");
    const char json_http[]="HTTP/1.1 200 OK\r\nContent-Type: application/json; charset=utf-8\r\nContent-Length: 7\r\n\r\n{\"x\":1}";
    assert(web_http_resposta(json_http,sizeof json_http-1,&r)&&!r.html&&!r.imagem&&r.tamanho==7);
    assert(web_documento_ler(&d,&r)&&!strcmp(d.linhas[0].texto,"{\"x\":1}"));
    puts("OK HTTP application/json: framing e apresentação de texto.");
    return 0;
}
