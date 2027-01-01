#include "win32.h"
static volatile double a=1.5,b=2.25,c=0.625;
static __attribute__((noreturn)) void sair(unsigned n){ExitProcess(n);__builtin_unreachable();}
__attribute__((section(".inicio"),noreturn)) void _start(void){
    volatile double r=a*b+c;
    Sleep(30);
    if(r!=4.0)sair(1);
    DWORD n=0;HANDLE h=GetStdHandle(STD_OUTPUT_HANDLE);
    const char texto[]="PE32 FPU: calculo com double validado.\n";
    if(!WriteFile(h,texto,sizeof texto-1,&n,0)||n!=sizeof texto-1)sair(2);
    sair(0);
}
