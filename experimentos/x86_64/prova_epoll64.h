#ifndef FURYA_PROVA_EPOLL64_H
#define FURYA_PROVA_EPOLL64_H
#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <poll.h>
#include <fcntl.h>
/* epoll genuíno glibc no laboratório, timeout zero. */
static int provar_epoll(void){
    errno=0;
    if(epoll_create1(1)!=-1||errno!=EINVAL)return 242;
    int e=epoll_create1(EPOLL_CLOEXEC),f=eventfd(0,EFD_NONBLOCK),p[2];
    if(e<0||f<0||syscall(SYS_pipe2,p,O_NONBLOCK)||fcntl(e,F_GETFD)!=FD_CLOEXEC)return 243;
    struct epoll_event ev={.events=EPOLLIN,.data.u64=0x1111222233334444ULL},out[4];
    if(epoll_ctl(e,EPOLL_CTL_ADD,f,&ev)||epoll_wait(e,out,4,0)!=0)return 244;
    errno=0;
    if(epoll_wait(e,out,0,0)!=-1||errno!=EINVAL)return 244;
    errno=0;
    if(epoll_wait(e,out,4,-1)!=-1||errno!=ENOSYS)return 244;
    int reg=open("/tmp/reuso",O_RDONLY);
    if(reg<0)return 244;
    errno=0;
    if(epoll_ctl(e,EPOLL_CTL_ADD,reg,&ev)!=-1||errno!=EPERM||close(reg))return 244;
    errno=0;
    if(epoll_ctl(e,EPOLL_CTL_ADD,f,&ev)!=-1||errno!=EEXIST)return 245;
    errno=0;
    if(epoll_ctl(e,EPOLL_CTL_MOD,p[0],&ev)!=-1||errno!=ENOENT)return 246;
    ev.data.u64=0x5555666677778888ULL;
    if(epoll_ctl(e,EPOLL_CTL_ADD,p[0],&ev))return 247;
    errno=0;
    if(epoll_ctl(e,EPOLL_CTL_ADD,e,&ev)!=-1||errno!=EINVAL)return 248;
    ev.events=EPOLLIN|EPOLLET;
    errno=0;
    if(epoll_ctl(e,EPOLL_CTL_MOD,f,&ev)!=-1||errno!=EINVAL)return 249;
    if(eventfd_write(f,3)||write(p[1],"xy",2)!=2)return 250;
    if(epoll_wait(e,out,4,0)!=2||out[0].events!=EPOLLIN||out[1].events!=EPOLLIN)return 251;
    /* Exercita cursor circular com maxevents=1 e dois alvos prontos. */
    if(epoll_wait(e,out,1,0)!=1)return 252;
    uint64_t a=out[0].data.u64;
    if(epoll_wait(e,out,1,0)!=1||a==out[0].data.u64)return 253;
    eventfd_t v;
    if(eventfd_read(f,&v)||v!=3||epoll_wait(e,out,4,0)!=1||
       out[0].data.u64!=0x5555666677778888ULL)return 254;
    char buf[2];
    if(read(p[0],buf,2)!=2||close(p[1])||epoll_wait(e,out,4,0)!=1||
       out[0].events!=EPOLLHUP)return 201;
    if(epoll_ctl(e,EPOLL_CTL_DEL,p[0],NULL)||close(p[0]))return 202;
    ev.events=EPOLLOUT;ev.data.u64=0xaabbccdd11223344ULL;
    if(epoll_ctl(e,EPOLL_CTL_MOD,f,&ev)||epoll_wait(e,out,4,0)!=1||
       out[0].events!=EPOLLOUT||out[0].data.u64!=ev.data.u64)return 203;
    errno=0;
    if(syscall(SYS_epoll_wait,e,0x100000,4,0)!=-1||errno!=EFAULT)return 204;
    errno=0;
    if(syscall(SYS_epoll_ctl,e,EPOLL_CTL_MOD,f,0x100000)!=-1||errno!=EFAULT)return 205;
    if(epoll_wait(e,out,4,0)!=1||out[0].data.u64!=ev.data.u64)return 206;
    int d=dup(f),alias=dup(e);
    if(d<0||alias<0)return 207;
    ev.data.u64=777;
    if(epoll_ctl(e,EPOLL_CTL_ADD,d,&ev)||epoll_wait(e,out,4,0)!=2||close(f)||close(e))return 207;
    /* FD original fechado, mas as duas inscrições permanecem pelo alias. */
    if(epoll_wait(alias,out,4,0)!=2)return 208;
    int g=eventfd(1,EFD_NONBLOCK);
    if(g<0)return 208;
    if(g!=f){if(dup2(g,f)!=f||close(g))return 208;g=f;}
    ev.events=EPOLLIN;ev.data.u64=888;
    if(g!=f||epoll_ctl(alias,EPOLL_CTL_ADD,g,&ev)||epoll_wait(alias,out,4,0)!=3||
       close(g)||epoll_wait(alias,out,4,0)!=2)return 208;
    if(epoll_ctl(alias,EPOLL_CTL_DEL,d,NULL)||epoll_wait(alias,out,4,0)!=1||
       close(d)||epoll_wait(alias,out,4,0)!=0)return 208;
    f=eventfd(1,EFD_NONBLOCK);
    if(f<0||epoll_wait(alias,out,4,0)!=0)return 209;
    if(syscall(SYS_pipe2,p,O_NONBLOCK))return 209;
    ev.events=EPOLLIN;ev.data.u64=99;
    if(epoll_ctl(alias,EPOLL_CTL_ADD,p[1],&ev)||close(p[0])||
       epoll_wait(alias,out,4,0)!=1||out[0].events!=EPOLLERR||
       close(p[1])||epoll_wait(alias,out,4,0)!=0)return 209;
    ev.events=EPOLLIN;ev.data.u64=123;
    if(epoll_ctl(alias,EPOLL_CTL_ADD,f,&ev)||epoll_wait(alias,out,4,0)!=1||
       out[0].data.u64!=123||close(alias)||close(f))return 210;
    static const char msg[]="FURYA64: GLIBC EPOLL EVENTFD PIPE PRONTIDAO ALIASES OK\n";
    return write(1,msg,sizeof msg-1)==(ssize_t)(sizeof msg-1)?0:211;
}
#endif
