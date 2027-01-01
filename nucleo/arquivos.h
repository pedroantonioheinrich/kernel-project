#ifndef ARQUIVOS_H
#define ARQUIVOS_H
#include "comum.h"
#define ARQ_MAX 64
#define CAMINHO_MAX 64
#define ARQ_BYTES_V2 6144u
#define ARQ_BYTES 65536u
#define BRFS3_SETORES 32768u
typedef struct {
    uint32_t tipo,tamanho; // 0 livre, 1 arquivo, 2 diretório
    char caminho[CAMINHO_MAX];
    char dados[ARQ_BYTES];
} entrada_arquivo;
void arquivos_iniciar(void);
bool arquivos_persistentes(void);
unsigned arquivos_versao(void);
unsigned arquivos_entradas_limite(void);
unsigned arquivos_limite_bytes(void);
unsigned arquivos_entradas_usadas(void);
uint32_t arquivos_bytes_usados(void);
bool arquivos_migrar(void);
bool arquivos_migrar3(void);
bool arquivos_pode_brfs3(void);
bool caminho_resolver(const char *base,const char *texto,char *saida);
bool arquivos_diretorio(const char *caminho);
const entrada_arquivo *arquivos_obter(const char *caminho);
const entrada_arquivo *arquivos_indice(unsigned i);
bool arquivos_filho(const char *pai,const char *filho);
bool arquivos_subarvore(const char *pai,const char *filho);
bool arquivos_criar_pasta(const char *caminho);
bool arquivos_gravar(const char *caminho,const char *dados,size_t n);
bool arquivos_apagar(const char *caminho);
bool arquivos_copiar(const char *origem,const char *destino);
bool arquivos_copiar_pasta(const char *origem,const char *destino);
bool arquivos_mover(const char *origem,const char *destino);
const char *arquivos_erro(void);
#endif
