#include "abi.h"
// Este aplicativo não é ligado ao kernel. Só usa a ABI de chamadas do sistema.
__attribute__((section(".inicio"),noreturn)) void _start(void){
    volatile uint32_t a=19,b=23;
    uint32_t resultado=a+b;
    char digitos[12];unsigned n=0;
    do{digitos[n++]=(char)('0'+resultado%10u);resultado/=10u;}while(resultado);
    for(unsigned i=0;i<n/2;i++){char c=digitos[i];digitos[i]=digitos[n-1-i];digitos[n-1-i]=c;}
    const char titulo[]="Calculo C nativo: ";
    if(sistema_escrever(titulo,sizeof titulo-1)<0||sistema_escrever(digitos,n)<0||sistema_escrever("\n",1)<0)sistema_sair(1);
    sistema_ceder();
    sistema_sair(0);
}
