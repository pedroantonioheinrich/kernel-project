#ifndef FURYA_PROVA_UDP64_H
#define FURYA_PROVA_UDP64_H
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <time.h>
static int provar_udp_rede(void){
    int fd=socket(AF_INET,SOCK_DGRAM|SOCK_NONBLOCK|SOCK_CLOEXEC,0);
    if(fd<0){
        if(errno!=ENETDOWN)return 71;
        static const char m[]="FURYA64: GLIBC UDP IP SEM PLACA SEGURO OK\n";
        return write(1,m,sizeof m-1)==(ssize_t)(sizeof m-1)?0:72;
    }
    struct sockaddr_in dest={.sin_family=AF_INET,.sin_port=htons(69),.sin_addr.s_addr=htonl(0x0a000202)},peer;
    socklen_t n=sizeof peer;char buf[512];
    const char req[]={0,1,'p','r','o','v','a','6','4','.','t','x','t',0,'o','c','t','e','t',0};
    const char resp[]="\0\3\0\1FURYA-X64 UDP TFTP PROVA\n";
    if(fcntl(fd,F_GETFD)!=FD_CLOEXEC)return 73;
    struct stat st;if(fstat(fd,&st)||!S_ISSOCK(st.st_mode))return 74;
    errno=0;if(recvfrom(fd,buf,sizeof buf,MSG_DONTWAIT,(void*)&peer,&n)!=-1||errno!=EAGAIN)return 75;
    dest.sin_addr.s_addr=htonl(0x0a000264);
    errno=0;if(sendto(fd,req,sizeof req,0,(void*)&dest,sizeof dest)!=-1||errno!=EACCES)return 76;
    dest.sin_addr.s_addr=htonl(0x0a000202);
    errno=0;if(syscall(SYS_sendto,fd,0x100000,1,0,&dest,sizeof dest)!=-1||errno!=EFAULT)return 77;
    struct pollfd p={fd,POLLIN|POLLOUT,0};
    if(poll(&p,1,0)!=1||p.revents!=POLLOUT)return 84;
    int e=epoll_create1(EPOLL_CLOEXEC);struct epoll_event ev={.events=EPOLLIN,.data.u64=0x3344},out;
    if(e<0||epoll_ctl(e,EPOLL_CTL_ADD,fd,&ev)||epoll_wait(e,&out,1,0)!=0)return 85;
    if(sendto(fd,req,sizeof req,MSG_DONTWAIT,(void*)&dest,sizeof dest)!=sizeof req)return 78;
    if(epoll_wait(e,&out,1,1500)!=1||out.events!=EPOLLIN||out.data.u64!=ev.data.u64)return 86;
    p.events=POLLIN;p.revents=0;if(poll(&p,1,0)!=1||p.revents!=POLLIN)return 87;
    errno=0;n=sizeof peer;
    if(syscall(SYS_recvfrom,fd,0x100000,1,0,&peer,&n)!=-1||errno!=EFAULT)return 88;
    ssize_t recebido=-1;
    for(unsigned i=0;i<50;i++){
        n=sizeof peer;recebido=recvfrom(fd,buf,sizeof buf,MSG_DONTWAIT,(void*)&peer,&n);
        if(recebido>=0)break;
        if(errno!=EAGAIN)return 79;
        const struct timespec t={0,10000000};if(nanosleep(&t,NULL))return 80;
    }
    if(recebido!=sizeof resp-1||memcmp(buf,resp,sizeof resp-1)||n!=sizeof peer||
       peer.sin_family!=AF_INET||peer.sin_addr.s_addr!=dest.sin_addr.s_addr||!peer.sin_port)return 81;
    const char ack[]={0,4,0,1};
    if(epoll_wait(e,&out,1,0)!=0||sendto(fd,ack,sizeof ack,0,(void*)&peer,sizeof peer)!=sizeof ack||close(fd)||close(e))return 82;
    static const char m[]="FURYA64: GLIBC UDP IP TFTP SOCKET POLL EPOLL REAL OK\n";
    return write(1,m,sizeof m-1)==(ssize_t)(sizeof m-1)?0:83;
}
#endif
