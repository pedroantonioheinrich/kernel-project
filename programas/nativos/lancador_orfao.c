#include "abi.h"
__attribute__((section(".inicio"),noreturn)) void _start(void){
    const char caminho[]="/apps/calculo.brx";
    if(sistema_criar_processo(caminho,sizeof caminho-1)<=0)sistema_sair(1);
    sistema_sair(0); // Filho continua independente; o pai sai sem colher.
}
