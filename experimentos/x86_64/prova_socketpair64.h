#ifndef FURYA_SOCKETPAIR64_H
#define FURYA_SOCKETPAIR64_H
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/epoll.h>
#include <sys/syscall.h>
#include <poll.h>
#ifndef POLLRDHUP
#define POLLRDHUP 0x2000
#endif
#include <fcntl.h>
static int provar_socketpair(void){
    int s[2]={-1,-1},t[2]={-3,-3};char dados[4096],buf[4096];
    errno=0;if(socketpair(AF_INET,SOCK_STREAM|SOCK_NONBLOCK,0,s)!=-1||errno!=EAFNOSUPPORT||s[0]!=-1)return 71;
    errno=0;if(socketpair(AF_UNIX,SOCK_STREAM|SOCK_NONBLOCK,1,s)!=-1||errno!=EPROTONOSUPPORT)return 72;
    errno=0;if(syscall(SYS_socketpair,AF_UNIX,SOCK_STREAM|SOCK_NONBLOCK,0,0x100000)!=-1||errno!=EFAULT)return 73;
    if(socketpair(AF_UNIX,SOCK_STREAM|SOCK_NONBLOCK|SOCK_CLOEXEC,0,s)||s[0]==s[1])return 74;
    int opt=-1;socklen_t on=sizeof opt;
    if(getsockopt(s[0],SOL_SOCKET,SO_TYPE,&opt,&on)||opt!=SOCK_STREAM||
       getsockopt(s[0],SOL_SOCKET,SO_DOMAIN,&opt,&on)||opt!=AF_UNIX||
       getsockopt(s[0],SOL_SOCKET,SO_PROTOCOL,&opt,&on)||opt||
       getsockopt(s[0],SOL_SOCKET,SO_ERROR,&opt,&on)||opt)return 109;
    struct sockaddr sa={0};socklen_t sl=sizeof sa;
    if(getsockname(s[0],&sa,&sl)||sl!=2||sa.sa_family!=AF_UNIX)return 110;
    sl=sizeof sa;sa.sa_family=0;if(getpeername(s[1],&sa,&sl)||sl!=2||sa.sa_family!=AF_UNIX)return 111;
    sl=0;if(getsockname(s[1],0,&sl)||sl!=2)return 112;
    sl=0;errno=0;if(getsockopt(s[0],SOL_SOCKET,SO_TYPE,&opt,&sl)!=-1||errno!=EINVAL||sl)return 113;
    if(fcntl(s[0],F_GETFD)!=FD_CLOEXEC||fcntl(s[1],F_GETFL)!=(O_RDWR|O_NONBLOCK))return 75;
    struct stat st,st2;if(fstat(s[0],&st)||!S_ISSOCK(st.st_mode)||fstat(s[1],&st2)||st.st_ino==st2.st_ino)return 76;
    errno=0;if(socketpair(AF_UNIX,SOCK_STREAM|SOCK_NONBLOCK,0,t)!=-1||errno!=EMFILE||t[0]!=-3)return 77;
    errno=0;if(read(s[0],buf,1)!=-1||errno!=EAGAIN)return 78;
    struct pollfd p[2]={{s[0],POLLIN|POLLOUT,0},{s[1],POLLIN|POLLOUT,0}};
    if(poll(p,2,0)!=2||p[0].revents!=POLLOUT||p[1].revents!=POLLOUT)return 79;
    for(unsigned i=0;i<sizeof dados;i++)dados[i]=(char)(i%251);
    if(write(s[0],dados,sizeof dados)!=sizeof dados)return 80;
    int disponivel=-1;if(ioctl(s[1],FIONREAD,&disponivel)||disponivel!=sizeof dados)return 114;
    if(ioctl(s[0],FIONREAD,&disponivel)||disponivel!=0)return 115;
    errno=0;if(write(s[0],"x",1)!=-1||errno!=EAGAIN)return 81;
    if(poll(p,2,0)!=1||p[0].revents||p[1].revents!=(POLLIN|POLLOUT))return 82;
    errno=0;if(syscall(SYS_read,s[1],0x100000,1)!=-1||errno!=EFAULT)return 83;
    if(read(s[1],buf,7)!=7||memcmp(buf,dados,7)||write(s[0],"abcdefghi",9)!=7)return 84;
    if(ioctl(s[1],FIONREAD,&disponivel)||disponivel!=sizeof dados)return 116;
    if(read(s[1],buf,sizeof buf)!=sizeof buf||memcmp(buf,dados+7,sizeof dados-7)||memcmp(buf+sizeof dados-7,"abcdefg",7))return 85;
    if(write(s[1],"volta",5)!=5)return 86;
    int alias=dup(s[0]);if(alias<0||fstat(alias,&st2)||st2.st_ino!=st.st_ino||close(s[0]))return 87;
    int e=epoll_create1(EPOLL_CLOEXEC);struct epoll_event ev={.events=EPOLLIN,.data.u64=0x11223344},out;
    if(e<0||epoll_ctl(e,EPOLL_CTL_ADD,alias,&ev)||epoll_wait(e,&out,1,0)!=1||out.events!=EPOLLIN||out.data.u64!=ev.data.u64)return 88;
    if(close(s[1])||epoll_wait(e,&out,1,0)!=1||out.events!=(EPOLLIN|EPOLLHUP))return 89;
    if(read(alias,buf,5)!=5||memcmp(buf,"volta",5)||read(alias,buf,1)!=0)return 90;
    errno=0;if(write(alias,"x",1)!=-1||errno!=EPIPE)return 91;
    errno=0;if(fcntl(alias,F_SETFL,0)!=-1||errno!=ENOSYS)return 92;
    if(close(alias)||epoll_wait(e,&out,1,0)!=0||close(e))return 93;
    if(socketpair(AF_UNIX,SOCK_STREAM|SOCK_NONBLOCK,0,s))return 94;
    errno=0;if(read(s[0],buf,1)!=-1||errno!=EAGAIN)return 95;
    if(send(s[1],"abc",3,MSG_NOSIGNAL)!=3||recv(s[0],buf,2,MSG_PEEK)!=2||memcmp(buf,"ab",2))return 97;
    if(recv(s[0],buf,3,0)!=3||memcmp(buf,"abc",3))return 98;
    if(send(s[0],"final",5,0)!=5||shutdown(s[0],SHUT_WR))return 99;
    p[0].fd=s[1];p[0].events=POLLIN|POLLRDHUP;p[0].revents=0;
    if(poll(p,1,0)!=1||p[0].revents!=(POLLIN|POLLRDHUP))return 100;
    e=epoll_create1(0);ev.events=EPOLLIN|EPOLLRDHUP;ev.data.u64=42;
    if(e<0||epoll_ctl(e,EPOLL_CTL_ADD,s[1],&ev)||epoll_wait(e,&out,1,0)!=1||out.events!=(EPOLLIN|EPOLLRDHUP))return 101;
    if(recv(s[1],buf,5,0)!=5||memcmp(buf,"final",5)||recv(s[1],buf,1,0)!=0)return 102;
    errno=0;if(send(s[0],"x",1,MSG_NOSIGNAL)!=-1||errno!=EPIPE)return 103;
    if(send(s[1],"reply",5,MSG_DONTWAIT)!=5||shutdown(s[0],SHUT_RD)||recv(s[0],buf,5,0)!=5||memcmp(buf,"reply",5)||recv(s[0],buf,1,0)!=0)return 104;
    errno=0;if(send(s[1],"x",1,MSG_NOSIGNAL)!=-1||errno!=EPIPE)return 105;
    errno=0;if(shutdown(s[0],3)!=-1||errno!=EINVAL)return 106;
    errno=0;if(send(s[0],"",0,0x100000)!=-1||errno!=EOPNOTSUPP)return 107;
    if(close(e))return 108;
    if(close(s[0])||close(s[1]))return 96;
    static const char msg[]="FURYA64: GLIBC SOCKETPAIR UNIX STREAM SEND RECV PEEK SHUTDOWN RDHUP OK\n";
    return write(1,msg,sizeof msg-1)==(ssize_t)(sizeof msg-1)?0:97;
}
#endif
