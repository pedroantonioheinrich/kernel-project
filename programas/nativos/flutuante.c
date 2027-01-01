#include "abi.h"
#define DIZER(s) sistema_escrever(s,sizeof(s)-1)
__attribute__((section(".inicio"),noreturn)) void _start(void){
    if(!(sistema_fpu_recursos()&SISTEMA_FPU_X87)){DIZER("FLUTUANTE: FPU indisponivel.\n");sistema_sair(0);}
    volatile double a=1.5,b=2.25,c=0.625,quatro=a*b+c;
    if(quatro!=4.0)sistema_sair(1);
    double raiz;
    __asm__ volatile("fsqrt":"=t"(raiz):"0"(quatro));
    if(raiz!=2.0)sistema_sair(2);
    sistema_ceder();
    if(quatro!=4.0||raiz!=2.0)sistema_sair(3);
    DIZER("FLUTUANTE: 1.5 * 2.25 + 0.625 = 4; raiz = 2.\n");
    sistema_sair(0);
}
