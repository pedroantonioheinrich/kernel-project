/* Prova de pthread real vinculada à glibc local, sem runtime próprio. */
#include <pthread.h>
#include <stdint.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <sys/syscall.h>
#include <sys/sysinfo.h>
#include <stdatomic.h>
#include <errno.h>
#include <time.h>
#include <fcntl.h>
#include "prova_mascara64.h"
#include "prova_sinais64.h"
static _Thread_local int local=17;
static volatile int compartilhado;
static pid_t pai,filho;
static void *executar(void *arg){
    if(local!=17||getpid()!=pai)return (void*)(uintptr_t)1;
    if(mascara_conferir(SIGUSR1,SIGUSR2)||mascara_configurar(SIGUSR2,NULL)||
       mascara_conferir(SIGUSR2,SIGUSR1))return (void*)(uintptr_t)3;
    filho=(pid_t)syscall(SYS_gettid);
    if(filho==pai)return (void*)(uintptr_t)2;
    local=29;
    compartilhado=local+(int)(uintptr_t)arg;
    return arg;
}
static pthread_barrier_t barreira;
static _Atomic unsigned chegaram,serial_barreira;
static pid_t simultaneos[3];
static void *concorrente(void *arg){
    unsigned i=(unsigned)(uintptr_t)arg;
    if(i>=3||local!=17||getpid()!=pai)return (void*)(uintptr_t)1;
    simultaneos[i]=(pid_t)syscall(SYS_gettid);
    local=70+(int)i;
    atomic_fetch_add(&chegaram,1);
    int r=pthread_barrier_wait(&barreira);
    if(r==PTHREAD_BARRIER_SERIAL_THREAD)atomic_fetch_add(&serial_barreira,1);
    if((r!=0&&r!=PTHREAD_BARRIER_SERIAL_THREAD)||atomic_load(&chegaram)!=3||local!=70+(int)i)
        return (void*)(uintptr_t)2;
    return (void*)(uintptr_t)(200+i);
}
static int prova_timeout(clockid_t relogio){
    pthread_mutex_t mutex=PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t cv;
    pthread_condattr_t attr;
    struct timespec ini,fim,prazo;
    if(pthread_condattr_init(&attr)||pthread_condattr_setclock(&attr,relogio)||
       pthread_cond_init(&cv,&attr)||pthread_condattr_destroy(&attr))return 86;
    if(pthread_mutex_lock(&mutex)||clock_gettime(CLOCK_MONOTONIC,&ini)||clock_gettime(relogio,&prazo))return 87;
    prazo.tv_nsec+=40000000;
    if(prazo.tv_nsec>=1000000000){++prazo.tv_sec;prazo.tv_nsec-=1000000000;}
    int r=pthread_cond_timedwait(&cv,&mutex,&prazo);
    if(clock_gettime(CLOCK_MONOTONIC,&fim)||pthread_mutex_unlock(&mutex)||
       pthread_cond_destroy(&cv)||pthread_mutex_destroy(&mutex)||r!=ETIMEDOUT)return 88;
    int64_t ns=(int64_t)(fim.tv_sec-ini.tv_sec)*1000000000+fim.tv_nsec-ini.tv_nsec;
    if(ns<40000000||ns>1000000000)return 89;
    return 0;
}
static _Atomic unsigned progresso_durante_sono;
static void *dorminhoco(void *arg){
    struct timespec ini,fim,prazo={0,60000000};
    if(clock_gettime(CLOCK_MONOTONIC,&ini)||nanosleep(&prazo,NULL)||clock_gettime(CLOCK_MONOTONIC,&fim))return (void*)(uintptr_t)1;
    int64_t ns=(int64_t)(fim.tv_sec-ini.tv_sec)*1000000000+fim.tv_nsec-ini.tv_nsec;
    if(ns<60000000||ns>1000000000||atomic_load(&progresso_durante_sono)!=1)return (void*)(uintptr_t)2;
    return arg;
}
static void *trabalhador(void *arg){
    atomic_store(&progresso_durante_sono,1);
    return arg;
}
static int prova_sono(void){
    pthread_attr_t attr;
    pthread_t a,b;
    void *ret=NULL;
    if(pthread_attr_init(&attr)||pthread_attr_setstacksize(&attr,64*1024)||
       pthread_attr_setguardsize(&attr,4096))return 90;
    if(pthread_create(&a,&attr,dorminhoco,(void*)(uintptr_t)301)||
       pthread_create(&b,&attr,trabalhador,(void*)(uintptr_t)302))return 91;
    if(pthread_join(a,&ret)||ret!=(void*)(uintptr_t)301||
       pthread_join(b,&ret)||ret!=(void*)(uintptr_t)302||pthread_attr_destroy(&attr))return 92;
    struct timespec ini,fim,prazo;
    if(clock_gettime(CLOCK_MONOTONIC,&ini))return 93;
    prazo=ini;
    prazo.tv_nsec+=30000000;
    if(prazo.tv_nsec>=1000000000){++prazo.tv_sec;prazo.tv_nsec-=1000000000;}
    if(clock_nanosleep(CLOCK_MONOTONIC,TIMER_ABSTIME,&prazo,NULL)||
       clock_gettime(CLOCK_MONOTONIC,&fim))return 94;
    int64_t ns=(int64_t)(fim.tv_sec-ini.tv_sec)*1000000000+fim.tv_nsec-ini.tv_nsec;
    if(ns<30000000||ns>1000000000)return 95;
    struct timespec invalido={0,1000000000};
    if(clock_nanosleep(CLOCK_MONOTONIC,0,&invalido,NULL)!=EINVAL)return 96;
    return 0;
}
int main(int argc,char **argv){
    int host=argc==2&&!strcmp(argv[1],"--host");
    if(argc!=1&&!host)return 84;
    if(!host){errno=0;if(open("/tmp/rascunho.txt",O_RDONLY)!=-1||errno!=ENOENT)return 99;}
    pthread_attr_t attr;
    pthread_t t;
    void *retorno=NULL;
    pai=getpid();
    local=41;
    if(pthread_attr_init(&attr))return 71;
    if(pthread_attr_setstacksize(&attr,64*1024))return 72;
    if(pthread_attr_setguardsize(&attr,4096))return 73;
    sigset_t anterior;
    if(mascara_configurar(SIGUSR1,&anterior)||mascara_conferir(SIGUSR1,SIGUSR2))return 97;
    int ms=mascara_raw(host);if(ms)return 150+ms;
    pid_t anteriores[3]={0,0,0};
    for(unsigned i=0;i<3;i++){
        uintptr_t dado=123+i;
        compartilhado=0;
        retorno=NULL;
        int r=pthread_create(&t,&attr,executar,(void*)dado);
        if(r)return 100+r;
        if(pthread_join(t,&retorno))return 75;
        if(mascara_conferir(SIGUSR1,SIGUSR2)||local!=41||compartilhado!=29+(int)dado||retorno!=(void*)dado||filho<=0||filho==pai)return 76;
        for(unsigned j=0;j<i;j++)if(filho==anteriores[j])return 78;
        anteriores[i]=filho;
    }
    if(pthread_sigmask(SIG_SETMASK,&anterior,NULL))return 98;
    pthread_t ts[3];
    if(pthread_barrier_init(&barreira,NULL,3))return 79;
    for(unsigned i=0;i<3;i++){
        int r=pthread_create(&ts[i],&attr,concorrente,(void*)(uintptr_t)i);
        if(r)return 100+r;
    }
    struct sysinfo si;
    if(!host&&(sysinfo(&si)||si.procs!=4))return 84;
    pthread_t excesso;
    if(!host&&pthread_create(&excesso,&attr,concorrente,(void*)(uintptr_t)3)!=EAGAIN)return 83;
    for(unsigned i=0;i<3;i++){
        retorno=NULL;
        if(pthread_join(ts[i],&retorno)||retorno!=(void*)(uintptr_t)(200+i)||
           local!=41||simultaneos[i]<=0||simultaneos[i]==pai)return 80;
        for(unsigned j=0;j<3;j++)if(simultaneos[i]==anteriores[j])return 81;
        for(unsigned j=0;j<i;j++)if(simultaneos[i]==simultaneos[j])return 82;
    }
    if(!host&&(sysinfo(&si)||si.procs!=1))return 84;
    if(atomic_load(&serial_barreira)!=1||pthread_barrier_destroy(&barreira)||pthread_attr_destroy(&attr))return 74;
    int timeout=prova_timeout(CLOCK_REALTIME);if(timeout)return timeout;
    timeout=prova_timeout(CLOCK_MONOTONIC);if(timeout)return timeout;
    timeout=prova_sono();if(timeout)return timeout;
    int sinais=prova_sinais(host);if(sinais)return 180+sinais;
    static const char msg[]="FURYA64: PTHREAD CREATE JOIN TLS E MEMORIA COMPARTILHADA OK\nFURYA64: PTHREAD TRES TIDS E REUSO SEQUENCIAL OK\nFURYA64: PTHREAD TRES FILHAS SIMULTANEAS BARREIRA REAL OK\nFURYA64: PTHREAD COND TIMEDWAIT MONOTONICO REALTIME OK\nFURYA64: PTHREAD NANOSLEEP COOPERATIVO OUTRA THREAD PROGREDIU OK\nFURYA64: PTHREAD MASCARA SINAIS HERANCA ISOLAMENTO E ERROS OK\nFURYA64: SINAL CLASSICO GLIBC HANDLER PENDENCIA SIGRETURN OK\n";
    if(write(1,msg,sizeof msg-1)!=(ssize_t)(sizeof msg-1))return 77;
    if(!host){
        static const char limite[]="FURYA64: PTHREAD LIMITE EAGAIN SEM THREAD PARCIAL OK\nFURYA64: PTHREAD SYSINFO QUATRO TAREFAS E UMA APOS JOIN OK\n";
        if(write(1,limite,sizeof limite-1)!=(ssize_t)(sizeof limite-1))return 85;
    }
    return 0;
}
