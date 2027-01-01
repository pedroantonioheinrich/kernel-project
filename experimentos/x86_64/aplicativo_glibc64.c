/* Prova genuinamente vinculada à libc do Linux, sem runtime próprio. */
#include <string.h>
#include <unistd.h>
int main(void){
    const char *mensagem="FURYA64: APLICATIVO LINUX GLIBC WRITE STRLEN OK\n";
    size_t n=strlen(mensagem);
    if(getpid()<=0||write(STDOUT_FILENO,mensagem,n)!=(ssize_t)n)return 81;
    return 0;
}
