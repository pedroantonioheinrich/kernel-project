#include "abi.h"
static volatile double a=1.5,b=2.25,c=0.625;
#define DIZER(s) sistema_escrever(s,sizeof(s)-1)
__attribute__((section(".inicio"),noreturn)) void _start(void){
    if(!(sistema_fpu_recursos()&SISTEMA_FPU_X87))sistema_sair(1);
    volatile double r=a*b+c;
    sistema_dormir(3);
    if(r!=4.0)sistema_sair(2);
    DIZER("ELF FPU: calculo com double validado.\n");
    sistema_sair(0);
}
