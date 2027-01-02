#ifndef BRX_H
#define BRX_H
#include "comum.h"
#include "arquivos.h"
#define BRX_CABECALHO 24u
#define BRX_COD_MAX 4096u /* formato 1 legado */
#define BRX_COD_MAX_P 32768u /* formato 2 multipágina */
#define BRX_NOME_MAX 25u
#define BRX_PASTA "/apps"
#define BRX_DADOS "/dados-apps"
#define ELF_DADOS "/dados-elf"
#define PE_DADOS "/dados-win"
bool brx_extensao(const char *caminho);
bool app_extensao(const char *caminho);
bool app_identidade(const char *caminho,char *nome);
bool brx_nome(const char *nome);
bool brx_identidade(const char *caminho,char *nome);
bool brx_validar(const void *pacote,size_t tamanho,const uint8_t **codigo,uint32_t *n,uint32_t *entrada);
bool brx_validar_versao(const void *pacote,size_t tamanho,const uint8_t **codigo,uint32_t *n,uint32_t *entrada,unsigned *versao);
bool brx_instalar(const char *nome,const void *codigo,size_t tamanho);
bool brx_publicar_compilado(const char *nome,const void *codigo,size_t tamanho,bool substituir);
bool brx_importar(void);
bool brx_instalar_externo(const char *nome,const void *pacote,size_t tamanho,unsigned tipo);
const char *brx_erro(void);
#endif
