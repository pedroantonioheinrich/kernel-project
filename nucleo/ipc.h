#ifndef IPC_H
#define IPC_H
#include "comum.h"
#define IPC_NOME_MAX 24u
#define IPC_MENSAGEM_MAX 128u
#define IPC_FILA_MAX 8u
#define IPC_PID_P_BASE 0x40000000u
void ipc_resetar(unsigned slot);
bool ipc_aberto(unsigned slot);
const char *ipc_nome(unsigned slot);
unsigned ipc_pendentes(unsigned slot);
int32_t ipc_publicar(unsigned slot,uint32_t pid,const char *nome,uint32_t n);
int32_t ipc_localizar(const char *nome,uint32_t n);
int32_t ipc_enviar(unsigned slot,uint32_t destino,const void *dados,uint32_t n);
int32_t ipc_receber(unsigned slot,void *dados,uint32_t cap,uint32_t *origem);
int32_t ipc_fechar(unsigned slot);
#endif
