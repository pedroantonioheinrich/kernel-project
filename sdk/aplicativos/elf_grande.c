#include "abi.h"
static const unsigned char bloco[24576] __attribute__((used))={[0]=17,[24575]=42};
static volatile unsigned char reserva[131072];
__attribute__((section(".inicio"),noreturn)) void _start(void){
    const volatile unsigned char *p=bloco;
    if(p[0]!=17||p[24575]!=42||reserva[0]||reserva[131071])sistema_sair(1);
    reserva[0]=12;reserva[131071]=30;
    if(reserva[0]+reserva[131071]!=42)sistema_sair(2);
    const char t[]="ELF grande: arquivo de mais de 24 KiB e BSS de 128 KiB validados.\n";
    sistema_escrever(t,sizeof t-1);sistema_sair(0);
}
