/* Três tarefas reais da glibc, sem syscall no laço de CPU. */
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <unistd.h>
#include "prova_mascara64.h"
static _Atomic unsigned iniciou,progresso,terminou;
static _Thread_local int local=17;
extern int furya_preempt_esperar(const _Atomic unsigned *flag, unsigned long semente);
static void *primeira(void *arg){
    if(local!=17)return (void*)(uintptr_t)1;
    local=31;
    if(mascara_conferir(SIGUSR1,SIGUSR2)||mascara_configurar(SIGUSR2,NULL))return (void*)(uintptr_t)6;
    atomic_store(&iniciou,1);
    if(furya_preempt_esperar(&progresso,0x1000)||local!=31||mascara_conferir(SIGUSR2,SIGUSR1))return (void*)(uintptr_t)2;
    atomic_store(&terminou,1);
    return arg;
}
static void *segunda(void *arg){
    if(local!=17)return (void*)(uintptr_t)3;
    local=47;
    if(mascara_conferir(SIGUSR1,SIGTERM)||mascara_configurar(SIGTERM,NULL))return (void*)(uintptr_t)7;
    if(furya_preempt_esperar(&iniciou,0x2000))return (void*)(uintptr_t)4;
    atomic_store(&progresso,1);
    if(furya_preempt_esperar(&terminou,0x3000)||local!=47||mascara_conferir(SIGTERM,SIGUSR1))return (void*)(uintptr_t)5;
    return arg;
}
int main(void){
    pthread_attr_t attr;
    pthread_t a,b;
    void *ret;
    local=59;
    if(mascara_configurar(SIGUSR1,NULL))return 76;
    if(pthread_attr_init(&attr)||pthread_attr_setstacksize(&attr,64*1024)||
       pthread_attr_setguardsize(&attr,4096))return 71;
    if(pthread_create(&a,&attr,primeira,(void*)(uintptr_t)101)||
       pthread_create(&b,&attr,segunda,(void*)(uintptr_t)102))return 72;
    if(furya_preempt_esperar(&terminou,0x4000)||local!=59||mascara_conferir(SIGUSR1,SIGUSR2))return 73;
    if(pthread_join(a,&ret)||ret!=(void*)(uintptr_t)101||
       pthread_join(b,&ret)||ret!=(void*)(uintptr_t)102||pthread_attr_destroy(&attr))return 74;
    static const char msg[]="FURYA64: PREEMPT PTHREAD CPU SEM SYSCALL GPR SSE TLS OK\n";
    return write(1,msg,sizeof msg-1)==sizeof msg-1?0:75;
}
