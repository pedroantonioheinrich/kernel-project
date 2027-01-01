#include "abi.h"
#define DIZER(s) sistema_escrever(s,sizeof(s)-1)
#define EXIGIR(x) do{if(!(x))sistema_sair(__LINE__);}while(0)
__attribute__((section(".inicio"),noreturn)) void _start(void){
    const char caminho[]="/apps/ipcretencao.brx";
    int32_t pid=sistema_criar_processo(caminho,sizeof caminho-1);EXIGIR(pid>0);
    sistema_resultado_filho r;
    EXIGIR(sistema_aguardar_filho((uint32_t)pid,0)==-11&&sistema_colher_filho((uint32_t)pid,&r)==-11);
    EXIGIR(sistema_aguardar_filho((uint32_t)pid,1)==-110);
    DIZER("LANCADOR ESPERA: timeout OK; aguardando encerramento do filho.\n");
    EXIGIR(sistema_aguardar_filho((uint32_t)pid,1000)==0);
    EXIGIR(sistema_colher_filho((uint32_t)pid,&r)==0&&r.tipo==FILHO_ENCERRADO&&r.retorno==-1);
    DIZER("LANCADOR ESPERA: encerramento externo confirmado.\n");
    sistema_sair(0);
}
