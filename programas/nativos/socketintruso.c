#include "abi.h"
__attribute__((section(".inicio"),noreturn)) void _start(void){
    char b[16];if(socket_estado(1)!=-9||socket_ler(1,b,sizeof b)!=-9||socket_fechar(1)!=-9||socket_abrir()!=-16)sistema_sair(1);
    const char t[]="SOCKET: descritor de outro processo rejeitado.\n";sistema_escrever(t,sizeof t-1);sistema_sair(0);
}
