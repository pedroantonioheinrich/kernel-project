#include "../nativos/abi.h"
// Este binário não faz parte da ISO: é importado a partir de uma mídia BRIM.
__attribute__((section(".inicio"),noreturn)) void _start(void){
    char b[16];uint32_t cont=0;
    int32_t n=sistema_ler_arquivo("contagem.txt",b,sizeof b);
    if(n<0&&n!=-2)sistema_sair(1);
    if(n>0){for(int i=0;i<n;i++){if(b[i]<'0'||b[i]>'9'||cont>999999u)sistema_sair(2);cont=cont*10u+(uint32_t)(b[i]-'0');}}
    cont++;
    unsigned k=0;do{b[k++]=(char)('0'+cont%10u);cont/=10u;}while(cont);
    for(unsigned i=0;i<k/2;i++){char c=b[i];b[i]=b[k-1-i];b[k-1-i]=c;}
    if(sistema_gravar_arquivo("contagem.txt",b,k)!=(int32_t)k)sistema_sair(3);
    const char msg[]="DIARIO externo: execucao ";
    sistema_escrever(msg,sizeof msg-1);sistema_escrever(b,k);sistema_escrever("\n",1);
    if(sistema_gravar_arquivo("../fora.txt",b,k)!=-22)sistema_sair(4);
    if(sistema_ler_arquivo("contagem.txt",(char*)0x40000000u,1)!=-14)sistema_sair(5);
    const char limites[]="DIARIO: limites de arquivos verificados.\n";sistema_escrever(limites,sizeof limites-1);
    sistema_sair(0);
}
