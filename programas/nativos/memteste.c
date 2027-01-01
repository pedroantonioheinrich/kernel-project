#include "abi.h"
#define DIZER(s) sistema_escrever(s,sizeof(s)-1)
#define EXIGIR(x) do{if(!(x))sistema_sair(__LINE__);}while(0)
__attribute__((section(".inicio"),noreturn)) void _start(void){
    EXIGIR(sistema_alocar_paginas(0)==-22);
    int32_t e=sistema_alocar_paginas(2);EXIGIR(e>0);volatile uint8_t *p=(volatile uint8_t*)(uintptr_t)e;
    for(unsigned i=0;i<8192;i++)EXIGIR(!p[i]);
    p[4095]='O';p[4096]='K';p[4097]='\n';
    EXIGIR(sistema_escrever((const char*)(uintptr_t)(e+4095),3)==3);
    EXIGIR(sistema_liberar_paginas((uint32_t)e+4096,1)==-22);
    EXIGIR(sistema_liberar_paginas((uint32_t)e,1)==-22);
    EXIGIR(sistema_liberar_paginas((uint32_t)e,2)==0);
    EXIGIR(sistema_escrever((const char*)(uintptr_t)e,1)==-14);
    EXIGIR(sistema_liberar_paginas((uint32_t)e,2)==-22);
    int32_t a=sistema_alocar_paginas(16);EXIGIR(a==e);
    p=(volatile uint8_t*)(uintptr_t)a;
    EXIGIR(!p[4095]&&!p[4096]&&!p[65535]);p[65535]=42;
    EXIGIR(sistema_alocar_paginas(1)==-12);
    DIZER("MEMTESTE: páginas zero, limites, TLB e limpeza validados.\n");
    sistema_sair(0); // O núcleo devolve as 16 páginas restantes ao terminar.
}
