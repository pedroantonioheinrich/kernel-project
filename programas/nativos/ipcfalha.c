#include "abi.h"
#define EXIGIR(x) do{if(!(x))sistema_sair(__LINE__);}while(0)
__attribute__((section(".inicio"),noreturn)) void _start(void){
    EXIGIR(ipc_publicar("falha",5)==0&&ipc_enviar(sistema_pid(),"X",1)==1);
    sistema_escrever("IPC FALHA: canal aberto antes de falha isolada.\n",sizeof("IPC FALHA: canal aberto antes de falha isolada.\n")-1);
    *(volatile uint32_t*)0x40002000u=1;
    sistema_sair(1);
}
