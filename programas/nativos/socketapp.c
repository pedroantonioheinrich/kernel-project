#include "abi.h"
#define DIZER(s) sistema_escrever(s,sizeof(s)-1)
#define EXIGIR(x) do{if(!(x))sistema_sair(__LINE__);}while(0)
__attribute__((section(".inicio"),noreturn)) void _start(void){
    int32_t d=socket_abrir();if(d==-100){DIZER("SOCKET: rede indisponível.\n");sistema_sair(0);}EXIGIR(d==1);
    EXIGIR(socket_abrir()==-16);
    unsigned i;for(i=0;i<100;i++){int32_t e=socket_estado(d);if(e==1)break;EXIGIR(e==0);sistema_dormir(5);}EXIGIR(i<100);
    const char pedido[]="GET / HTTP/1.0\r\nHost: laboratorio\r\nConnection: close\r\n\r\n";
    EXIGIR(socket_enviar(d,(void*)0x100000,4)==-14);
    EXIGIR(socket_ler(d,(void*)0x40000000,4)==-14);
    EXIGIR(socket_enviar(d,pedido,sizeof pedido-1)==sizeof pedido-1);
    int32_t e=sistema_alocar_paginas(1);EXIGIR(e>0);char *buf=(char*)(uintptr_t)e;unsigned total=0;
    for(i=0;i<200;i++){
        int32_t n=socket_ler(d,buf+total,128);if(n==-11){sistema_dormir(5);continue;}
        EXIGIR(n>=0&&total+(unsigned)n<4096);if(!n)break;total+=(unsigned)n;
    }
    EXIGIR(i<200&&total>12&&buf[9]=='2'&&buf[10]=='0'&&buf[11]=='0');
    for(i=0;i<total;i+=128){unsigned n=total-i;if(n>128)n=128;EXIGIR(sistema_escrever(buf+i,n)==(int32_t)n);}
    DIZER("SOCKETAPP: resposta HTTP recebida em memória privada.\n");
    sistema_dormir(500); // Mantém o descritor enquanto o teste de propriedade roda.
    sistema_sair(0); // Encerrar sem fechar testa liberação automática.
}
