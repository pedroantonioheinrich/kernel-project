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
#ifdef BRFS_COM_LIBC
#include <fcntl.h>
#include <dirent.h>
#include <sys/stat.h>
#endif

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
           syscall(SYS_uname,&u)!=-1||errno!=ENOSYS)return 100;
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
