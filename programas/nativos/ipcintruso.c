#include "abi.h"
#define DIZER(s) sistema_escrever(s,sizeof(s)-1)
#define EXIGIR(x) do{if(!(x))sistema_sair(__LINE__);}while(0)
__attribute__((section(".inicio"),noreturn)) void _start(void){
    int32_t pid=ipc_localizar("retencao",8);EXIGIR(pid>0);
    uint8_t b[128];uint32_t origem;
    EXIGIR(ipc_publicar("retencao",8)==-17);
    EXIGIR(ipc_receber(b,sizeof b,&origem)==-13);
    EXIGIR(ipc_enviar((uint32_t)pid,"X",1)==-13);
    EXIGIR(ipc_publicar("intruso",7)==0);
    EXIGIR(ipc_receber(b,sizeof b,&origem)==-11);
    EXIGIR(ipc_fechar()==0&&ipc_localizar("retencao",8)==pid);
    DIZER("IPC INTRUSO: nome alheio e caixa alheia protegidos.\n");
    sistema_sair(0);
}
