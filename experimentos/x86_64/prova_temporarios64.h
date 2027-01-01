#ifndef FURYA_PROVA_TEMPORARIOS64_H
#define FURYA_PROVA_TEMPORARIOS64_H
#include <fcntl.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
/* Só chamada dentro da VM Furya, nunca no modo --host. */
static int provar_temporarios(void){
    const char *caminho="/tmp/rascunho.txt";
    const char *nativo="/temporarios/rascunho.txt";
    int fd=open(caminho,O_CREAT|O_EXCL|O_RDWR|O_CLOEXEC,0600);
    if(fd<0)return 111;
    if(fcntl(fd,F_GETFD)!=FD_CLOEXEC||(fcntl(fd,F_GETFL)&O_ACCMODE)!=O_RDWR)return 112;
    if(write(fd,"abc",3)!=3||lseek(fd,5,SEEK_SET)!=5||write(fd,"Z",1)!=1)return 113;
    char buf[8]={0};
    if(pread(fd,buf,6,0)!=6||memcmp(buf,"abc\0\0Z",6)||lseek(fd,0,SEEK_CUR)!=6)return 114;
    struct stat st,outra;
    if(fstat(fd,&st)||stat(nativo,&outra)||st.st_ino!=outra.st_ino||
       st.st_size!=6||(st.st_mode&0777)!=0600)return 115;
    errno=0;
    if(syscall(SYS_write,fd,(void*)0x1000,1)!=-1||errno!=EFAULT||lseek(fd,0,SEEK_CUR)!=6)return 116;
    int ro=(int)syscall(SYS_open,nativo,O_RDONLY,0);
    if(ro<0||read(ro,buf,6)!=6||memcmp(buf,"abc\0\0Z",6))return 117;
    char *privado=mmap(NULL,4096,PROT_READ|PROT_WRITE,MAP_PRIVATE,ro,0);
    if(privado==MAP_FAILED||memcmp(privado,"abc\0\0Z",6)||privado[6])return 137;
    privado[0]='x';
    if(pread(ro,buf,6,0)!=6||memcmp(buf,"abc\0\0Z",6)||munmap(privado,4096))return 138;
    errno=0;
    if(write(ro,"x",1)!=-1||errno!=EBADF||close(ro))return 118;
    int wo=open(nativo,O_WRONLY|O_APPEND);
    if(wo<0||lseek(wo,0,SEEK_SET)!=0||write(wo,"!",1)!=1)return 119;
    errno=0;
    if(read(wo,buf,1)!=-1||errno!=EBADF)return 120;
    errno=0;
    if(pread(wo,buf,1,0)!=-1||errno!=EBADF)return 139;
    errno=0;
    if(mmap(NULL,4096,PROT_READ,MAP_PRIVATE,wo,0)!=MAP_FAILED||errno!=EACCES||close(wo))return 140;
    if(pread(fd,buf,7,0)!=7||memcmp(buf,"abc\0\0Z!",7))return 121;
    errno=0;
    if(open(caminho,O_CREAT|O_EXCL|O_RDWR,0600)!=-1||errno!=EEXIST)return 122;
    if(lseek(fd,4095,SEEK_SET)!=4095||write(fd,"xx",2)!=1)return 123;
    errno=0;
    if(write(fd,"x",1)!=-1||errno!=ENOSPC||fstat(fd,&st)||st.st_size!=4096)return 124;
    int tr=open(caminho,O_RDWR|O_TRUNC);
    if(tr<0||fstat(fd,&st)||st.st_size||lseek(fd,0,SEEK_CUR)!=4096||close(tr)||close(fd))return 125;
    DIR *dir=opendir("/temporarios");
    if(!dir)return 126;
    unsigned achou=0;struct dirent *ent;errno=0;
    while((ent=readdir(dir))!=NULL)if(!strcmp(ent->d_name,"rascunho.txt")&&ent->d_type==DT_REG)++achou;
    if(errno||achou!=1||closedir(dir)||access(nativo,R_OK|W_OK))return 127;
    int abertos[8];
    for(unsigned i=0;i<8;++i){abertos[i]=open(caminho,O_RDONLY);if(abertos[i]<0)return 128;}
    errno=0;
    if(open("/tmp/sem-descritor",O_CREAT|O_RDWR,0600)!=-1||errno!=EMFILE)return 129;
    for(unsigned i=0;i<8;++i)if(close(abertos[i]))return 130;
    errno=0;
    if(open("/tmp/sem-descritor",O_RDONLY)!=-1||errno!=ENOENT)return 131;
    int d=open("/tmp",O_RDONLY|O_DIRECTORY);
    if(d<0||fstat(d,&st)||(st.st_mode&0777)!=0700||access("/tmp",W_OK|X_OK))return 132;
    char nome[]="arquivo-a";
    for(unsigned i=0;i<7;++i){nome[8]=(char)('a'+i);int f=openat(d,nome,O_CREAT|O_EXCL|O_RDWR,0600);if(f<0||close(f))return 133;}
    errno=0;
    if(openat(d,"excesso",O_CREAT|O_RDWR,0600)!=-1||errno!=ENOSPC||close(d))return 134;
    errno=0;
    if(open("/sistema/sem-escrita",O_CREAT|O_RDWR,0600)!=-1||errno!=EROFS)return 135;
    static const char msg[]="FURYA64: GLIBC TEMPORARIOS RAM CRIAR ESCREVER LER LIMITES OK\n";
    return write(1,msg,sizeof msg-1)==(ssize_t)(sizeof msg-1)?0:136;
}
#endif
