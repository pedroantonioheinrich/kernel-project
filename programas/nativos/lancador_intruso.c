#include "abi.h"
#define EXIGIR(x) do{if(!(x))sistema_sair(__LINE__);}while(0)
__attribute__((section(".inicio"),noreturn)) void _start(void){
    int32_t pid=ipc_localizar("retencao",8);EXIGIR(pid>0);
    sistema_resultado_filho r;
    EXIGIR(sistema_aguardar_filho((uint32_t)pid,0)==-10);
    EXIGIR(sistema_colher_filho((uint32_t)pid,&r)==-10);
    const char s[]="LANCADOR INTRUSO: filho alheio protegido.\n";
    sistema_escrever(s,sizeof s-1);sistema_sair(0);
}
