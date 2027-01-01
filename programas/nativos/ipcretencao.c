#include "abi.h"
#define DIZER(s) sistema_escrever(s,sizeof(s)-1)
#define EXIGIR(x) do{if(!(x))sistema_sair(__LINE__);}while(0)
__attribute__((section(".inicio"),noreturn)) void _start(void){
    EXIGIR(ipc_publicar("retencao",8)==0);
    uint8_t b[8];uint32_t origem;
    EXIGIR(ipc_receber(b,sizeof b,&origem)==-11);
    EXIGIR(ipc_enviar(sistema_pid(),"A",1)==1);
    DIZER("IPC RETENCAO: fila privada com uma mensagem.\n");
    for(unsigned i=0;i<6;i++)sistema_dormir(1000);
    sistema_sair(0);
}
