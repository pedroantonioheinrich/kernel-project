#include "abi.h"
#define DIZER(s) sistema_escrever(s,sizeof(s)-1)
#define EXIGIR(x) do{if(!(x))sistema_sair(__LINE__);}while(0)
__attribute__((section(".inicio"),noreturn)) void _start(void){
    EXIGIR(ipc_publicar("emissor",7)==0);
    int32_t pid=-2;
    for(unsigned i=0;i<100&&pid<0;i++){pid=ipc_localizar("receptor",8);if(pid<0)sistema_dormir(5);}
    EXIGIR(pid>0&&ipc_enviar((uint32_t)pid,"OI",2)==2);
    DIZER("IPC EMISSOR: mensagem OI enviada.\n");
    EXIGIR(ipc_aguardar(500)==0);
    uint8_t b[128];uint32_t origem;
    EXIGIR(ipc_receber(b,sizeof b,&origem)==4&&origem==(uint32_t)pid);
    EXIGIR(b[0]=='O'&&b[1]=='K'&&b[2]==0&&b[3]==42);
    DIZER("IPC EMISSOR: resposta OK recebida e origem confirmada.\n");
    sistema_sair(0);
}
