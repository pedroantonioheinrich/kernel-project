#ifndef WIN32_H
#define WIN32_H
#include "comum.h"
// Funções importadas pelo nome. A página de trampolins é somente leitura em CPL3.
enum {WIN_EXIT=32,WIN_STD,WIN_WRITE,WIN_TICK,WIN_SLEEP,WIN_PID,WIN_ALLOC,WIN_FREE,WIN_CREATE,WIN_READ,WIN_CLOSE,WIN_ERROR,WIN_MSG,WIN_MODULE,WIN_PROC,WIN_LOAD,WIN_FREELIB,WIN_MODFILE,WIN_CMDLINE,WIN_SETERROR,WIN_FILESIZE,WIN_SEEK,WIN_HEAP,WIN_HEAPALLOC,WIN_HEAPFREE};
typedef struct {const char *dll,*nome;uint8_t syscall,argumentos;} win_api;
const win_api *win32_api(unsigned i);
int win32_buscar(const char *dll,const char *nome);
unsigned win32_quantidade(void);
#endif
