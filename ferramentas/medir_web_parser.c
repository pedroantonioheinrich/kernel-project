/* Medição local do parser, sem rede, por tempo de CPU. Não é benchmark de navegação. */
#include "web.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
size_t comprimento(const char *s){return strlen(s);}
void copiar_texto(char *d,const char *s,size_t cap){if(!cap)return;size_t n=strlen(s);if(n>=cap)n=cap-1;memcpy(d,s,n);d[n]=0;}
static char resposta[WEB_CAP];
static void medir(const char *nome,const char *prefixo,unsigned n,int esperado){
    web_resposta r;unsigned aceitos=0;
    memset(resposta,'x',sizeof resposta);
    memcpy(resposta,prefixo,strlen(prefixo));
    clock_t a=clock();
    for(unsigned i=0;i<20000;i++)aceitos+=web_http_resposta(resposta,n,&r);
    clock_t b=clock();
    assert(aceitos==(esperado?20000u:0u));
    printf("%s: %.3f ms CPU/20000 respostas (total aceitos %u)\n",
           nome,1000.0*(double)(b-a)/CLOCKS_PER_SEC,aceitos);
}
int main(void){
    const char *bom="HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 1\r\n\r\nx";
    medir("Status sem CRLF", "HTTP/1.0 200 OK",WEB_CAP,0);
    medir("Campo sem CRLF","HTTP/1.0 200 OK\r\nX-Longo: ",WEB_CAP,0);
    medir("Pagina pequena",bom,(unsigned)strlen(bom),1);
}
