#include "abi.h"
__attribute__((section(".inicio"),noreturn)) void _start(void){
    int32_t e=sistema_alocar_paginas(1);if(e<0)sistema_sair(1);
    volatile uint8_t *p=(volatile uint8_t*)(uintptr_t)e;*p=42;
    if(sistema_liberar_paginas((uint32_t)e,1))sistema_sair(2);
    *p=7; // Deve gerar page fault de modo usuário, nunca afetar o núcleo.
    sistema_sair(3);
}
