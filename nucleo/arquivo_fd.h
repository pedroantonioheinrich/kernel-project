#ifndef ARQUIVO_FD_H
#define ARQUIVO_FD_H
#include "comum.h"
#define ARQUIVO_FD_MAX 3u
#define ARQUIVO_FD_BLOCO 256u
enum {FD_LER=1,FD_GRAVAR=2,FD_ATUALIZAR=3};
int32_t arquivo_fd_abrir(unsigned dono,const char *caminho,unsigned modo);
int32_t arquivo_fd_ler(unsigned dono,uint32_t id,void *buf,unsigned n);
int32_t arquivo_fd_gravar(unsigned dono,uint32_t id,const void *buf,unsigned n);
int32_t arquivo_fd_buscar(unsigned dono,uint32_t id,int32_t desloc,unsigned origem);
int32_t arquivo_fd_tamanho(unsigned dono,uint32_t id);
int32_t arquivo_fd_fechar(unsigned dono,uint32_t id,const char *base,const char *pasta);
int32_t arquivo_fd_abortar(unsigned dono,uint32_t id);
void arquivo_fd_resetar(unsigned dono);
#endif
