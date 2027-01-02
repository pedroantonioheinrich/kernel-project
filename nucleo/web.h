#ifndef WEB_H
#define WEB_H
#include "comum.h"
#define WEB_URL_MAX 256
#define WEB_ROTA_LOCAL_MAX 64
#define WEB_ROTA_MAX 800
#define WEB_PEDIDO_MAX 1024
#define WEB_CAP 32768
#define WEB_LINHAS 384
#define WEB_COLUNAS 64
#define WEB_FOTO_PIXELS 26880u
enum {WEB_SEM_IMAGEM,WEB_PPM,WEB_BMP};
typedef struct {
    unsigned codigo;
    bool html;
    unsigned imagem;
    const char *corpo;
    unsigned tamanho;
    char localizacao[WEB_URL_MAX];
    char url_gateway[WEB_URL_MAX];
    bool truncado_gateway,leitura_gateway;
} web_resposta;
enum {WEB_TEXTO,WEB_TITULO,WEB_LINK,WEB_FORM,WEB_CODIGO};
#define WEB_FORMS 4u
#define WEB_ANCORAS 32u
#define WEB_ANCORA_MAX 48u
typedef struct {char acao[WEB_URL_MAX],nome[32];} web_form;
typedef struct {char texto[WEB_COLUNAS+1];char href[WEB_URL_MAX];unsigned estilo,formulario;} web_linha;
typedef struct {char titulo[65];web_linha linhas[WEB_LINHAS];unsigned total;bool truncado;web_form forms[WEB_FORMS];unsigned total_forms;struct {char nome[WEB_ANCORA_MAX];unsigned linha;} ancoras[WEB_ANCORAS];unsigned total_ancoras;} web_documento;
/* Rotas locais ou gateway público restrito pelo servidor de laboratório. */
bool web_url_externa(const char *url);
bool web_pesquisa_url(const char *consulta,bool wiki,char saida[WEB_URL_MAX]);
bool web_url(const char *entrada,const char *base,char *url,char *rota);
/* Em erro, não modifica a estrutura de saída; corpo emprestado do buffer. */
bool web_http_resposta(const char *dados,unsigned n,web_resposta *resposta);
bool web_form_url(const web_form *form,const char *base,const char *valor,char *saida);
bool web_documento_ler(web_documento *doc,const web_resposta *resposta);
bool web_ancora_valida(const char *nome);
bool web_ancora_linha(const web_documento *doc,const char *nome,unsigned *linha);
/* Busca local sem distinguir caixa ASCII. Retorna total de ocorrências da
 * consulta nas linhas renderizadas e localização da ordem (1-based). */
unsigned web_buscar(const web_documento *doc,const char *consulta,unsigned ordem,unsigned *linha,unsigned *coluna);
#endif
