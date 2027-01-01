#include "win32.h"
static const unsigned char bloco[16384] __attribute__((used))={[0]=17,[16383]=42};
__attribute__((section(".inicio"),noreturn)) void _start(void){
    const volatile unsigned char *p=bloco;DWORD n;
    if(p[0]!=17||p[16383]!=42){ExitProcess(1);__builtin_unreachable();}
    const char t[]="PE32 grande: mais de 16 KiB carregados e realocados.\n";
    if(!WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),t,sizeof t-1,&n,0)||n!=sizeof t-1){ExitProcess(2);__builtin_unreachable();}
    ExitProcess(0);__builtin_unreachable();
}
