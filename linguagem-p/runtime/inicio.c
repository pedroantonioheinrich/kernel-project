#include "abi.h"
#include <stdio.h>
#include "lp_gc.h"
#include "servicos.h"
extern int main(void);
extern void lp_executar_bloods(void);
extern void lp_executar_modelos(void);
extern int furya_lp_resumo(void);
__attribute__((section(".inicio"),noreturn)) void _start(void){
    lp_servicos_resetar();
    lp_executar_modelos();
    lp_executar_bloods();
    int falhou=furya_lp_resumo();
    int r=falhou?1:main();
    if(lp_gc_quantidade_colecoes())printf("\nP GC: %u coletores, %u bytes vivos.\n",(unsigned)lp_gc_quantidade_colecoes(),(unsigned)lp_gc_bytes_vivos());
    lp_gc_finalizar();
    sistema_sair(falhou?falhou:r);
}
