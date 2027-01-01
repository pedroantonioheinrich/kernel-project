#include "win32.h"
static const win_api apis[]={
    {"kernel32.dll","ExitProcess",WIN_EXIT,1},{"kernel32.dll","GetStdHandle",WIN_STD,1},
    {"kernel32.dll","WriteFile",WIN_WRITE,5},{"kernel32.dll","GetTickCount",WIN_TICK,0},
    {"kernel32.dll","Sleep",WIN_SLEEP,1},{"kernel32.dll","GetCurrentProcessId",WIN_PID,0},
    {"kernel32.dll","VirtualAlloc",WIN_ALLOC,4},{"kernel32.dll","VirtualFree",WIN_FREE,3},
    {"kernel32.dll","CreateFileA",WIN_CREATE,7},{"kernel32.dll","ReadFile",WIN_READ,5},
    {"kernel32.dll","CloseHandle",WIN_CLOSE,1},{"kernel32.dll","GetLastError",WIN_ERROR,0},
    {"user32.dll","MessageBoxA",WIN_MSG,4},
    {"kernel32.dll","GetModuleHandleA",WIN_MODULE,1},{"kernel32.dll","GetProcAddress",WIN_PROC,2},
    {"kernel32.dll","LoadLibraryA",WIN_LOAD,1},{"kernel32.dll","FreeLibrary",WIN_FREELIB,1},
    {"kernel32.dll","GetModuleFileNameA",WIN_MODFILE,3},{"kernel32.dll","GetCommandLineA",WIN_CMDLINE,0},
    {"kernel32.dll","SetLastError",WIN_SETERROR,1},{"kernel32.dll","GetFileSize",WIN_FILESIZE,2},
    {"kernel32.dll","SetFilePointer",WIN_SEEK,4},{"kernel32.dll","GetProcessHeap",WIN_HEAP,0},
    {"kernel32.dll","HeapAlloc",WIN_HEAPALLOC,3},{"kernel32.dll","HeapFree",WIN_HEAPFREE,3}
};
unsigned win32_quantidade(void){return sizeof apis/sizeof apis[0];}
const win_api *win32_api(unsigned i){return i<win32_quantidade()?&apis[i]:0;}
int win32_buscar(const char *dll,const char *nome){for(unsigned i=0;i<win32_quantidade();i++)if(iguais_sem_caixa(dll,apis[i].dll)&&!strcmp(nome,apis[i].nome))return (int)i;return -1;}
