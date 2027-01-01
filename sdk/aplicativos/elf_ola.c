#include "abi.h"
static volatile unsigned inicial=41;
static volatile unsigned zero;
#define DIZER(s) sistema_escrever(s,sizeof(s)-1)
__attribute__((section(".inicio"),noreturn)) void _start(void){
    if(zero||inicial!=41)sistema_sair(1);
    zero=inicial+1;
    if(zero!=42)sistema_sair(2);
    DIZER("ELF32: código, dados e BSS carregados; resultado 42.\n");
    sistema_sair(0);
}
