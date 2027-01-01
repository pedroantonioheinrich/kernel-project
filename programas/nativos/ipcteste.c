#include "abi.h"
#define DIZER(s) sistema_escrever(s,sizeof(s)-1)
#define EXIGIR(x) do{if(!(x))sistema_sair(__LINE__);}while(0)
__attribute__((section(".inicio"),noreturn)) void _start(void){
    unsigned char b[128],m[4]={'A',0,'B',255};uint32_t origem=0,pid=sistema_pid();
    EXIGIR(ipc_receber(b,sizeof b,&origem)==-13);
    EXIGIR(ipc_enviar(pid,m,sizeof m)==-13);
    EXIGIR(ipc_publicar((const char*)0x100000,4)==-14);
    EXIGIR(ipc_publicar("nome invalido",13)==-22);
    EXIGIR(ipc_publicar("teste",5)==0&&ipc_localizar("teste",5)==(int32_t)pid);
    EXIGIR(ipc_publicar("teste",5)==0&&ipc_publicar("outro",5)==-16);
    EXIGIR(ipc_localizar("naoexiste",9)==-2);
    EXIGIR(ipc_enviar(1,m,4)==-2&&ipc_enviar(pid,m,0)==-22);
    EXIGIR(ipc_enviar(pid,(const void*)0x40002000,4)==-14);
    for(unsigned i=0;i<SISTEMA_IPC_FILA_MAX;i++){m[0]=(unsigned char)i;EXIGIR(ipc_enviar(pid,m,4)==4);}
    EXIGIR(ipc_enviar(pid,m,4)==-11);
    EXIGIR(ipc_aguardar(1)==0);
    EXIGIR(ipc_receber(b,1,&origem)==-90);
    EXIGIR(ipc_receber((void*)0x40000000,4,&origem)==-14);
    EXIGIR(ipc_receber(b,4,(uint32_t*)0x40002000)==-14);
    EXIGIR(ipc_receber(b,8,(uint32_t*)b)==-22);
    for(unsigned i=0;i<SISTEMA_IPC_FILA_MAX;i++){
        EXIGIR(ipc_receber(b,sizeof b,&origem)==4&&origem==pid);
        EXIGIR(b[0]==i&&b[1]==0&&b[2]=='B'&&b[3]==255);
    }
    EXIGIR(ipc_receber(b,sizeof b,&origem)==-11);
    uint32_t t=sistema_tempo();EXIGIR(ipc_aguardar(3)==-110&&sistema_tempo()-t>=3);
    EXIGIR(ipc_enviar(pid,m,4)==4&&ipc_fechar()==0&&ipc_localizar("teste",5)==-2);
    EXIGIR(ipc_publicar("teste",5)==0&&ipc_receber(b,sizeof b,&origem)==-11);
    DIZER("IPCTESTE: FIFO, binario, lotacao, ponteiros, timeout e limpeza OK.\n");
    sistema_sair(0);
}
