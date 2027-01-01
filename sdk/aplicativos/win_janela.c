#include "win32.h"
__attribute__((section(".inicio"),noreturn)) void _start(void){
    int r=MessageBoxA(0,"Este EXE usa User32 no Furya OS!","Primeira janela Win32",MB_OK);
    DWORD n;const char t[]="WIN32: MessageBoxA confirmou IDOK.\n";
    if(r==1)WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),t,sizeof t-1,&n,0);
    ExitProcess(r==1?0:1);__builtin_unreachable();
}
