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
       0)return 238;
    struct timespec ts={0,30000000};
    if(clock_gettime(CLOCK_MONOTONIC,&a)||syscall(SYS_ppoll,&p,1,&ts,NULL,8)!=0||
       ts.tv_sec||ts.tv_nsec||clock_gettime(CLOCK_MONOTONIC,&b)||espera_ns(&a,&b)<30000000)return 215;
    ts=(struct timespec){0,30000000};
    if(clock_gettime(CLOCK_MONOTONIC,&a)||syscall(SYS_epoll_pwait2,e,&out,1,&ts,NULL,8)!=0||
       ts.tv_sec||ts.tv_nsec!=30000000||clock_gettime(CLOCK_MONOTONIC,&b)||espera_ns(&a,&b)<30000000)return 216;
    if(timerfd_settime(t,0,&tm,NULL))return 217;
    ts=(struct timespec){1,0};
    if(syscall(SYS_ppoll,&p,1,&ts,NULL,8)!=1||p.revents!=POLLIN||
       ts.tv_sec||ts.tv_nsec<=0||ts.tv_nsec>=1000000000||read(t,&v,8)!=8||v!=1)return 218;
    if(timerfd_settime(t,0,&tm,NULL)||syscall(SYS_epoll_pwait2,e,&out,1,&(struct timespec){1,0},NULL,8)!=1||
       out.data.u64!=789||read(t,&v,8)!=8||v!=1)return 219;
    ts=(struct timespec){0,1000000000};errno=0;
    if(syscall(SYS_ppoll,&p,1,&ts,NULL,8)!=-1||errno!=EINVAL||ts.tv_nsec!=1000000000)return 220;
    errno=0;if(syscall(SYS_ppoll,&p,1,0x100000,NULL,8)!=-1||errno!=EFAULT)return 221;
    errno=0;if(syscall(SYS_epoll_pwait2,e,&out,1,0x100000,NULL,8)!=-1||errno!=EFAULT)return 222;
    errno=0;if(syscall(SYS_ppoll,&p,1,NULL,NULL,8)!=-1||errno!=ENOSYS)return 223;
    errno=0;if(syscall(SYS_epoll_pwait2,e,&out,1,NULL,NULL,8)!=-1||errno!=ENOSYS)return 224;
    ts=(struct timespec){0,0};errno=0;if(syscall(SYS_ppoll,&p,1,&ts,0x100000,8)!=-1||errno!=ENOSYS)return 225;
    if(close(t)||close(e))return 226;
    static const char mais[]="FURYA64: GLIBC PPOLL EPOLL PWAIT2 TIMESPEC PIT OK\n";
    if(write(1,mais,sizeof mais-1)!=(ssize_t)(sizeof mais-1))return 227;
    static const char msg[]="FURYA64: GLIBC POLL EPOLL PWAIT TIMEOUT PIT EVENTO REAL OK\n";
    return write(1,msg,sizeof msg-1)==(ssize_t)(sizeof msg-1)?0:239;
}
#endif
