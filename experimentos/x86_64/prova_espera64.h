#ifndef FURYA_PROVA_ESPERA64_H
#define FURYA_PROVA_ESPERA64_H
#include <time.h>
static int64_t espera_ns(const struct timespec *a,const struct timespec *b){
    return (b->tv_sec-a->tv_sec)*1000000000LL+b->tv_nsec-a->tv_nsec;
}
static int provar_espera(void){
    int t=timerfd_create(CLOCK_MONOTONIC,TFD_NONBLOCK),e=epoll_create1(0);
    if(t<0||e<0)return 231;
    struct epoll_event ev={.events=EPOLLIN,.data.u64=789},out;
    if(epoll_ctl(e,EPOLL_CTL_ADD,t,&ev))return 232;
    struct pollfd p={.fd=t,.events=POLLIN};
    struct timespec a,b;
    if(clock_gettime(CLOCK_MONOTONIC,&a)||poll(&p,1,30)!=0||
       clock_gettime(CLOCK_MONOTONIC,&b)||espera_ns(&a,&b)<30000000)return 233;
    if(clock_gettime(CLOCK_MONOTONIC,&a)||epoll_wait(e,&out,1,30)!=0||
       clock_gettime(CLOCK_MONOTONIC,&b)||espera_ns(&a,&b)<30000000)return 234;
    struct itimerspec tm={{0,0},{0,70000000}};
    uint64_t v;
    if(timerfd_settime(t,0,&tm,NULL)||clock_gettime(CLOCK_MONOTONIC,&a)||
       poll(&p,1,1500)!=1||p.revents!=POLLIN||clock_gettime(CLOCK_MONOTONIC,&b)||
       espera_ns(&a,&b)>=1500000000LL||read(t,&v,8)!=8||v!=1)return 235;
    if(timerfd_settime(t,0,&tm,NULL)||clock_gettime(CLOCK_MONOTONIC,&a)||
       epoll_wait(e,&out,1,1500)!=1||out.events!=EPOLLIN||out.data.u64!=789||
       clock_gettime(CLOCK_MONOTONIC,&b)||espera_ns(&a,&b)>=1500000000LL||
       read(t,&v,8)!=8||v!=1)return 236;
    if(timerfd_settime(t,0,&tm,NULL)||
       syscall(SYS_epoll_pwait,e,&out,1,1500,NULL,8)!=1||
       out.data.u64!=789||read(t,&v,8)!=8||v!=1)return 237;
    errno=0;
    if(syscall(SYS_epoll_pwait,e,&out,1,0,0x100000,8)!=-1||errno!=ENOSYS||
       close(t)||close(e))return 238;
    static const char msg[]="FURYA64: GLIBC POLL EPOLL PWAIT TIMEOUT PIT EVENTO REAL OK\n";
    return write(1,msg,sizeof msg-1)==(ssize_t)(sizeof msg-1)?0:239;
}
#endif
