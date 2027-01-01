#ifndef FURYA_PROVA_VETORES64_H
#define FURYA_PROVA_VETORES64_H
#include <sys/uio.h>
/* Executa somente na VM, depois da prova de ciclo de vida. */
static int provar_vetores(void){
    int f=open("/tmp/reuso",O_RDWR|O_TRUNC);
    if(f<0)return 170;
    struct iovec origem[2]={{"abc",3},{"def",3}};
    if(writev(f,origem,2)!=6||lseek(f,0,SEEK_CUR)!=6)return 171;
    char buf[8]={0};
    if(pwrite(f,"XY",2,2)!=2||lseek(f,0,SEEK_CUR)!=6||
       pread(f,buf,6,0)!=6||memcmp(buf,"abXYef",6))return 172;
    char a[2]={0},b[4]={0};
    struct iovec destino[2]={{a,2},{b,4}};
    if(lseek(f,0,SEEK_SET)!=0||readv(f,destino,2)!=6||
       memcmp(a,"ab",2)||memcmp(b,"XYef",4)||lseek(f,0,SEEK_CUR)!=6)return 173;
    /* Primeiro buffer sobrescreve parte do próprio segundo iovec:
       a segunda leitura ainda usa a cópia supervisor validada. */
    struct iovec alias[2]={{&alias[1],2},{a,2}};
    if(lseek(f,0,SEEK_SET)!=0||readv(f,alias,2)!=4||memcmp(a,"XY",2))return 174;
    if(lseek(f,0,SEEK_END)!=6)return 175;
    struct iovec ruim[2]={{a,2},{(void*)0x1000,2}};
    errno=0;
    if(syscall(SYS_writev,f,ruim,2)!=-1||errno!=EFAULT||
       lseek(f,0,SEEK_CUR)!=6||pread(f,buf,6,0)!=6||memcmp(buf,"abXYef",6))return 176;
    a[0]='q';a[1]='q';
    if(lseek(f,0,SEEK_SET)!=0)return 177;
    errno=0;
    if(syscall(SYS_readv,f,ruim,2)!=-1||errno!=EFAULT||memcmp(a,"qq",2)||lseek(f,0,SEEK_CUR)!=0)return 178;
    errno=0;
    if(pwrite(f,"x",1,-1)!=-1||errno!=EINVAL||lseek(f,0,SEEK_CUR)!=0)return 179;
    int ap=open("/tmp/reuso",O_WRONLY|O_APPEND);
    if(ap<0||lseek(ap,0,SEEK_CUR)!=0||pwrite(ap,"!",1,0)!=1||
       lseek(ap,0,SEEK_CUR)!=0||close(ap)||pread(f,buf,7,0)!=7||memcmp(buf,"abXYef!",7))return 180;
    struct iovec fim[2]={{"X",1},{"Y",1}};
    if(lseek(f,4095,SEEK_SET)!=4095||writev(f,fim,2)!=1||pread(f,buf,1,4095)!=1||buf[0]!='X')return 181;
    errno=0;
    if(writev(f,fim,2)!=-1||errno!=ENOSPC||syscall(SYS_writev,f,NULL,0)||close(f))return 182;
    int ro=open("/furya-fixture.txt",O_RDONLY);
    char c[5],d[3];struct iovec fixture[2]={{c,5},{d,3}};
    if(ro<0||readv(ro,fixture,2)!=8||memcmp(c,"Furya",5)||memcmp(d," OS",3))return 183;
    errno=0;
    if(writev(ro,origem,2)!=-1||errno!=EBADF)return 184;
    errno=0;
    if(syscall(SYS_readv,ro,fixture,17)!=-1||errno!=EINVAL||close(ro))return 185;
    static const char msg[]="FURYA64: GLIBC PWRITE READV WRITEV VALIDACAO E POSICAO OK\n";
    return write(1,msg,sizeof msg-1)==(ssize_t)(sizeof msg-1)?0:186;
}
#endif
