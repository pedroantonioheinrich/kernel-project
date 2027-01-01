#include "p_interno.h"
#include "ipc.h"
#include "paginacao.h"
/* Compartilha o barramento IPC do kernel, com slots e IDs separados do ELF. */
void p_ipc_preparar(p_processo *p,unsigned i){
    if(!p||i>=PROG_MAX)return;
    p->ipc_slot=NATIVOS_MAX+i;p->ipc_valido=true;ipc_resetar(p->ipc_slot);
}
void p_ipc_cancelar(p_processo *p){
    if(p&&p->ipc_valido){ipc_resetar(p->ipc_slot);p->ipc_valido=false;p->ipc_status=0;p->ipc_origem=0;}
}
static bool habilitado(const p_processo *p){return p&&p->ipc_valido&&p->ipc_slot>=NATIVOS_MAX&&p->ipc_slot<NATIVOS_MAX+PROG_MAX&&!p->em_teste;}
int32_t p_ipc_publicar(p_processo *p,const char *nome,unsigned n){return habilitado(p)?ipc_publicar(p->ipc_slot,IPC_PID_P_BASE|p->info.pid,nome,n):-13;}
int32_t p_ipc_localizar(p_processo *p,const char *nome,unsigned n){return habilitado(p)?ipc_localizar(nome,n):-13;}
int32_t p_ipc_enviar(p_processo *p,uint32_t destino,const void *dados,unsigned n){return habilitado(p)?ipc_enviar(p->ipc_slot,destino,dados,n):-13;}
int32_t p_ipc_receber(p_processo *p,void *dados,unsigned cap,uint32_t *origem){return habilitado(p)?ipc_receber(p->ipc_slot,dados,cap,origem):-13;}
int32_t p_ipc_fechar(p_processo *p){return habilitado(p)?ipc_fechar(p->ipc_slot):-13;}
