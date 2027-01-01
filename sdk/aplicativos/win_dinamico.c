#include "win32.h"
static volatile unsigned inicial=41;
static const char *volatile mensagem="PE32: realocacao convencional funcionando.\n";
#define EXIGIR(x) do{if(!(x)){ExitProcess(__LINE__);__builtin_unreachable();}}while(0)
#define DIZER(s) do{const char t[]=s;EXIGIR(WriteFile(console,t,sizeof t-1,&n,0));}while(0)
__attribute__((section(".inicio"),noreturn)) void _start(void){
    DWORD n=0;HANDLE console=GetStdHandle(STD_OUTPUT_HANDLE);
    EXIGIR(console!=INVALID_HANDLE_VALUE&&inicial==41);
    EXIGIR(GetModuleHandleA(0)==((uintptr_t)&_start-0x1000u));
    EXIGIR(WriteFile(console,mensagem,43,&n,0)&&n==43);
    HANDLE k=GetModuleHandleA("kernel32.dll");
    HANDLE u=LoadLibraryA("user32.dll");
    EXIGIR(k&&u&&FreeLibrary(u)&&!LoadLibraryA("fora.dll")&&GetLastError()==126);
    typedef DWORD (WINAPI *tick_fn)(void);
    tick_fn ticks=(tick_fn)GetProcAddress(k,"GetTickCount");
    EXIGIR(ticks&&!GetProcAddress(k,"FuncaoInexistente")&&GetLastError()==127);
    DWORD antes=ticks();Sleep(30);EXIGIR(ticks()-antes>=30);
    char caminho[64];EXIGIR(GetModuleFileNameA(0,caminho,sizeof caminho)>0);
    const char *cmd=GetCommandLineA();EXIGIR(cmd&&cmd[0]=='C');
    SetLastError(1234);EXIGIR(GetLastError()==1234);
    HANDLE heap=GetProcessHeap();char *mem=HeapAlloc(heap,HEAP_ZERO_MEMORY,55);EXIGIR(mem&&!mem[54]);
    mem[0]='A';EXIGIR(HeapFree(heap,0,mem)&&!HeapFree(heap,0,mem));
    DIZER("WIN32: modulos virtuais, GetProcAddress e heap validados.\n");
    HANDLE f=CreateFileA("busca.txt",GENERIC_WRITE,0,0,CREATE_ALWAYS,128,0);EXIGIR(f!=INVALID_HANDLE_VALUE);
    const char seq[]="ABCDEF";EXIGIR(WriteFile(f,seq,6,&n,0)&&CloseHandle(f));
    f=CreateFileA("busca.txt",GENERIC_READ,0,0,OPEN_EXISTING,128,0);EXIGIR(f!=INVALID_HANDLE_VALUE&&GetFileSize(f,0)==6);
    EXIGIR(SetFilePointer(f,3,0,FILE_BEGIN)==3);char b[4];EXIGIR(ReadFile(f,b,3,&n,0)&&n==3&&b[0]=='D'&&b[2]=='F');
    EXIGIR(SetFilePointer(f,-2,0,FILE_END)==4&&ReadFile(f,b,2,&n,0)&&n==2&&b[0]=='E'&&b[1]=='F');
    EXIGIR(CloseHandle(f));DIZER("WIN32: tamanho e busca em arquivo validados.\n");
    ExitProcess(0);__builtin_unreachable();
}
