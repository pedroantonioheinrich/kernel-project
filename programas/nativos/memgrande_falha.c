#include "abi.h"
__attribute__((section(".inicio"),noreturn)) void _start(void){
    if(sistema_alocar_grande(512)<0)sistema_sair(1);
    *(volatile uint32_t*)0x40122000u=1; // espaço ausente entre imagem e arena ampliada.
    sistema_sair(2);
}
