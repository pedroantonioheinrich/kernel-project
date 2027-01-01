#include "abi.h"
#define EXIGIR(x) do{if(!(x))sistema_sair(__LINE__);}while(0)
#define CRIAR(s) sistema_criar_processo((s),sizeof(s)-1)
__attribute__((section(".inicio"),noreturn)) void _start(void){
    int32_t elf=CRIAR("/apps/ola.elf");EXIGIR(elf>0);
    int32_t pe=CRIAR("/apps/ola.exe");EXIGIR(pe>0);
    sistema_resultado_filho r;
    EXIGIR(sistema_aguardar_filho((uint32_t)elf,1000)==0);
    EXIGIR(sistema_colher_filho((uint32_t)elf,&r)==0&&r.tipo==FILHO_SAIU&&r.retorno==0);
    EXIGIR(sistema_aguardar_filho((uint32_t)pe,1000)==0);
    EXIGIR(sistema_colher_filho((uint32_t)pe,&r)==0&&r.tipo==FILHO_SAIU&&r.retorno==0);
    const char s[]="ELF LANCADOR: filhos ELF32 e PE32 encerrados com sucesso.\n";
    sistema_escrever(s,sizeof s-1);sistema_sair(0);
}
