#ifndef EXECUTAVEL_H
#define EXECUTAVEL_H
#include "paginacao.h"
#define EXEC_ELF 1u
#define EXEC_PE 2u
#define EXEC_R 1u
#define EXEC_W 2u
#define EXEC_X 4u
typedef struct {
    uint8_t dados[USUARIO_IMAGEM_PAGINAS*PAGINA];
    uint8_t permissoes[USUARIO_IMAGEM_PAGINAS];
    uint32_t entrada,base_preferida,realocacoes;
    unsigned tipo;
} imagem_exec;
const imagem_exec *executavel_preparar(unsigned tipo,const void *dados,size_t n);
const char *executavel_erro(void);
unsigned executavel_tipo(const char *caminho);
#endif
