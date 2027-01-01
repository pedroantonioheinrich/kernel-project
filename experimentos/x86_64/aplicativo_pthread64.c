/* Prova de pthread real vinculada à glibc local, sem runtime próprio. */
#include <pthread.h>
#include <stdint.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <sys/syscall.h>
static _Thread_local int local=17;
static volatile int compartilhado;
static pid_t pai,filho;
static void *executar(void *arg){
    if(local!=17||getpid()!=pai)return (void*)(uintptr_t)1;
    filho=(pid_t)syscall(SYS_gettid);
    if(filho==pai)return (void*)(uintptr_t)2;
    local=29;
    compartilhado=local;
    return arg;
}
int main(void){
    pthread_attr_t attr;
    pthread_t t;
    void *retorno=NULL;
    pai=getpid();
    local=41;
    if(pthread_attr_init(&attr))return 71;
    if(pthread_attr_setstacksize(&attr,64*1024))return 72;
    if(pthread_attr_setguardsize(&attr,4096))return 73;
    int r=pthread_create(&t,&attr,executar,(void*)(uintptr_t)123);
    if(r)return 100+r;
    if(pthread_attr_destroy(&attr))return 74;
    if(pthread_join(t,&retorno))return 75;
    if(local!=41||compartilhado!=29||retorno!=(void*)(uintptr_t)123||filho<=0||filho==pai)return 76;
    static const char msg[]="FURYA64: PTHREAD CREATE JOIN TLS E MEMORIA COMPARTILHADA OK\n";
    if(write(1,msg,sizeof msg-1)!=(ssize_t)(sizeof msg-1))return 77;
    return 0;
}
