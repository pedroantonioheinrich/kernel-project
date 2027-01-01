#ifndef FURYA_PROVA_TIMERFD64_H
#define FURYA_PROVA_TIMERFD64_H
#include <sys/timerfd.h>
#include <time.h>
static int provar_timerfd(void){
    errno=0;
    if(timerfd_create(CLOCK_REALTIME,TFD_NONBLOCK)!=-1||errno!=EINVAL)return 212;
    int t=timerfd_create(CLOCK_MONOTONIC,TFD_NONBLOCK|TFD_CLOEXEC);
    int e=epoll_create1(EPOLL_CLOEXEC);
    if(t<0||e<0||fcntl(t,F_GETFD)!=FD_CLOEXEC||fcntl(t,F_GETFL)!=O_RDWR+O_NONBLOCK)return 213;
    struct stat st;
    if(fstat(t,&st)||st.st_size||(st.st_mode&0777)!=0600)return 213;
    struct epoll_event ev={.events=EPOLLIN,.data.u64=54321},out;
    if(epoll_ctl(e,EPOLL_CTL_ADD,t,&ev))return 214;
    struct itimerspec tm={{0,0},{0,100000000}},old,cur;
    if(timerfd_settime(t,0,&tm,&old)||old.it_value.tv_sec||old.it_value.tv_nsec||
       timerfd_gettime(t,&cur)||cur.it_value.tv_sec||cur.it_value.tv_nsec<=0)return 215;
    uint64_t v;
    errno=0;
    if(read(t,&v,8)!=-1||errno!=EAGAIN)return 216;
    struct pollfd p={.fd=t,.events=POLLIN|POLLOUT};
    if(poll(&p,1,0)||epoll_wait(e,&out,1,0))return 217;
    struct timespec pausa={0,180000000};
    if(nanosleep(&pausa,NULL)||poll(&p,1,0)!=1||p.revents!=POLLIN||
       epoll_wait(e,&out,1,0)!=1||out.events!=EPOLLIN||out.data.u64!=54321)return 218;
    errno=0;
    if(syscall(SYS_read,t,0x100000,8)!=-1||errno!=EFAULT)return 219;
    if(read(t,&v,8)!=8||v!=1||timerfd_gettime(t,&cur)||cur.it_value.tv_sec||cur.it_value.tv_nsec||
       epoll_wait(e,&out,1,0))return 220;
    int d=dup(t);
    if(d<0||close(t))return 221;
    tm.it_interval.tv_nsec=20000000;
    tm.it_value.tv_nsec=20000000;
    if(timerfd_settime(d,0,&tm,NULL))return 222;
    pausa.tv_nsec=110000000;
    if(nanosleep(&pausa,NULL)||read(d,&v,8)!=8||v<4)return 223;
    tm.it_value.tv_nsec=1000000000;
    errno=0;
    if(timerfd_settime(d,0,&tm,NULL)!=-1||errno!=EINVAL||
       timerfd_gettime(d,&cur)||cur.it_interval.tv_nsec!=20000000)return 224;
    memset(&tm,0,sizeof tm);
    errno=0;
    if(syscall(SYS_timerfd_settime,d,0,&tm,0x100000)!=-1||errno!=EFAULT||
       timerfd_gettime(d,&cur)||cur.it_interval.tv_nsec!=20000000)return 225;
    errno=0;
    if(syscall(SYS_timerfd_gettime,d,0x100000)!=-1||errno!=EFAULT)return 225;
    if(timerfd_settime(d,0,&tm,&tm)||tm.it_interval.tv_nsec!=20000000||
       timerfd_gettime(d,&cur)||cur.it_interval.tv_nsec||cur.it_value.tv_nsec)return 225;
    errno=0;
    if(read(d,&v,8)!=-1||errno!=EAGAIN)return 226;
    memset(&tm,0,sizeof tm);
    if(clock_gettime(CLOCK_MONOTONIC,&tm.it_value))return 227;
    tm.it_value.tv_nsec+=30000000;
    if(tm.it_value.tv_nsec>=1000000000){tm.it_value.tv_nsec-=1000000000;tm.it_value.tv_sec++;}
    if(timerfd_settime(d,TFD_TIMER_ABSTIME,&tm,NULL))return 228;
    pausa.tv_nsec=70000000;
    if(nanosleep(&pausa,NULL)||epoll_wait(e,&out,1,0)!=1||read(d,&v,8)!=8||v!=1||
       close(d)||epoll_wait(e,&out,1,0)||close(e))return 229;
    static const char msg[]="FURYA64: GLIBC TIMERFD PIT POLL EPOLL PERIODICO ABSOLUTO OK\n";
    return write(1,msg,sizeof msg-1)==(ssize_t)(sizeof msg-1)?0:230;
}
#endif
