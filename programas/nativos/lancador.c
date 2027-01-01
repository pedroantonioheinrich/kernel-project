#include "abi.h"
#define DIZER(s) sistema_escrever(s,sizeof(s)-1)
#define EXIGIR(x) do{if(!(x))sistema_sair(__LINE__);}while(0)
#define CRIAR(s) sistema_criar_processo((s),sizeof(s)-1)
__attribute__((section(".inicio"),noreturn)) void _start(void){
    sistema_resultado_filho r;uint32_t pids[4];
    EXIGIR(sistema_criar_processo((const char*)0x100000,4)==-14);
    EXIGIR(CRIAR("/fora/calculo.brx")==-22&&CRIAR("/apps/naoexiste.brx")==-2);
    EXIGIR(sistema_aguardar_filho(sistema_pid(),0)==-10);
    for(unsigned i=0;i<4;i++){
        int32_t pid=CRIAR("/apps/calculo.brx");EXIGIR(pid>0);pids[i]=(uint32_t)pid;
        EXIGIR(sistema_aguardar_filho(pids[i],1000)==0);
    }
    // Os quatro filhos já saíram; os resultados sobrevivem à reutilização dos slots.
    EXIGIR(CRIAR("/apps/calculo.brx")==-11);
    EXIGIR(sistema_colher_filho(pids[0],(sistema_resultado_filho*)0x40000000)==-14);
    for(unsigned i=0;i<4;i++){
        EXIGIR(sistema_colher_filho(pids[i],&r)==0&&r.tipo==FILHO_SAIU&&r.retorno==0);
        EXIGIR(sistema_colher_filho(pids[i],&r)==-10);
    }
    int32_t pid=CRIAR("/apps/falha.brx");EXIGIR(pid>0);
    EXIGIR(sistema_aguardar_filho((uint32_t)pid,1000)==0);
    EXIGIR(sistema_colher_filho((uint32_t)pid,&r)==0&&r.tipo==FILHO_FALHOU&&r.vetor==14&&r.erro==5);
    DIZER("LANCADOR: filhos, resultados preservados, limite, falha e coleta OK.\n");
    sistema_sair(0);
}
