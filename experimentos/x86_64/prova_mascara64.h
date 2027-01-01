/* Provas do ABI de máscara Linux: chamadas glibc e raw, executáveis
 * também no host. Nenhum sinal é enviado nesta etapa. */
#ifndef FURYA_PROVA_MASCARA64_H
#define FURYA_PROVA_MASCARA64_H
#include <signal.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <errno.h>
#define BIT_SINAL(s) (UINT64_C(1)<<((s)-1))
static int mascara_conferir(int bloqueado,int liberado){
    sigset_t atual;
    if(pthread_sigmask(SIG_SETMASK,NULL,&atual))return -1;
    return sigismember(&atual,bloqueado)==1&&sigismember(&atual,liberado)==0?0:-1;
}
static int mascara_configurar(int bloquear,sigset_t *anterior){
    sigset_t nova;
    return sigemptyset(&nova)||sigaddset(&nova,bloquear)||
           pthread_sigmask(SIG_SETMASK,&nova,anterior);
}
static __attribute__((unused)) int mascara_raw(int host){
    uint64_t atual=0,usr1=BIT_SINAL(SIGUSR1),usr2=BIT_SINAL(SIGUSR2);
    uint64_t inbloqueaveis=BIT_SINAL(SIGKILL)|BIT_SINAL(SIGSTOP);
    if(syscall(SYS_rt_sigprocmask,SIG_SETMASK,NULL,&atual,8)||atual!=usr1)return 1;
    if(syscall(SYS_rt_sigprocmask,SIG_BLOCK,&inbloqueaveis,NULL,8))return 2;
    if(syscall(SYS_rt_sigprocmask,SIG_SETMASK,NULL,&atual,8)||atual!=usr1)return 3;
    if(syscall(SYS_rt_sigprocmask,SIG_BLOCK,&usr2,&atual,8)||atual!=usr1)return 4;
    if(syscall(SYS_rt_sigprocmask,SIG_UNBLOCK,&usr2,&atual,8)||atual!=(usr1|usr2))return 5;
    uint64_t sobreposto=usr2;
    if(syscall(SYS_rt_sigprocmask,SIG_SETMASK,&sobreposto,&sobreposto,8)||sobreposto!=usr1)return 6;
    if(syscall(SYS_rt_sigprocmask,SIG_SETMASK,&usr1,&atual,8)||atual!=usr2)return 7;
    atual=0;
    errno=0;
    if(syscall(SYS_rt_sigprocmask,7,&usr2,&atual,8)!=-1||errno!=EINVAL||atual)return 8;
    errno=0;
    if(syscall(SYS_rt_sigprocmask,SIG_SETMASK,&usr2,&atual,16)!=-1||errno!=EINVAL||atual)return 9;
    errno=0;
    if(syscall(SYS_rt_sigprocmask,SIG_SETMASK,(void*)0x1000,&atual,8)!=-1||errno!=EFAULT||atual)return 10;
    if(!host){
        /* Furya garante validar ambos os buffers antes de mudar a máscara. */
        errno=0;
        if(syscall(SYS_rt_sigprocmask,SIG_SETMASK,&usr2,(void*)0x1000,8)!=-1||errno!=EFAULT)return 11;
    }
    if(syscall(SYS_rt_sigprocmask,SIG_SETMASK,NULL,&atual,8)||atual!=usr1)return 12;
    return 0;
}
#endif
