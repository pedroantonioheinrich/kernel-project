#ifndef FURYA_PROVA_SINAIS64_H
#define FURYA_PROVA_SINAIS64_H
#include <signal.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <errno.h>
#include <string.h>
static volatile sig_atomic_t sinais_recebidos,sinal_erro;
extern int furya_sinal_regs(pid_t pid,pid_t tid,int sig);
static void prova_handler(int sig){
    uint64_t mascara=0;
    if(sig!=SIGUSR1||syscall(SYS_rt_sigprocmask,SIG_SETMASK,NULL,&mascara,8)||
       !(mascara&BIT_SINAL(SIGUSR1))||!(mascara&BIT_SINAL(SIGUSR2)))sinal_erro=1;
    __asm__ volatile("pxor %%xmm15,%%xmm15" ::: "xmm15");
    ++sinais_recebidos;
}
static int prova_sinais(int host){
    struct sigaction acao,anterior,consultada;
    memset(&acao,0,sizeof acao);
    acao.sa_handler=prova_handler;acao.sa_flags=SA_RESTART;
    if(sigemptyset(&acao.sa_mask)||sigaddset(&acao.sa_mask,SIGUSR2)||
       sigaction(SIGUSR1,&acao,&anterior)||sigaction(SIGUSR1,NULL,&consultada)||
       consultada.sa_handler!=prova_handler||sigismember(&consultada.sa_mask,SIGUSR2)!=1)return 1;
    if(!host){
        uint64_t ruim[4]={0x1000,0x04000000,0x1000,0};
        errno=0;
        if(syscall(SYS_rt_sigaction,SIGUSR1,ruim,NULL,8)!=-1||errno!=EFAULT)return 14;
        ruim[1]=4; /* SA_SIGINFO ainda não exposto. */
        errno=0;
        if(syscall(SYS_rt_sigaction,SIGUSR1,ruim,NULL,8)!=-1||errno!=ENOSYS)return 15;
        uint64_t ignorar[4]={1,0,0,0};
        errno=0;
        if(syscall(SYS_rt_sigaction,SIGUSR1,ignorar,(void*)0x1000,8)!=-1||errno!=EFAULT)return 16;
        errno=0;
        if(syscall(SYS_rt_sigaction,SIGKILL,ignorar,NULL,8)!=-1||errno!=EINVAL)return 17;
        if(sigaction(SIGUSR1,NULL,&consultada)||consultada.sa_handler!=prova_handler)return 18;
    }
    sigset_t original,bloquear,pendentes;
    if(sigemptyset(&bloquear)||pthread_sigmask(SIG_SETMASK,&bloquear,&original))return 2;
    if(raise(SIGUSR1)||sinais_recebidos!=1||sinal_erro)return 3;
    if(furya_sinal_regs(getpid(),(pid_t)syscall(SYS_gettid),SIGUSR1)||
       sinais_recebidos!=2||sinal_erro)return 13;
    if(sigaddset(&bloquear,SIGUSR1)||pthread_sigmask(SIG_BLOCK,&bloquear,NULL))return 4;
    if(raise(SIGUSR1)||raise(SIGUSR1)||sinais_recebidos!=2||sigpending(&pendentes)||
       sigismember(&pendentes,SIGUSR1)!=1)return 5;
    if(pthread_sigmask(SIG_UNBLOCK,&bloquear,NULL)||sinais_recebidos!=3||sinal_erro||
       sigpending(&pendentes)||sigismember(&pendentes,SIGUSR1)!=0)return 6;
    acao.sa_handler=SIG_IGN;
    if(sigaction(SIGUSR1,&acao,NULL)||raise(SIGUSR1)||sinais_recebidos!=3)return 7;
    pid_t pid=getpid(),tid=(pid_t)syscall(SYS_gettid);
    if(syscall(SYS_tgkill,pid,tid,0))return 8;
    errno=0;
    if(syscall(SYS_tgkill,pid,tid,65)!=-1||errno!=EINVAL)return 9;
    if(!host){
        errno=0;
        if(syscall(SYS_tgkill,pid+10000,tid,SIGUSR1)!=-1||errno!=ESRCH)return 10;
        errno=0;
        if(syscall(SYS_rt_sigreturn)!=-1||errno!=EINVAL)return 11;
    }
    if(sigaction(SIGUSR1,&anterior,NULL)||pthread_sigmask(SIG_SETMASK,&original,NULL))return 12;
    return 0;
}
#endif
