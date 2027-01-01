#include "abi.h"
#define DIZER(s) sistema_escrever(s,sizeof(s)-1)
#define EXIGIR(x) do{if(!(x))sistema_sair(__LINE__);}while(0)
__attribute__((section(".inicio"),noreturn)) void _start(void){
    uint8_t mensagem[128];uint32_t origem=0;
    EXIGIR(ipc_publicar("receptor",8)==0);
    DIZER("IPC RECEPTOR: aguardando mensagem.\n");
    EXIGIR(ipc_aguardar(1000)==0);
    EXIGIR(ipc_receber(mensagem,sizeof mensagem,&origem)==2);
    EXIGIR(mensagem[0]=='O'&&mensagem[1]=='I'&&origem!=sistema_pid());
    DIZER("IPC RECEPTOR: mensagem OI recebida de outro processo.\n");
    const uint8_t resposta[4]={'O','K',0,42};
    EXIGIR(ipc_enviar(origem,resposta,sizeof resposta)==4);
    sistema_sair(0);
}
