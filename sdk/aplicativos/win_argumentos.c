#include "win32.h"
#define EXIGIR(x) do{if(!(x))ExitProcess(__LINE__);}while(0)
static int iguais(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
__attribute__((section(".inicio"),noreturn)) void _start(void){
    char caminho[64];DWORD n;
    const char *linha=GetCommandLineA();
    EXIGIR(linha&&iguais(linha,"C:\\apps\\argswin.exe --modo win"));
    EXIGIR(GetModuleFileNameA(0,caminho,sizeof caminho)>0&&iguais(caminho,"C:\\apps\\argswin.exe"));
    const char msg[]="ARGUMENTOS PE32: GetCommandLineA e caminho do modulo OK.\n";
    EXIGIR(WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),msg,sizeof msg-1,&n,0)&&n==sizeof msg-1);
    ExitProcess(0);__builtin_unreachable();
}
