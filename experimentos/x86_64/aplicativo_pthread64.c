/* Prova de pthread real vinculada à glibc local, sem runtime próprio. */
#include <pthread.h>
#include <stdint.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <sys/syscall.h>
#include <stdatomic.h>
#include <errno.h>
#include <time.h>
static _Thread_local int local=17;
static volatile int compartilhado;
static pid_t pai,filho;
static void *executar(void *arg){
    if(local!=17||getpid()!=pai)return (void*)(uintptr_t)1;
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
int main(int argc,char **argv){
    int host=argc==2&&!strcmp(argv[1],"--host");
    if(argc!=1&&!host)return 84;
    pthread_attr_t attr;
    pthread_t t;
    void *retorno=NULL;
    pai=getpid();
    local=41;
    if(pthread_attr_init(&attr))return 71;
    if(pthread_attr_setstacksize(&attr,64*1024))return 72;
    if(pthread_attr_setguardsize(&attr,4096))return 73;
    pid_t anteriores[3]={0,0,0};
    for(unsigned i=0;i<3;i++){
        uintptr_t dado=123+i;
        compartilhado=0;
        retorno=NULL;
        int r=pthread_create(&t,&attr,executar,(void*)dado);
        if(r)return 100+r;
        if(pthread_join(t,&retorno))return 75;
        if(local!=41||compartilhado!=29+(int)dado||retorno!=(void*)dado||filho<=0||filho==pai)return 76;
        for(unsigned j=0;j<i;j++)if(filho==anteriores[j])return 78;
        anteriores[i]=filho;
    }
    pthread_t ts[3];
    if(pthread_barrier_init(&barreira,NULL,3))return 79;
    for(unsigned i=0;i<3;i++){
        int r=pthread_create(&ts[i],&attr,concorrente,(void*)(uintptr_t)i);
        if(r)return 100+r;
    }
    pthread_t excesso;
    if(!host&&pthread_create(&excesso,&attr,concorrente,(void*)(uintptr_t)3)!=EAGAIN)return 83;
    for(unsigned i=0;i<3;i++){
        retorno=NULL;
        if(pthread_join(ts[i],&retorno)||retorno!=(void*)(uintptr_t)(200+i)||
           local!=41||simultaneos[i]<=0||simultaneos[i]==pai)return 80;
        for(unsigned j=0;j<3;j++)if(simultaneos[i]==anteriores[j])return 81;
        for(unsigned j=0;j<i;j++)if(simultaneos[i]==simultaneos[j])return 82;
    }
    if(atomic_load(&serial_barreira)!=1||pthread_barrier_destroy(&barreira)||pthread_attr_destroy(&attr))return 74;
    int timeout=prova_timeout(CLOCK_REALTIME);if(timeout)return timeout;
    timeout=prova_timeout(CLOCK_MONOTONIC);if(timeout)return timeout;
    static const char msg[]="FURYA64: PTHREAD CREATE JOIN TLS E MEMORIA COMPARTILHADA OK\nFURYA64: PTHREAD TRES TIDS E REUSO SEQUENCIAL OK\nFURYA64: PTHREAD TRES FILHAS SIMULTANEAS BARREIRA REAL OK\nFURYA64: PTHREAD COND TIMEDWAIT MONOTONICO REALTIME OK\n";
    if(write(1,msg,sizeof msg-1)!=(ssize_t)(sizeof msg-1))return 77;
    if(!host){
        static const char limite[]="FURYA64: PTHREAD LIMITE EAGAIN SEM THREAD PARCIAL OK\n";
        if(write(1,limite,sizeof limite-1)!=(ssize_t)(sizeof limite-1))return 85;
    }
    return 0;
}
