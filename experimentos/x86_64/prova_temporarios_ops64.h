#ifndef FURYA_PROVA_TEMPORARIOS_OPS64_H
#define FURYA_PROVA_TEMPORARIOS_OPS64_H
#include <stdio.h>
/* Executa somente após a prova guest que ocupou os oito slots. */
static int provar_temporarios_ops(void){
    const char *orig="/tmp/rascunho.txt",*alvo="/temporarios/arquivo-a";
    int a=open(orig,O_RDWR),b=open(alvo,O_RDWR);
    if(a<0||b<0||write(a,"origem",6)!=6||write(b,"alvo",4)!=4)return 141;
    struct stat sa,sb,sn;char buf[8]={0};
    if(fstat(a,&sa)||fstat(b,&sb)||sa.st_ino==sb.st_ino)return 142;
    errno=0;
    if(syscall(SYS_renameat2,AT_FDCWD,orig,AT_FDCWD,alvo,1)!=-1||errno!=EEXIST)return 143;
    if(rename(orig,alvo)||stat(alvo,&sn)||sn.st_ino!=sa.st_ino||sn.st_size!=6)return 144;
    errno=0;
    if(open(orig,O_RDONLY)!=-1||errno!=ENOENT)return 145;
    if(fstat(b,&sn)||sn.st_ino!=sb.st_ino||sn.st_nlink!=0||pread(b,buf,4,0)!=4||memcmp(buf,"alvo",4))return 146;
    if(ftruncate(b,2)||fstat(b,&sn)||sn.st_size!=2||stat(alvo,&sn)||sn.st_size!=6)return 165;
    int r=open(alvo,O_RDONLY);
    if(r<0||read(r,buf,6)!=6||memcmp(buf,"origem",6)||close(r))return 147;
    errno=0;
    if(open("/tmp/reuso",O_CREAT|O_EXCL|O_RDWR,0600)!=-1||errno!=ENOSPC)return 148;
    if(close(b))return 149;
    r=open("/tmp/reuso",O_CREAT|O_EXCL|O_RDWR,0600);
    if(r<0||fstat(r,&sn)||sn.st_size||read(r,buf,1)||close(r))return 150;
    if(unlink(alvo)||fstat(a,&sn)||sn.st_nlink!=0||sn.st_ino!=sa.st_ino||
       pread(a,buf,6,0)!=6||memcmp(buf,"origem",6))return 151;
    if(write(a,"!",1)!=1||pread(a,buf,7,0)!=7||memcmp(buf,"origem!",7))return 166;
    errno=0;
    if(open(alvo,O_CREAT|O_EXCL|O_RDWR,0600)!=-1||errno!=ENOSPC)return 152;
    if(close(a))return 153;
    a=open(alvo,O_CREAT|O_EXCL|O_RDWR,0600);
    if(a<0||write(a,"abcdef",6)!=6||ftruncate(a,2)||ftruncate(a,5)||
       fstat(a,&sn)||sn.st_size!=5||lseek(a,0,SEEK_CUR)!=6||
       pread(a,buf,5,0)!=5||memcmp(buf,"ab\0\0\0",5))return 154;
    errno=0;
    if(ftruncate(a,4097)!=-1||errno!=EFBIG)return 155;
    errno=0;
    if(ftruncate(a,-1)!=-1||errno!=EINVAL)return 156;
    r=open(alvo,O_RDONLY);
    if(r<0)return 157;
    errno=0;
    if(ftruncate(r,1)!=-1||errno!=EBADF||close(r)||truncate(alvo,1)||fstat(a,&sn)||sn.st_size!=1||close(a))return 158;
    int d=open("/tmp",O_RDONLY|O_DIRECTORY);
    if(d<0||renameat(d,"arquivo-b",d,"renomeado")||unlinkat(d,"renomeado",0))return 159;
    errno=0;
    if(syscall(SYS_renameat,d,"arquivo-c",d,(void*)0x1000)!=-1||errno!=EFAULT)return 160;
    r=openat(d,"arquivo-c",O_RDONLY);
    if(r<0||close(r)||close(d))return 161;
    errno=0;
    if(rename("/tmp/arquivo-c","/sistema/fora")!=-1||errno!=EROFS)return 162;
    errno=0;
    if(unlink("/sistema/bibliotecas/libfurya-demo.so")!=-1||errno!=EROFS)return 163;
    static const char msg[]="FURYA64: GLIBC TEMPORARIOS RENAME UNLINK TRUNCATE FD VIVO OK\n";
    return write(1,msg,sizeof msg-1)==(ssize_t)(sizeof msg-1)?0:164;
}
#endif
