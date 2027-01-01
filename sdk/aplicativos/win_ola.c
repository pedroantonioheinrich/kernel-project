#include "win32.h"
static volatile unsigned inicial=41,zero;
static __attribute__((noreturn)) void sair(unsigned n){ExitProcess(n);__builtin_unreachable();}
#define EXIGIR(x) do{if(!(x))sair(__LINE__);}while(0)
__attribute__((section(".inicio"),noreturn)) void _start(void){
    DWORD n=0;HANDLE console=GetStdHandle(STD_OUTPUT_HANDLE);
    EXIGIR(console!=INVALID_HANDLE_VALUE&&GetCurrentProcessId()!=0&&inicial==41&&!zero);
    zero=inicial+1;EXIGIR(zero==42);
    const char texto[]="PE32: Ola do Windows! Resultado 42.\n";
    EXIGIR(WriteFile(console,texto,sizeof texto-1,&n,0)&&n==sizeof texto-1);
    volatile char *mem=VirtualAlloc(0,8192,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);EXIGIR(mem&&mem[4095]==0&&mem[4096]==0);
    mem[4095]='O';mem[4096]='K';mem[4097]='\n';
    EXIGIR(WriteFile(console,(const void*)(mem+4095),3,&n,0)&&n==3);EXIGIR(VirtualFree((void*)mem,0,MEM_RELEASE));
    HANDLE h=CreateFileA("../fora",GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
    EXIGIR(h==INVALID_HANDLE_VALUE&&GetLastError()==123);
    h=CreateFileA("ola.txt",GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);EXIGIR(h!=INVALID_HANDLE_VALUE);
    const char arquivo[]="Arquivo escrito via Win32.\n";
    EXIGIR(WriteFile(h,arquivo,sizeof arquivo-1,&n,0)&&n==sizeof arquivo-1&&CloseHandle(h));
    h=CreateFileA("ola.txt",GENERIC_READ,0,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);EXIGIR(h!=INVALID_HANDLE_VALUE);
    char buf[64];EXIGIR(ReadFile(h,buf,sizeof buf,&n,0)&&n==sizeof arquivo-1);
    for(unsigned i=0;i<n;i++)EXIGIR(buf[i]==arquivo[i]);
    EXIGIR(WriteFile(console,buf,n,&n,0)&&CloseHandle(h));
    DWORD antes=GetTickCount();Sleep(20);EXIGIR(GetTickCount()-antes>=20);
    const char fim[]="WIN32: APIs de memoria, arquivos e tempo validadas.\n";
    EXIGIR(WriteFile(console,fim,sizeof fim-1,&n,0));sair(0);
}
