#include "abi.h"
__attribute__((section(".inicio"),noreturn)) void _start(void){
    int32_t e=sistema_alocar_paginas(1);if(e<0)sistema_sair(1);
    volatile uint32_t *p=(volatile uint32_t*)(uintptr_t)e;
    if(*p)sistema_sair(2);
    uint32_t pid=sistema_pid();*p=pid;
    sistema_dormir(600);
    if(*p!=pid)sistema_sair(3);
    const char texto[]="MEMISOLADO: página privada preservada.\n";
    sistema_escrever(texto,sizeof texto-1);sistema_sair(0);
}
