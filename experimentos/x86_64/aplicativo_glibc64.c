#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
/* Prova genuína da ABI Linux e do alocador dinâmico da libc local. */
#include <errno.h>
#include <malloc.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "prova_temporarios64.h"
#include "prova_temporarios_ops64.h"
#include "prova_vetores64.h"
#include "prova_dup64.h"
#include "prova_eventfd64.h"
#include "prova_epoll64.h"
#include "prova_timerfd64.h"
#include "prova_espera64.h"
#include "prova_socketpair64.h"
#ifdef NET64_COM_LIBC
#include "prova_udp64.h"
#endif
#include <sys/utsname.h>
#include <stdio.h>
#include <sys/time.h>
#include <time.h>
#include <sched.h>
#include <sys/resource.h>
#include <fcntl.h>
#include <sys/stat.h>
#ifdef BRFS_COM_LIBC
#include <fcntl.h>
#include <dirent.h>
#include <sys/stat.h>
#endif

static int provar_tempo_cpu(void){
    struct timespec res={0},a={0},b={0};
    if(syscall(SYS_clock_getres,CLOCK_MONOTONIC,&res)||res.tv_sec||res.tv_nsec!=10000000||
       syscall(SYS_clock_getres,CLOCK_REALTIME,NULL))return 200;
    errno=0;if(syscall(SYS_clock_getres,99,&res)!=-1||errno!=EINVAL)return 201;
    errno=0;if(syscall(SYS_clock_getres,CLOCK_REALTIME,0x100000)!=-1||errno!=EFAULT)return 202;
    struct timeval tv={0};struct timezone tz={-1,-1};
    if(syscall(SYS_clock_gettime,CLOCK_REALTIME,&a)||syscall(SYS_gettimeofday,&tv,&tz)||
       syscall(SYS_clock_gettime,CLOCK_REALTIME,&b)||tz.tz_minuteswest||tz.tz_dsttime||
       tv.tv_sec<a.tv_sec||tv.tv_sec>b.tv_sec||tv.tv_usec<0||tv.tv_usec>=1000000||tv.tv_usec%10000||
       (tv.tv_sec==a.tv_sec&&tv.tv_usec*1000<a.tv_nsec)||(tv.tv_sec==b.tv_sec&&tv.tv_usec*1000>b.tv_nsec))return 203;
    tv.tv_sec=-7;errno=0;if(syscall(SYS_gettimeofday,&tv,0x100000)!=-1||errno!=EFAULT||tv.tv_sec!=-7)return 204;
    time_t sec=0;long t=syscall(SYS_time,&sec);
    if(t!=sec||t<b.tv_sec||syscall(SYS_time,NULL)<t)return 205;
    errno=0;if(syscall(SYS_time,0x100000)!=-1||errno!=EFAULT)return 206;
    unsigned long mask[2]={0,0x12345678};
    if(syscall(SYS_sched_getaffinity,0,sizeof mask,mask)!=8||mask[0]!=1||mask[1]!=0x12345678)return 207;
    cpu_set_t cs;memset(&cs,0xff,sizeof cs);
    if(sched_getaffinity(0,sizeof cs,&cs)||CPU_COUNT(&cs)!=1||!CPU_ISSET(0,&cs))return 208;
    errno=0;if(syscall(SYS_sched_getaffinity,0,4,mask)!=-1||errno!=EINVAL)return 209;
    errno=0;if(syscall(SYS_sched_getaffinity,2147483647,8,mask)!=-1||errno!=ESRCH)return 210;
    errno=0;if(syscall(SYS_sched_getaffinity,0,8,0x100000)!=-1||errno!=EFAULT)return 211;
    unsigned cpu=99,node=99;
    if(syscall(SYS_getcpu,&cpu,&node,NULL)||cpu||node||syscall(SYS_getcpu,NULL,NULL,NULL))return 212;
    cpu=99;errno=0;if(syscall(SYS_getcpu,&cpu,0x100000,NULL)!=-1||errno!=EFAULT||cpu!=99)return 213;
    static const char msg[]="FURYA64: GLIBC TEMPO PIT E CPU0 REAIS OK\n";
    return write(1,msg,sizeof msg-1)==sizeof msg-1?0:214;
}
static int provar_cwd(void){
    char buf[128],dados[32]={0};
    if(chdir("/usuarios/sessao/documentos")||!getcwd(buf,sizeof buf)||strcmp(buf,"/usuarios/sessao/documentos"))return 151;
    int fd=open("furya-fixture.txt",O_RDONLY);if(fd<0||read(fd,dados,5)!=5||memcmp(dados,"Furya",5))return 152;
    errno=0;if(fchdir(fd)!=-1||errno!=ENOTDIR||close(fd))return 153;
    errno=0;if(chdir("furya-fixture.txt")!=-1||errno!=ENOTDIR)return 154;
    memset(buf,0x5a,sizeof buf);errno=0;
    if(syscall(SYS_getcwd,buf,2)!=-1||errno!=ERANGE||buf[0]!=0x5a)return 155;
    int d=open("/lib64",O_RDONLY|O_DIRECTORY);
    if(d<0||fchdir(d)||close(d)||!getcwd(buf,sizeof buf)||strcmp(buf,"/sistema/bibliotecas"))return 156;
    if(chdir("/tmp")||!getcwd(buf,sizeof buf)||strcmp(buf,"/temporarios"))return 157;
    int f=open("cwd.txt",O_CREAT|O_RDWR,0600);
    if(f<0||write(f,"cwd",3)!=3||rename("cwd.txt","cwd2.txt")||unlink("cwd2.txt")||close(f))return 158;
    errno=0;if(chdir("/nao-existe")!=-1||errno!=ENOENT||!getcwd(buf,sizeof buf)||strcmp(buf,"/temporarios"))return 159;
    if(chdir("..")||!getcwd(buf,sizeof buf)||strcmp(buf,"/"))return 160;
    errno=0;if(chdir("..")!=-1||errno!=EACCES)return 161;
    errno=0;if(fchdir(255)!=-1||errno!=EBADF)return 162;
    static const char msg[]="FURYA64: GLIBC CHDIR FCHDIR GETCWD CANONICO OK\n";
    return write(1,msg,sizeof msg-1)==sizeof msg-1?0:163;
}
static int provar_statx(void){
    char cwd[16]={0};if(!getcwd(cwd,sizeof cwd)||strcmp(cwd,"/"))return 184;
    errno=0;if(syscall(SYS_getcwd,cwd,1)!=-1||errno!=ERANGE)return 185;
    errno=0;if(syscall(SYS_getcwd,0x100000,16)!=-1||errno!=EFAULT)return 186;
    struct statx sx;struct stat st;
    if(statx(AT_FDCWD,"/usuarios/sessao/documentos/furya-fixture.txt",0,STATX_ALL,&sx)||
       stat("/usuarios/sessao/documentos/furya-fixture.txt",&st)||
       sx.stx_mask!=0x71f||sx.stx_ino!=st.st_ino||sx.stx_mode!=st.st_mode||
       sx.stx_size!=(uint64_t)st.st_size||sx.stx_blocks!=(uint64_t)st.st_blocks||sx.stx_blksize!=4096)return 187;
    if(statx(AT_FDCWD,"/",0,STATX_BASIC_STATS,&sx)||!S_ISDIR(sx.stx_mode)||sx.stx_nlink!=2)return 188;
    int fd=open("/tmp/statx.txt",O_CREAT|O_RDWR,0600);if(fd<0||write(fd,"furya",5)!=5)return 189;
    if(statx(fd,"",AT_EMPTY_PATH,STATX_ALL,&sx)||sx.stx_size!=5||sx.stx_nlink!=1||
       unlink("/tmp/statx.txt")||statx(fd,"",AT_EMPTY_PATH,STATX_ALL,&sx)||sx.stx_nlink!=0)return 190;
    memset(&sx,0x5a,sizeof sx);errno=0;
    if(statx(AT_FDCWD,"/inexistente",0,STATX_BASIC_STATS,&sx)!=-1||errno!=ENOENT||sx.stx_mask!=0x5a5a5a5a)return 191;
    errno=0;if(syscall(SYS_statx,fd,"",AT_EMPTY_PATH,STATX_BASIC_STATS,0x100000)!=-1||errno!=EFAULT)return 192;
    errno=0;if(statx(fd,"",AT_EMPTY_PATH,0x80000000,&sx)!=-1||errno!=EINVAL||close(fd))return 193;
    static const char msg[]="FURYA64: GLIBC STATX GETCWD VFS REAL OK\n";
    return write(1,msg,sizeof msg-1)==sizeof msg-1?0:194;
}
static int zeros(const unsigned char *p,size_t n){
    for(size_t i=0;i<n;i++)if(p[i])return 0;
    return 1;
}
static int padrao(const unsigned char *p,size_t n,unsigned char valor){
    for(size_t i=0;i<n;i++)if(p[i]!=valor)return 0;
    return 1;
}
#ifdef BRFS_COM_LIBC
static int provar_volume(void){
    const char *raiz="/volumes/brfs";
    const char *arquivo="usuarios/sessao/documentos/relatorio-de-testes-do-kernel.txt";
    int d=open(raiz,O_RDONLY|O_DIRECTORY);
    if(d<0)return errno==ENOENT?0:93;
    int fd=openat(d,arquivo,O_RDONLY);
    if(fd<0)return 94;
    struct stat st;
    if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_size<1||st.st_size>=64)return 95;
    char buf[64]={0}, prefixo[5];
    if(pread(fd,prefixo,5,0)!=5||memcmp(prefixo,"FURYA",5)||lseek(fd,0,SEEK_CUR)!=0)return 96;
    if(read(fd,buf,sizeof buf)!=st.st_size||read(fd,prefixo,1)!=0)return 97;
    const char *tag=!strcmp(buf,"FURYA-BRFS3-ATUAL\n")?"ATUAL":
                    !strcmp(buf,"FURYA-BRFS3-ANTIGO\n")?"ANTIGO":NULL;
    if(!tag||close(fd))return 98;
    errno=0;
    if(openat(d,arquivo,O_WRONLY)!=-1||errno!=EROFS||close(d))return 101;
    DIR *dir=opendir("/volumes/brfs/usuarios/sessao/documentos");
    if(!dir)return 102;
    unsigned encontrados=0;
    struct dirent *ent;
    errno=0;
    while((ent=readdir(dir))!=NULL)
        if(!strcmp(ent->d_name,"relatorio-de-testes-do-kernel.txt")&&
           ent->d_type==DT_REG&&ent->d_ino==st.st_ino)++encontrados;
    if(errno||encontrados!=1||closedir(dir))return 103;
    char cwd[128];
    if(chdir("/volumes/brfs/usuarios/sessao/documentos")||!getcwd(cwd,sizeof cwd)||
       strcmp(cwd,"/volumes/brfs/usuarios/sessao/documentos"))return 164;
    int rel=open("relatorio-de-testes-do-kernel.txt",O_RDONLY);
    if(rel<0||read(rel,prefixo,5)!=5||memcmp(prefixo,"FURYA",5)||close(rel)||chdir("/"))return 165;

    if(write(1,"FURYA64: GLIBC BRFS VFS ",24)!=24||
       write(1,tag,strlen(tag))!=(ssize_t)strlen(tag)||
       write(1," OPEN FSTAT PREAD READ READDIR EROFS OK\n",sizeof(" OPEN FSTAT PREAD READ READDIR EROFS OK\n")-1)!=(ssize_t)(sizeof(" OPEN FSTAT PREAD READ READDIR EROFS OK\n")-1))return 99;
    return 0;
}
#endif
int main(int argc,char **argv){
    /* Evita tocar /tmp do host mesmo se alguém executar a prova sem --host. */
    if(argc==1){
        struct utsname u;
        errno=0;
        if(strcmp(argv[0],"aplicativo_glibc64.elf")||
           uname(&u)||strcmp(u.sysname,"FuryaOS")||strcmp(u.machine,"x86_64"))return 100;
        struct rlimit lim;
        if(getrlimit(RLIMIT_NOFILE,&lim)||lim.rlim_cur!=11||lim.rlim_max!=11||
           getrlimit(RLIMIT_CORE,&lim)||lim.rlim_cur||lim.rlim_max||
           getrlimit(RLIMIT_STACK,&lim)||!lim.rlim_cur||lim.rlim_cur!=lim.rlim_max)return 195;
        errno=0;if(syscall(SYS_getrlimit,RLIMIT_NOFILE,0x100000)!=-1||errno!=EFAULT)return 196;
        errno=0;if(syscall(SYS_uname,0x100000)!=-1||errno!=EFAULT)return 197;
        errno=0;if(setrlimit(RLIMIT_NOFILE,&lim)!=-1||errno!=EINVAL)return 198;
        static const char ident[]="FURYA64: GLIBC UNAME IDENTIDADE FURYA E RLIMIT REAL OK\n";
        if(write(1,ident,sizeof ident-1)!=sizeof ident-1)return 199;
        int r=provar_statx();if(r)return r;r=provar_tempo_cpu();if(r)return r;r=provar_cwd();if(r)return r;
    }
#ifndef BRFS_COM_LIBC
    (void)argc;(void)argv;
#else
    /* No host só o alocador é testado; nunca abrir o namespace do host. */
    if(argc==1){int r=provar_volume();if(r)return r;}
    else if(argc!=2||strcmp(argv[1],"--host"))return 100;
#endif
    /* Sem forçar implementações: APIs públicas da glibc para manter o
       heap expandido durante a prova e obter mmap acima do limiar. */
    if(!mallopt(M_MMAP_THRESHOLD,128*1024)||!mallopt(M_TOP_PAD,0)||
       !mallopt(M_TRIM_THRESHOLD,-1))return 82;
    uintptr_t inicio=(uintptr_t)sbrk(0);
    if(inicio==(uintptr_t)-1)return 83;
    unsigned char *pequeno=malloc(4096),*zero=calloc(4096,4),*medio=malloc(96*1024);
    if(!pequeno||!zero||!medio||!zeros(zero,16384))return 84;
    memset(pequeno,0x5a,4096);memset(medio,0x37,96*1024);
    unsigned char *crescido=realloc(pequeno,70*1024);
    if(!crescido||!padrao(crescido,4096,0x5a))return 85;
    memset(crescido+4096,0xa6,70*1024-4096);
    uintptr_t fim=(uintptr_t)sbrk(0);
    if(fim<=inicio||fim-inicio<32768||(uintptr_t)medio>=fim||
       (uintptr_t)crescido>=fim)return 86;
    unsigned char *grande=calloc(1024,400);
    if(!grande||!zeros(grande,400*1024))return 87;
    if((uintptr_t)grande>=inicio&&(uintptr_t)grande<fim)return 88;
    memset(grande,0xcf,400*1024);
    if(!padrao(grande,400*1024,0xcf)||!padrao(medio,96*1024,0x37)||
       !padrao(crescido+4096,70*1024-4096,0xa6)||!zeros(zero,16384))return 89;
    free(grande);free(crescido);free(medio);free(zero);
    unsigned char *reuso=malloc(32768);
    if(!reuso)return 90;
    memset(reuso,0xdb,32768);
    if(!padrao(reuso,32768,0xdb))return 91;
    free(reuso);
    /* Overflow de calloc deve falhar sem alocar, via errno TLS genuíno. */
    volatile size_t enorme=SIZE_MAX;
    errno=0;
    void *invalido=calloc(enorme,2);
    if(invalido||errno!=ENOMEM){free(invalido);return 92;}
    if(argc==1){int t=provar_temporarios();if(t)return t;t=provar_temporarios_ops();if(t)return t;t=provar_vetores();if(t)return t;t=provar_dup();if(t)return t;t=provar_epoll();if(t)return t;t=provar_timerfd();if(t)return t;t=provar_espera();if(t)return t;t=provar_eventfd();if(t)return t;t=provar_socketpair();if(t)return t;
#ifdef NET64_COM_LIBC
    t=provar_udp_rede();if(t)return t;
#ifdef TCP64_COM_LIBC
    t=provar_tcp_rede();if(t)return t;
#ifdef DNS64_COM_LIBC
    t=provar_dns_rede();if(t)return t;
#endif
#endif
#endif
    }
    const char *mensagem="FURYA64: APLICATIVO LINUX GLIBC WRITE STRLEN OK\n"
                         "FURYA64: GLIBC MALLOC CALLOC REALLOC FREE HEAP MMAP OK\n";
    size_t n=strlen(mensagem);
    if(getpid()<=0||write(STDOUT_FILENO,mensagem,n)!=(ssize_t)n)return 81;
    return 0;
}
