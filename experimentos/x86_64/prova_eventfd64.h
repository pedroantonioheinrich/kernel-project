#ifndef FURYA_PROVA_EVENTFD64_H
#define FURYA_PROVA_EVENTFD64_H
#include <sys/eventfd.h>
#include <sys/stat.h>
#include <poll.h>
#include <fcntl.h>
/* APIs glibc reais, executadas apenas na VM Furya. */
static int provar_eventfd(void){
    eventfd_t v=0;
    errno=0;
    if(eventfd(0,EFD_NONBLOCK|2)!=-1||errno!=EINVAL)return 215;
    errno=0;
    if(eventfd(0,0)!=-1||errno!=ENOSYS)return 216;
    int f=eventfd(2,EFD_NONBLOCK|EFD_CLOEXEC);
    int s=eventfd(3,EFD_NONBLOCK|EFD_SEMAPHORE);
    if(f<0||s<0||fcntl(f,F_GETFD)!=FD_CLOEXEC||
       fcntl(f,F_GETFL)!=(O_RDWR|O_NONBLOCK))return 217;
    struct stat st;
    if(fstat(f,&st)||st.st_size||(st.st_mode&0777)!=0600)return 218;
    struct pollfd p[2]={{.fd=f,.events=POLLIN|POLLOUT},{.fd=s,.events=POLLIN|POLLOUT}};
    if(poll(p,2,0)!=2||p[0].revents!=(POLLIN|POLLOUT)||p[1].revents!=(POLLIN|POLLOUT))return 219;
    int d=dup(f);
    if(d<0||fcntl(d,F_GETFD)||eventfd_write(d,5)||eventfd_read(f,&v)||v!=7)return 220;
    errno=0;
    if(eventfd_read(d,&v)!=-1||errno!=EAGAIN)return 221;
    if(poll(p,2,0)!=2||p[0].revents!=POLLOUT||p[1].revents!=(POLLIN|POLLOUT))return 222;
    if(eventfd_read(s,&v)||v!=1||eventfd_read(s,&v)||v!=1)return 223;
    if(eventfd_write(f,UINT64_MAX-1)||poll(p,2,0)!=2||p[0].revents!=POLLIN)return 224;
    errno=0;
    if(eventfd_write(f,1)!=-1||errno!=EAGAIN)return 225;
    errno=0;
    if(eventfd_write(f,UINT64_MAX)!=-1||errno!=EINVAL)return 226;
    errno=0;
    if(syscall(SYS_read,f,0x100000,8)!=-1||errno!=EFAULT)return 227;
    if(eventfd_read(d,&v)||v!=UINT64_MAX-1)return 228;
    errno=0;
    if(syscall(SYS_write,f,0x100000,8)!=-1||errno!=EFAULT)return 229;
    errno=0;
    if(syscall(SYS_write,f,&v,7)!=-1||errno!=EINVAL)return 230;
    errno=0;
    if(syscall(SYS_read,f,&v,7)!=-1||errno!=EINVAL)return 231;
    errno=0;
    if(syscall(SYS_write,f,&v,9)!=-1||errno!=EINVAL)return 232;
    uint64_t largo[2]={0,0x123456789abcdef0ULL};
    if(eventfd_write(f,0)||eventfd_write(f,12)||read(d,largo,16)!=8||
       largo[0]!=12||largo[1]!=0x123456789abcdef0ULL)return 232;
    errno=0;
    if(lseek(f,0,SEEK_SET)!=-1||errno!=ESPIPE)return 232;
    errno=0;
    if(fcntl(f,F_SETFL,0)!=-1||errno!=ENOSYS)return 233;
    if(close(f)||eventfd_write(d,9)||eventfd_read(d,&v)||v!=9||close(d))return 234;
    if(eventfd_read(s,&v)||v!=1||close(s))return 235;
    /* Esgotamento, reuso limpo e fechamento da última referência. */
    int fd[8];
    for(int i=0;i<8;i++){fd[i]=eventfd(i,EFD_NONBLOCK);if(fd[i]<0)return 236;}
    errno=0;
    if(eventfd(0,EFD_NONBLOCK)!=-1||errno!=EMFILE)return 237;
    for(int i=0;i<8;i++)if(close(fd[i]))return 238;
    f=eventfd(0,EFD_NONBLOCK);
    if(f<0)return 239;
    errno=0;
    if(eventfd_read(f,&v)!=-1||errno!=EAGAIN||close(f))return 240;
    /* Dois aliases vivos com contador não zero: exit recolhe ambos. */
    f=eventfd(5,EFD_NONBLOCK);
    if(f<0||dup(f)<0)return 241;
    static const char msg[]="FURYA64: GLIBC EVENTFD CONTADOR POLL SEMAFORO DUP OK\n";
    return write(1,msg,sizeof msg-1)==(ssize_t)(sizeof msg-1)?0:241;
}
#endif
