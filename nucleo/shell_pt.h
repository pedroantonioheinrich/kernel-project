#ifndef SHELL_PT_H
#define SHELL_PT_H
#include "comum.h"
#define SHELL_LINHA_MAX 160u
#define SHELL_SEGMENTOS_MAX 8u
#define SHELL_PALAVRAS_MAX 20u
#define SHELL_EXPANDIDO_MAX 512u
enum {SHELL_SEMPRE,SHELL_SUCESSO,SHELL_FALHA,SHELL_PIPE};
enum {SHELL_PALAVRA,SHELL_RED_IN,SHELL_RED_OUT,SHELL_RED_APPEND,SHELL_RED_ERR,SHELL_RED_ERR_APPEND,SHELL_RED_MERGE};
typedef struct {unsigned inicio,fim,condicao;} shell_segmento;
typedef struct {shell_segmento itens[SHELL_SEGMENTOS_MAX];unsigned total;} shell_sequencia;
typedef struct {char texto[SHELL_EXPANDIDO_MAX];uint8_t meta[SHELL_EXPANDIDO_MAX];bool expandiu_glob;char *argv[SHELL_PALAVRAS_MAX];unsigned tipo[SHELL_PALAVRAS_MAX];unsigned argc,usado;} shell_palavras;
typedef const char *(*shell_variavel)(const char *nome,void *ctx);
bool shell_separar(const char *linha,shell_sequencia *s);
bool shell_lexer(const char *linha,shell_palavras *p,shell_variavel obter,void *ctx);
bool shell_glob_combina(const char *padrao,const uint8_t *meta,const char *nome);
#endif
