#ifndef WEB_H
#define WEB_H
#include "comum.h"
#define WEB_URL_MAX 128
#define WEB_ROTA_MAX 64
#define WEB_CAP 4096
#define WEB_LINHAS 128
#define WEB_COLUNAS 64
typedef struct {
    unsigned codigo;
    bool html;
    const char *corpo;
    unsigned tamanho;
    char localizacao[WEB_URL_MAX];
} web_resposta;
enum {WEB_TEXTO,WEB_TITULO,WEB_LINK};
typedef struct {char texto[WEB_COLUNAS+1];char href[WEB_URL_MAX];unsigned estilo;} web_linha;
typedef struct {char titulo[65];web_linha linhas[WEB_LINHAS];unsigned total;bool truncado;} web_documento;
/* Nesta etapa somente o servidor virtual de laboratório 10.0.2.100:8080. */
bool web_url(const char *entrada,const char *base,char *url,char *rota);
bool web_http_resposta(const char *dados,unsigned n,web_resposta *resposta);
bool web_documento_ler(web_documento *doc,const web_resposta *resposta);
#endif
