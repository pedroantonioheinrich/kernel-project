#include "abi.h"
#include <stdio.h>
#include "lp_gc.h"
#include "servicos.h"
extern int main(void);
extern int furya_lp_resumo(void);
__attribute__((section(".inicio"),noreturn)) void _start(void){
    lp_servicos_resetar();
    int r=main(),falhou=furya_lp_resumo();
    if(lp_gc_quantidade_colecoes())printf("\nP GC: %u coletores, %u bytes vivos.\n",(unsigned)lp_gc_quantidade_colecoes(),(unsigned)lp_gc_bytes_vivos());
    lp_gc_finalizar();
    sistema_sair(falhou?falhou:r);
}
