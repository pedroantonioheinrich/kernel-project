#ifndef FURYA_WEB_DIRETO_H
#define FURYA_WEB_DIRETO_H
#include "web.h"
#include "dns.h"
bool web_direto_partes(const char *url,char host[DNS_NOME_MAX],char caminho[WEB_URL_MAX]);
/* Recebe a resposta completa após FIN. Descodifica chunked em-place. */
bool web_direto_resposta(char *dados,unsigned n,web_resposta *r);
#endif
