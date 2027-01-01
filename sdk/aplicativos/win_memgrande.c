#include "win32.h"
static __attribute__((noreturn)) void sair(unsigned n){ExitProcess(n);__builtin_unreachable();}
#define EXIGIR(x) do{if(!(x))sair(__LINE__);}while(0)
__attribute__((section(".inicio"),noreturn)) void _start(void){
    const unsigned n=2u*1024*1024;
    volatile uint8_t *p=VirtualAlloc(0,n,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    EXIGIR(p&&p[0]==0&&p[n-1]==0);p[0]=42;p[n-1]=43;
    Sleep(20);EXIGIR(p[0]==42&&p[n-1]==43);
    EXIGIR(VirtualFree((void*)p,0,MEM_RELEASE));
    HANDLE h=GetProcessHeap();volatile uint8_t *q=HeapAlloc(h,HEAP_ZERO_MEMORY,n);
    EXIGIR(q&&q[0]==0&&q[n-1]==0);q[n-1]=7;
    EXIGIR(HeapFree(h,0,(void*)q));
    const char texto[]="PE32 RAM: VirtualAlloc e HeapAlloc de 2 MiB validados.\n";DWORD escr=0;
    EXIGIR(WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),texto,sizeof texto-1,&escr,0)&&escr==sizeof texto-1);
    sair(0);
}
