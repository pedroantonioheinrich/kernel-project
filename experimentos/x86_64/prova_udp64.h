#ifndef FURYA_PROVA_UDP64_H
#define FURYA_PROVA_UDP64_H
#include <sys/socket.h>
#include <sys/ioctl.h>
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
    int opt=-1;socklen_t on=4;
    if(getsockopt(fd,SOL_SOCKET,SO_TYPE,&opt,&on)||opt!=SOCK_DGRAM||on!=4||
       getsockopt(fd,SOL_SOCKET,SO_DOMAIN,&opt,&on)||opt!=AF_INET||
       getsockopt(fd,SOL_SOCKET,SO_PROTOCOL,&opt,&on)||opt!=IPPROTO_UDP)return 173;
    struct sockaddr_in local;socklen_t ln=sizeof local;
    if(getsockname(fd,(void*)&local,&ln)||ln!=16||local.sin_family!=AF_INET||
       ntohs(local.sin_port)<49153||ntohs(local.sin_port)>49215||local.sin_addr.s_addr!=htonl(0x0a00020f))return 174;
    errno=0;ln=sizeof local;if(getpeername(fd,(void*)&local,&ln)!=-1||errno!=ENOTCONN||ln!=16)return 175;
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
    int disponivel=-1;if(ioctl(fd,FIONREAD,&disponivel)||disponivel!=sizeof resp-1)return 186;
    errno=0;n=sizeof peer;
    if(syscall(SYS_recvfrom,fd,0x100000,1,0,&peer,&n)!=-1||errno!=EFAULT)return 88;
    memset(&peer,0x5a,sizeof peer);n=2;
    if(recvfrom(fd,buf,4,MSG_PEEK|MSG_TRUNC,(void*)&peer,&n)!=sizeof resp-1||
       n!=16||peer.sin_family!=AF_INET||peer.sin_port!=0x5a5a||memcmp(buf,resp,4))return 167;
    memset(&peer,0x5a,sizeof peer);n=0;
    if(recvfrom(fd,buf,4,MSG_PEEK,(void*)&peer,&n)!=4||n!=16||peer.sin_family!=0x5a5a||memcmp(buf,resp,4))return 168;
    if(syscall(SYS_recvfrom,fd,buf,4,MSG_PEEK,NULL,0x100000)!=4||memcmp(buf,resp,4))return 169;
    if(syscall(SYS_recvfrom,fd,NULL,0,MSG_PEEK|MSG_TRUNC,NULL,NULL)!=sizeof resp-1)return 170;
    p.revents=0;if(poll(&p,1,0)!=1||p.revents!=POLLIN||epoll_wait(e,&out,1,0)!=1)return 171;
    ssize_t recebido=-1;
    for(unsigned i=0;i<50;i++){
        n=sizeof peer;recebido=recvfrom(fd,buf,sizeof buf,MSG_DONTWAIT,(void*)&peer,&n);
        if(recebido>=0)break;
        if(errno!=EAGAIN)return 79;
        const struct timespec t={0,10000000};if(nanosleep(&t,NULL))return 80;
    }
    if(recebido!=sizeof resp-1||memcmp(buf,resp,sizeof resp-1)||n!=sizeof peer||
       peer.sin_family!=AF_INET||peer.sin_addr.s_addr!=dest.sin_addr.s_addr||!peer.sin_port)return 81;
    if(ioctl(fd,FIONREAD,&disponivel)||disponivel!=0)return 187;
    const char ack[]={0,4,0,1};
    if(epoll_wait(e,&out,1,0)!=0||sendto(fd,ack,sizeof ack,0,(void*)&peer,sizeof peer)!=sizeof ack||close(fd)||close(e))return 82;
    /* Dois sockets simultâneos; consultar o segundo primeiro sem roubar
     * a datagrama do primeiro, e confirmar ACKs em portas distintas. */
    int a=socket(AF_INET,SOCK_DGRAM|SOCK_NONBLOCK,0),b=socket(AF_INET,SOCK_DGRAM|SOCK_NONBLOCK,0);
    if(a<0||b<0||a==b)return 89;
    if(sendto(a,req,sizeof req,0,(void*)&dest,sizeof dest)!=sizeof req||
       sendto(b,req,sizeof req,0,(void*)&dest,sizeof dest)!=sizeof req)return 90;
    struct pollfd pb={b,POLLIN,0};
    if(poll(&pb,1,1500)!=1||pb.revents!=POLLIN)return 91;
    struct sockaddr_in pa,pbb;socklen_t na=sizeof pa,nb=sizeof pbb;
    if(recvfrom(b,buf,5,MSG_TRUNC,(void*)&pbb,&nb)!=sizeof resp-1||memcmp(buf,resp,5)||nb!=16)return 92;
    pb.revents=0;if(poll(&pb,1,0)!=0||pb.revents)return 92;
    struct pollfd pp={a,POLLIN,0};
    if(poll(&pp,1,1500)!=1||pp.revents!=POLLIN)return 93;
    if(recvfrom(a,buf,sizeof buf,0,(void*)&pa,&na)!=sizeof resp-1||memcmp(buf,resp,sizeof resp-1))return 94;
    if(sendto(a,ack,sizeof ack,0,(void*)&pa,sizeof pa)!=sizeof ack||
       sendto(b,ack,sizeof ack,0,(void*)&pbb,sizeof pbb)!=sizeof ack||close(a)||close(b))return 95;
    int slots[4];
    for(unsigned i=0;i<4;i++){slots[i]=socket(AF_INET,SOCK_DGRAM|SOCK_NONBLOCK,0);if(slots[i]<0)return 96;}
    errno=0;if(socket(AF_INET,SOCK_DGRAM|SOCK_NONBLOCK,0)!=-1||errno!=EMFILE)return 97;
    int alias=dup(slots[0]);if(alias<0||close(slots[0]))return 98;
    errno=0;if(socket(AF_INET,SOCK_DGRAM|SOCK_NONBLOCK,0)!=-1||errno!=EMFILE)return 99;
    if(close(alias))return 100;
    slots[0]=socket(AF_INET,SOCK_DGRAM|SOCK_NONBLOCK,0);if(slots[0]<0)return 101;
    for(unsigned i=0;i<4;i++)if(close(slots[i]))return 102;
    static const char meta[]="FURYA64: GLIBC UDP PEEK TRUNC SOCKADDR REAL OK\n";
    if(write(1,meta,sizeof meta-1)!=sizeof meta-1)return 172;
    static const char m[]="FURYA64: GLIBC UDP IP TFTP MULTISOCKET POLL EPOLL REAL OK\n";
    return write(1,m,sizeof m-1)==(ssize_t)(sizeof m-1)?0:83;
}
#ifdef TCP64_COM_LIBC
/* A rede é exclusivamente a fixture QEMU. Sem tráfego no teste host. */
static int provar_tcp_rede(void){
    int fd=socket(AF_INET,SOCK_STREAM|SOCK_NONBLOCK|SOCK_CLOEXEC,0);
    if(fd<0){
        if(errno!=ENETDOWN)return 121;
        static const char m[]="FURYA64: GLIBC TCP IP SEM PLACA SEGURO OK\n";
        return write(1,m,sizeof m-1)==(ssize_t)(sizeof m-1)?0:122;
    }
    int opt=-1;socklen_t on=4;
    if(getsockopt(fd,SOL_SOCKET,SO_TYPE,&opt,&on)||opt!=SOCK_STREAM||
       getsockopt(fd,SOL_SOCKET,SO_DOMAIN,&opt,&on)||opt!=AF_INET||
       getsockopt(fd,SOL_SOCKET,SO_PROTOCOL,&opt,&on)||opt!=IPPROTO_TCP)return 176;
    struct sockaddr_in local,remote;socklen_t ln=sizeof local;
    if(getsockname(fd,(void*)&local,&ln)||ln!=16||local.sin_addr.s_addr||local.sin_port)return 177;
    ln=sizeof remote;errno=0;if(getpeername(fd,(void*)&remote,&ln)!=-1||errno!=ENOTCONN)return 178;
    int udp=socket(AF_INET,SOCK_DGRAM|SOCK_NONBLOCK,0);if(udp<0)return 123;
    struct sockaddr_in ud={.sin_family=AF_INET,.sin_port=htons(69),.sin_addr.s_addr=htonl(0x0a000202)},peer;
    const char rrq[]={0,1,'p','r','o','v','a','6','4','.','t','x','t',0,'o','c','t','e','t',0};
    const char data[]="\0\3\0\1FURYA-X64 UDP TFTP PROVA\n";
    if(sendto(udp,rrq,sizeof rrq,0,(void*)&ud,sizeof ud)!=sizeof rrq)return 149;
    errno=0;if(socket(AF_INET,SOCK_STREAM|SOCK_NONBLOCK,0)!=-1||errno!=EBUSY)return 124;
    if(fcntl(fd,F_GETFD)!=FD_CLOEXEC||fcntl(fd,F_GETFL)!=(O_RDWR|O_NONBLOCK))return 125;
    struct stat st;if(fstat(fd,&st)||!S_ISSOCK(st.st_mode))return 126;
    struct sockaddr_in dest={.sin_family=AF_INET,.sin_port=htons(8080),.sin_addr.s_addr=htonl(0x0a000202)};
    errno=0;if(connect(fd,(void*)&dest,sizeof dest)!=-1||errno!=EACCES)return 127;
    dest.sin_addr.s_addr=htonl(0x0a000264);
    errno=0;if(syscall(SYS_connect,fd,0x100000,16)!=-1||errno!=EFAULT)return 128;
    errno=0;if(connect(fd,(void*)&dest,sizeof dest)!=-1||errno!=EINPROGRESS)return 129;
    struct pollfd p={fd,POLLOUT,0};
    if(poll(&p,1,1500)!=1||p.revents!=POLLOUT)return 130;
    struct pollfd up={udp,POLLIN,0};char ub[512];socklen_t pl=sizeof peer;
    if(poll(&up,1,1500)!=1||up.revents!=POLLIN)return 150;
    if(recvfrom(udp,ub,sizeof ub,0,(void*)&peer,&pl)!=sizeof data-1||memcmp(ub,data,sizeof data-1))return 151;
    const char uack[]={0,4,0,1};
    if(sendto(udp,uack,sizeof uack,0,(void*)&peer,sizeof peer)!=sizeof uack)return 152;
    int err=-1;socklen_t len=sizeof err;
    errno=0;if(syscall(SYS_getsockopt,fd,SOL_SOCKET,SO_ERROR,0x100000,&len)!=-1||errno!=EFAULT)return 131;
    if(getsockopt(fd,SOL_SOCKET,SO_ERROR,&err,&len)||err||len!=4)return 132;
    ln=sizeof local;if(getsockname(fd,(void*)&local,&ln)||ln!=16||local.sin_family!=AF_INET||
       ntohs(local.sin_port)<49216||ntohs(local.sin_port)>49231||local.sin_addr.s_addr!=htonl(0x0a00020f))return 179;
    ln=sizeof remote;if(getpeername(fd,(void*)&remote,&ln)||ln!=16||memcmp(&remote,&dest,sizeof dest))return 180;
    ln=2;remote.sin_family=0;if(getpeername(fd,(void*)&remote,&ln)||ln!=16||remote.sin_family!=AF_INET)return 181;
    ln=16;errno=0;if(syscall(SYS_getpeername,fd,0x100000,&ln)!=-1||errno!=EFAULT||ln!=16)return 182;
    static const char meta[]="FURYA64: SOCKET METADADOS IPv4 ENDERECOS REAIS OK\n";
    if(write(1,meta,sizeof meta-1)!=sizeof meta-1)return 183;
    errno=0;if(connect(fd,(void*)&dest,sizeof dest)!=-1||errno!=EISCONN)return 133;
    static const char req[]="GET /prova64 HTTP/1.0\r\nHost: 10.0.2.100\r\nConnection: close\r\n\r\n";
    static const char resp[]="HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 18\r\nConnection: close\r\n\r\nFURYA-X64 HTTP OK\n";
    char buf[512],peek[4];
    errno=0;if(syscall(SYS_write,fd,0x100000,1)!=-1||errno!=EFAULT)return 134;
    if(write(fd,req,sizeof req-1)!=sizeof req-1)return 135;
    up.revents=0;
    if(poll(&up,1,150)!=0||up.revents)return 153; // RX UDP encaminha segmentos TCP
    if(close(udp))return 154;
    int e=epoll_create1(0);struct epoll_event ev={.events=EPOLLIN|EPOLLRDHUP,.data.u64=0x544350},out;
    if(e<0||epoll_ctl(e,EPOLL_CTL_ADD,fd,&ev)||epoll_wait(e,&out,1,1500)!=1||!(out.events&EPOLLIN)||out.data.u64!=ev.data.u64)return 136;
    errno=0;if(syscall(SYS_read,fd,0x100000,1)!=-1||errno!=EFAULT)return 137;
    int disponivel=-1;if(ioctl(fd,FIONREAD,&disponivel)||disponivel<4)return 188;
    if(recv(fd,peek,sizeof peek,MSG_PEEK)!=sizeof peek||memcmp(peek,"HTTP",4))return 138;
    size_t total=0;for(unsigned i=0;i<20;i++){
        p.events=POLLIN|POLLRDHUP;p.revents=0;
        if(poll(&p,1,1500)!=1||!(p.revents&POLLIN))return 139;
        ssize_t n=read(fd,buf+total,7);
        if(n<0)return 140;
        if(!n)break;
        total+=(size_t)n;if(total>=sizeof buf-7)return 141;
    }
    if(total!=sizeof resp-1||memcmp(buf,resp,total)||read(fd,buf,1)!=0)return 142;
    if(ioctl(fd,FIONREAD,&disponivel)||disponivel!=0)return 189;
    errno=0;if(shutdown(fd,3)!=-1||errno!=EINVAL)return 146;
    if(shutdown(fd,SHUT_WR)||shutdown(fd,SHUT_WR))return 147;
    errno=0;if(send(fd,"x",1,MSG_NOSIGNAL)!=-1||errno!=EPIPE)return 148;
    int alias=dup(fd);if(alias<0||close(fd)||close(e)||close(alias))return 143;
    fd=socket(AF_INET,SOCK_DGRAM|SOCK_NONBLOCK,0);if(fd<0||close(fd))return 144;
    static const char m[]="FURYA64: GLIBC TCP IP CONNECT SO_ERROR HTTP POLL EPOLL FIN MULTIPLEX REAL OK\n";
    return write(1,m,sizeof m-1)==(ssize_t)(sizeof m-1)?0:145;
}
#ifdef DNS64_COM_LIBC
/* DNS/TCP sintético: apenas a fixture virtual, sem resolvedor público. */
static int provar_dns_rede(void){
    int fd=socket(AF_INET,SOCK_STREAM|SOCK_NONBLOCK,0);
    if(fd<0){
        if(errno!=ENETDOWN)return 155;
        static const char m[]="FURYA64: GLIBC DNS TCP SEM PLACA SEGURO OK\n";
        return write(1,m,sizeof m-1)==(ssize_t)(sizeof m-1)?0:156;
    }
    struct sockaddr_in dest={.sin_family=AF_INET,.sin_port=htons(53),.sin_addr.s_addr=htonl(0x0a000264)};
    errno=0;if(connect(fd,(void*)&dest,sizeof dest)!=-1||errno!=EINPROGRESS)return 157;
    struct pollfd p={fd,POLLOUT,0};
    if(poll(&p,1,1500)!=1||p.revents!=POLLOUT)return 158;
    int erro;socklen_t len=sizeof erro;if(getsockopt(fd,SOL_SOCKET,SO_ERROR,&erro,&len)||erro)return 159;
    const unsigned char query[]={0,33,0x42,0x42,1,0,0,1,0,0,0,0,0,0,4,'d','e','m','o',5,'f','u','r','y','a',4,'t','e','s','t',0,0,1,0,1};
    const unsigned char answer[]={0,49,0x42,0x42,0x81,0x80,0,1,0,1,0,0,0,0,4,'d','e','m','o',5,'f','u','r','y','a',4,'t','e','s','t',0,0,1,0,1,0xc0,0x0c,0,1,0,1,0,0,0,60,0,4,10,0,2,100};
    if(write(fd,query,sizeof query)!=sizeof query)return 160;
    unsigned char buf[80];size_t n=0;
    for(unsigned i=0;i<20;i++){
        p.events=POLLIN|POLLRDHUP;p.revents=0;
        if(poll(&p,1,1500)!=1||!(p.revents&POLLIN))return 161;
        ssize_t k=read(fd,buf+n,11);if(k<0)return 162;if(!k)break;n+=(size_t)k;
        if(n>=sizeof buf-11)return 163;
    }
    if(n!=sizeof answer||memcmp(buf,answer,n)||read(fd,buf,1)!=0)return 164;
    if(shutdown(fd,SHUT_WR)||close(fd))return 165;
    static const char m[]="FURYA64: GLIBC DNS TCP VIRTUAL QUERY ANSWER A REAL OK\n";
    return write(1,m,sizeof m-1)==(ssize_t)(sizeof m-1)?0:166;
}
#endif
#endif
#endif
