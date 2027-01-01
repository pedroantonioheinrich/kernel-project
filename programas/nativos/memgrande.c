#include "abi.h"
#define DIZER(s) sistema_escrever(s,sizeof(s)-1)
#define EXIGIR(x) do{if(!(x))sistema_sair(__LINE__);}while(0)
__attribute__((section(".inicio"),noreturn)) void _start(void){
    EXIGIR(sistema_alocar_grande(0)==-22&&sistema_alocar_grande(513)==-22);
    int32_t e=sistema_alocar_grande(512);EXIGIR(e==0x40130000);
    volatile uint8_t *p=(volatile uint8_t*)(uintptr_t)e;
    uint8_t marca=(uint8_t)sistema_pid();
    for(unsigned i=0;i<512*4096u;i++)EXIGIR(p[i]==0);
    for(unsigned i=0;i<512;i++){p[i*4096]=marca;p[i*4096+4095]=(uint8_t)(marca^0xffu);}
    EXIGIR(sistema_alocar_grande(1)==-12);
    EXIGIR(sistema_liberar_grande((uint32_t)e+4096,1)==-22);
    EXIGIR(sistema_liberar_grande((uint32_t)e,511)==-22);
    EXIGIR(sistema_escrever((const char*)(uintptr_t)(e-4096),1)==-14);
    DIZER("MEMGRANDE: 2 MiB privados mapeados.\n");
    sistema_dormir(500);
    for(unsigned i=0;i<512;i++){EXIGIR(p[i*4096]==marca);EXIGIR(p[i*4096+4095]==(uint8_t)(marca^0xffu));}
    EXIGIR(sistema_liberar_grande((uint32_t)e,512)==0);
    EXIGIR(sistema_escrever((const char*)(uintptr_t)e,1)==-14);
    EXIGIR(sistema_alocar_grande(512)==e);
    for(unsigned i=0;i<512;i++)EXIGIR(!p[i*4096]&&!p[i*4096+4095]);
    DIZER("MEMGRANDE: isolamento, desalocacao e paginas zeradas confirmados.\n");
    sistema_sair(0);
}
