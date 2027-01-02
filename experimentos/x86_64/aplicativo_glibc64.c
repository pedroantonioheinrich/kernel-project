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
#include <sys/ioctl.h>
#include "prova_socketpair64.h"
#ifdef NET64_COM_LIBC
#include "prova_udp64.h"
#endif
#include <sys/utsname.h>
#include <sys/sysinfo.h>
#include <sys/auxv.h>
#include <sys/mman.h>
#include <sys/vfs.h>
#include <sys/statvfs.h>
#include <sys/ioctl.h>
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
    struct timespec raw,coarse,boot,wall;
    if(syscall(SYS_clock_gettime,CLOCK_MONOTONIC,&a)||
       syscall(SYS_clock_gettime,CLOCK_MONOTONIC_RAW,&raw)||
       syscall(SYS_clock_gettime,CLOCK_MONOTONIC_COARSE,&coarse)||
       syscall(SYS_clock_gettime,CLOCK_BOOTTIME,&boot)||
       syscall(SYS_clock_gettime,CLOCK_MONOTONIC,&b))return 229;
    int64_t ans=(int64_t)a.tv_sec*1000000000+a.tv_nsec,bns=(int64_t)b.tv_sec*1000000000+b.tv_nsec;
    int64_t rns=(int64_t)raw.tv_sec*1000000000+raw.tv_nsec,cns=(int64_t)coarse.tv_sec*1000000000+coarse.tv_nsec;
    if(rns<ans||rns>bns||cns<rns||cns>bns||(int64_t)boot.tv_sec*1000000000+boot.tv_nsec<cns)return 230;
    if(syscall(SYS_clock_getres,CLOCK_BOOTTIME,&res)||res.tv_sec||res.tv_nsec!=10000000||
       syscall(SYS_clock_getres,CLOCK_MONOTONIC_RAW,&res)||res.tv_sec||res.tv_nsec!=10000000||
       syscall(SYS_clock_getres,CLOCK_MONOTONIC_COARSE,&res)||res.tv_nsec!=10000000||
       syscall(SYS_clock_getres,CLOCK_REALTIME_COARSE,&res)||res.tv_nsec!=10000000)return 231;
    if(syscall(SYS_clock_gettime,CLOCK_REALTIME,&a)||
       syscall(SYS_clock_gettime,CLOCK_REALTIME_COARSE,&wall)||
       syscall(SYS_clock_gettime,CLOCK_REALTIME,&b)||
       wall.tv_sec<a.tv_sec||wall.tv_sec>b.tv_sec||
       (wall.tv_sec==a.tv_sec&&wall.tv_nsec<a.tv_nsec)||(wall.tv_sec==b.tv_sec&&wall.tv_nsec>b.tv_nsec))return 232;
    static const char clocks[]="FURYA64: GLIBC CLOCK RAW COARSE BOOTTIME PIT OK\n";
    if(write(1,clocks,sizeof clocks-1)!=sizeof clocks-1)return 233;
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
static int provar_access_at(void){
    struct stat a,b;
    if(fstatat(AT_FDCWD,"", &a,AT_EMPTY_PATH)||stat(".",&b)||a.st_ino!=b.st_ino||a.st_mode!=b.st_mode)return 234;
    if(syscall(269,255,"/usuarios/sessao/documentos/furya-fixture.txt",R_OK)||
       syscall(439,AT_FDCWD,"/tmp",W_OK|X_OK,AT_EACCESS|AT_SYMLINK_NOFOLLOW))return 235;
    errno=0;if(syscall(439,AT_FDCWD,"/usuarios/sessao/documentos/furya-fixture.txt",W_OK,0)!=-1||errno!=EACCES)return 236;
    int dir=open("/usuarios/sessao/documentos",O_DIRECTORY|O_RDONLY);
    if(dir<0||syscall(269,dir,"furya-fixture.txt",R_OK)||syscall(439,dir,"",X_OK,AT_EMPTY_PATH))return 237;
    int fd=openat(dir,"furya-fixture.txt",O_RDONLY);if(fd<0||syscall(439,fd,"",R_OK,AT_EMPTY_PATH))return 238;
    errno=0;if(syscall(439,fd,"",X_OK,AT_EMPTY_PATH)!=-1||errno!=EACCES)return 239;
    errno=0;if(syscall(439,fd,"furya-fixture.txt",F_OK,0)!=-1||errno!=ENOTDIR)return 240;
    errno=0;if(syscall(439,255,"",F_OK,AT_EMPTY_PATH)!=-1||errno!=EBADF)return 241;
    errno=0;if(syscall(439,dir,"",F_OK,0)!=-1||errno!=ENOENT)return 242;
    errno=0;if(syscall(439,dir,0x100000,F_OK,0)!=-1||errno!=EFAULT)return 243;
    errno=0;if(syscall(439,dir,".",8,0)!=-1||errno!=EINVAL)return 244;
    errno=0;if(syscall(439,dir,".",F_OK,0x8000)!=-1||errno!=EINVAL)return 245;
    if(close(dir)||close(fd)||chdir("/tmp")||syscall(439,AT_FDCWD,"",W_OK,AT_EMPTY_PATH)||
       fstatat(AT_FDCWD,"",&a,AT_EMPTY_PATH)||stat(".",&b)||a.st_ino!=b.st_ino||chdir("/"))return 246;
    static const char msg[]="FURYA64: GLIBC FACCESSAT2 CWD EMPTY PATH OK\n";
    return write(1,msg,sizeof msg-1)==sizeof msg-1?0:247;
}
static int provar_residencia(void){
    unsigned char *mem=mmap(NULL,8192,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    if(mem==MAP_FAILED)return 248;
    memset(mem,0x5a,8192);unsigned char v[3]={0x55,0x55,0x55};
    if(mincore(mem,4097,v)||v[0]!=1||v[1]!=1||v[2]!=0x55)return 249;
    if(mprotect(mem+4096,4096,PROT_NONE)||mincore(mem,8192,v)||v[1]!=1)return 250;
    if(madvise(mem,4096,MADV_NORMAL)||madvise(mem,4096,MADV_RANDOM)||
       madvise(mem,4096,MADV_SEQUENTIAL)||madvise(mem,4096,MADV_WILLNEED)||mem[0]!=0x5a)return 251;
    if(madvise(mem+4096,4096,MADV_DONTNEED)||mprotect(mem+4096,4096,PROT_READ|PROT_WRITE))return 252;
    for(unsigned i=4096;i<8192;i++)if(mem[i])return 253;
    if(mem[4095]!=0x5a)return 254;
    int fd=open("/usuarios/sessao/documentos/furya-fixture.txt",O_RDONLY);
    if(fd<0||mmap(mem+4096,4096,PROT_READ,MAP_FIXED|MAP_PRIVATE,fd,0)!=mem+4096||close(fd))return 148;
    errno=0;if(madvise(mem,8192,MADV_DONTNEED)!=-1||errno!=EINVAL||mem[0]!=0x5a||memcmp(mem+4096,"Furya",5))return 149;
    if(madvise(mem,1,MADV_DONTNEED)||mem[0]||mem[4095]||memcmp(mem+4096,"Furya",5))return 150;
    errno=0;if(mincore(mem+1,1,v)!=-1||errno!=EINVAL)return 166;
    errno=0;if(syscall(27,mem,8192,0x100000)!=-1||errno!=EFAULT)return 167;
    errno=0;if(madvise(mem,4096,99)!=-1||errno!=EINVAL)return 168;
    if(munmap(mem+4096,4096))return 169;
    v[0]=v[1]=0x55;errno=0;
    if(mincore(mem,8192,v)!=-1||errno!=ENOMEM||v[0]!=0x55||v[1]!=0x55)return 170;
    if(munmap(mem,4096))return 171;
    static const char msg[]="FURYA64: GLIBC MINCORE MADVISE ANONIMO OK\n";
    return write(1,msg,sizeof msg-1)==sizeof msg-1?0:172;
}
static int provar_ioctl(void){
    int fd=open("/usuarios/sessao/documentos/furya-fixture.txt",O_RDONLY);struct stat st;
    int n=-1,sim=1,nao=0;
    if(fd<0||fstat(fd,&st)||ioctl(fd,FIONREAD,&n)||n!=st.st_size)return 173;
    if(lseek(fd,3,SEEK_SET)!=3||ioctl(fd,FIONREAD,&n)||n!=st.st_size-3)return 174;
    int alias=dup(fd);if(alias<0||ioctl(fd,FIONBIO,&sim)||!(fcntl(alias,F_GETFL)&O_NONBLOCK))return 175;
    if(ioctl(alias,FIONBIO,&nao)||(fcntl(fd,F_GETFL)&O_NONBLOCK))return 176;
    n=99;errno=0;if(syscall(16,fd,FIONREAD,0x100000)!=-1||errno!=EFAULT||n!=99)return 177;
    errno=0;if(ioctl(fd,0x12345678,&n)!=-1||errno!=ENOTTY||n!=99)return 178;
    errno=0;if(ioctl(255,FIONREAD,&n)!=-1||errno!=EBADF||n!=99)return 179;
    if(close(alias)||close(fd))return 180;
    int pp[2];if(pipe2(pp,O_NONBLOCK)||write(pp[1],"abc",3)!=3||ioctl(pp[0],FIONREAD,&n)||n!=3)return 181;
    if(ioctl(pp[1],FIONREAD,&n)||n!=3||ioctl(pp[0],FIONBIO,&sim))return 182;
    errno=0;if(ioctl(pp[0],FIONBIO,&nao)!=-1||errno!=ENOSYS||!(fcntl(pp[0],F_GETFL)&O_NONBLOCK))return 183;
    char c;if(read(pp[0],&c,1)!=1||c!='a'||ioctl(pp[0],FIONREAD,&n)||n!=2||close(pp[0])||close(pp[1]))return 184;
    static const char msg[]="FURYA64: GLIBC IOCTL FIONREAD FIONBIO FD REAL OK\n";
    return write(1,msg,sizeof msg-1)==sizeof msg-1?0:185;
}
static int provar_statfs(void){
    _Static_assert(sizeof(struct statfs)==120,"ABI Linux statfs");
    struct statfs s,t;memset(&s,0x55,sizeof s);
    if(statfs("/",&s)||s.f_type!=0x46555259L||s.f_bsize!=4096||s.f_frsize!=4096||
       s.f_blocks||s.f_bfree||s.f_bavail||s.f_ffree||!(s.f_flags&1)||s.f_files<15)return 186;
    if(statfs("/tmp",&s)||s.f_type!=0x4652544dL||s.f_blocks!=8||s.f_bfree!=8||s.f_bavail!=8||s.f_files!=8||s.f_ffree!=8||s.f_namelen!=63||s.f_flags&1)return 187;
    int fd=open("/tmp/statfs.txt",O_CREAT|O_RDWR,0600);if(fd<0)return 188;
    if(fstatfs(fd,&t)||t.f_type!=s.f_type||t.f_bfree!=7||t.f_ffree!=7||
       write(fd,"x",1)!=1||unlink("/tmp/statfs.txt")||fstatfs(fd,&t)||t.f_bfree!=7)return 189;
    if(close(fd)||statfs("/temporarios",&t)||t.f_bfree!=8)return 190;
    memset(&s,0x55,sizeof s);errno=0;
    if(statfs("/ausente",&s)!=-1||errno!=ENOENT||s.f_type!=0x5555555555555555L)return 191;
    errno=0;if(syscall(137,"/",0x100000)!=-1||errno!=EFAULT)return 192;
    errno=0;if(fstatfs(255,&s)!=-1||errno!=EBADF||s.f_type!=0x5555555555555555L)return 193;
    static const char msg[]="FURYA64: GLIBC STATFS VFS QUOTA TEMPORARIA REAL OK\n";
    return write(1,msg,sizeof msg-1)==sizeof msg-1?0:194;
}
static int provar_identidade(void){
    uid_t ur=55,ue=56,us=57;gid_t gr=65,ge=66,gs=67,lista=0x11223344;
    if(getresuid(&ur,&ue,&us)||getresgid(&gr,&ge,&gs)||
       ur!=1000||ue!=1000||us!=1000||gr!=1000||ge!=1000||gs!=1000||
       getuid()!=ur||geteuid()!=ue||getgid()!=gr||getegid()!=ge||
       getauxval(AT_UID)!=ur||getauxval(AT_EUID)!=ue||getauxval(AT_GID)!=gr||getauxval(AT_EGID)!=ge)return 211;
    if(getgroups(0,NULL)||getgroups(1,&lista)||lista!=0x11223344)return 212;
    errno=0;if(syscall(SYS_getgroups,-1,&lista)!=-1||errno!=EINVAL||lista!=0x11223344)return 213;
    if(syscall(SYS_getgroups,1,0x100000))return 214;
    ur=55;ue=56;us=57;
    errno=0;if(syscall(SYS_getresuid,0x100000,&ue,&us)!=-1||errno!=EFAULT||ue!=56||us!=57)return 215;
    errno=0;if(syscall(SYS_getresuid,&ur,0x100000,&us)!=-1||errno!=EFAULT||ur!=55||us!=57)return 216;
    errno=0;if(syscall(SYS_getresuid,&ur,&ue,0x100000)!=-1||errno!=EFAULT||ur!=55||ue!=56)return 217;
    gr=65;ge=66;gs=67;
    errno=0;if(syscall(SYS_getresgid,&gr,&ge,0x100000)!=-1||errno!=EFAULT||gr!=65||ge!=66)return 218;
    if(getresuid(&ur,&ur,&ur)||ur!=1000||getresgid(&gs,&gs,&gs)||gs!=1000)return 219;
    static const char msg[]="FURYA64: GLIBC UID GID GRUPOS VIRTUAIS OK\n";
    return write(1,msg,sizeof msg-1)==sizeof msg-1?0:220;
}
static int provar_stat_legado(void){
    static const char caminho[]="/usuarios/sessao/documentos/furya-fixture.txt";
    struct stat a,b,c;struct statx x;
    if(syscall(SYS_stat,caminho,&a)||syscall(SYS_lstat,caminho,&b)||stat(caminho,&c)||
       a.st_ino!=b.st_ino||a.st_ino!=c.st_ino||a.st_size!=b.st_size||
       a.st_mode!=b.st_mode||a.st_uid||a.st_gid||!S_ISREG(a.st_mode))return 110;
    if(chdir("/usuarios/sessao/documentos")||syscall(SYS_stat,"furya-fixture.txt",&b)||
       b.st_ino!=a.st_ino||chdir("/"))return 111;
    memset(&b,0x5a,sizeof b);c=b;
    errno=0;if(syscall(SYS_lstat,"/nao-existe",&b)!=-1||errno!=ENOENT||memcmp(&b,&c,sizeof b))return 112;
    errno=0;if(syscall(SYS_stat,0x100000,&b)!=-1||errno!=EFAULT||memcmp(&b,&c,sizeof b))return 113;
    unsigned char *m=mmap(NULL,8192,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    if(m==MAP_FAILED||mprotect(m+4096,4096,PROT_NONE))return 114;
    memset(m+4096-32,0xa5,32);
    errno=0;if(syscall(SYS_stat,caminho,m+4096-32)!=-1||errno!=EFAULT)return 115;
    for(int i=32;i>0;i--)if(m[4096-i]!=0xa5)return 116;
    if(munmap(m,8192))return 117;
    if(syscall(SYS_stat,"/tmp",&a)||!S_ISDIR(a.st_mode)||a.st_uid!=getuid()||a.st_gid!=getgid())return 118;
    int fd=open("/tmp/stat-legado",O_RDWR|O_CREAT|O_EXCL,0600);
    if(fd<0||write(fd,"abc",3)!=3||syscall(SYS_lstat,"/tmp/stat-legado",&a)||
       fstat(fd,&b)||statx(AT_FDCWD,"/tmp/stat-legado",0,STATX_BASIC_STATS,&x)||
       a.st_ino!=b.st_ino||a.st_ino!=x.stx_ino||a.st_uid!=1000||a.st_gid!=1000||
       b.st_uid!=a.st_uid||x.stx_uid!=a.st_uid||x.stx_gid!=a.st_gid||x.stx_nlink!=1||
       a.st_size!=3||x.stx_size!=3||a.st_nlink!=1)return 119;
    if(unlink("/tmp/stat-legado")||fstat(fd,&b)||statx(fd,"",AT_EMPTY_PATH,STATX_BASIC_STATS,&x)||
       b.st_nlink||x.stx_nlink||x.stx_uid!=1000||x.stx_gid!=1000||b.st_uid!=1000||b.st_size!=3||close(fd))return 120;
    static const char msg[]="FURYA64: GLIBC STAT LSTAT UID GID NLINK VFS OK\n";
    return write(1,msg,sizeof msg-1)==sizeof msg-1?0:121;
}
/* openat2 via syscall Linux genuína: nenhum acesso a host. */
static int provar_openat2(void){
    struct {uint64_t flags,mode,resolve,extra;} how={O_RDONLY,0,6,0};
    int fd=(int)syscall(437,255,"/furya-fixture.txt",&how,24);
    char b[6]={0};if(fd<0||read(fd,b,5)!=5||memcmp(b,"Furya",5)||close(fd))return 135;
    int d=open("/usuarios/sessao/documentos",O_RDONLY|O_DIRECTORY);
    if(d<0)return 136;
    fd=(int)syscall(437,d,"furya-fixture.txt",&how,sizeof how);
    if(fd<0||read(fd,b,5)!=5||memcmp(b,"Furya",5)||close(fd)||close(d))return 137;
    how.flags=O_CREAT|O_EXCL|O_RDWR|O_CLOEXEC;how.mode=0600;how.extra=1;
    errno=0;if(syscall(437,AT_FDCWD,"/tmp/openat2",&how,32)!=-1||errno!=E2BIG)return 138;
    how.extra=0;how.resolve=8;
    errno=0;if(syscall(437,AT_FDCWD,"/tmp/openat2",&how,24)!=-1||errno!=EINVAL)return 139;
    how.resolve=6;how.mode=0644;
    errno=0;if(syscall(437,AT_FDCWD,"/tmp/openat2",&how,24)!=-1||errno!=EINVAL)return 140;
    how.mode=0600;
    errno=0;if(syscall(437,AT_FDCWD,"/tmp/openat2",&how,23)!=-1||errno!=EINVAL)return 141;
    errno=0;if(syscall(437,AT_FDCWD,"/tmp/openat2",&how,65)!=-1||errno!=E2BIG)return 142;
    errno=0;if(syscall(437,AT_FDCWD,"/tmp/openat2",0x100000,24)!=-1||errno!=EFAULT)return 143;
    unsigned char *m=mmap(NULL,8192,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    if(m==MAP_FAILED||mprotect(m+4096,4096,PROT_NONE))return 144;
    memcpy(m+4096-24,&how,24);
    errno=0;if(syscall(437,AT_FDCWD,"/tmp/openat2",m+4096-24,32)!=-1||errno!=EFAULT||munmap(m,8192))return 145;
    struct stat st;errno=0;if(stat("/tmp/openat2",&st)!=-1||errno!=ENOENT)return 146;
    fd=(int)syscall(437,AT_FDCWD,"/tmp/openat2",&how,32);
    if(fd<0||fcntl(fd,F_GETFD)!=FD_CLOEXEC||write(fd,"ok",2)!=2||fstat(fd,&st)||
       (st.st_mode&0777)!=0600||st.st_size!=2||st.st_uid!=1000||close(fd)||unlink("/tmp/openat2"))return 147;
    how.flags=O_RDONLY;how.mode=1;
    errno=0;if(syscall(437,AT_FDCWD,"/furya-fixture.txt",&how,24)!=-1||errno!=EINVAL)return 148;
    how.mode=0;how.flags=1ULL<<40;
    errno=0;if(syscall(437,AT_FDCWD,"/furya-fixture.txt",&how,24)!=-1||errno!=EINVAL)return 149;
    how.flags=3;
    errno=0;if(syscall(437,AT_FDCWD,"/furya-fixture.txt",&how,24)!=-1||errno!=EINVAL)return 150;
    how.flags=O_RDONLY;
    errno=0;if(syscall(437,AT_FDCWD,0x100000,&how,24)!=-1||errno!=EFAULT)return 151;
    static const char msg[]="FURYA64: GLIBC OPENAT2 HOW E CRIACAO TRANSACIONAL OK\n";
    return write(1,msg,sizeof msg-1)==sizeof msg-1?0:152;
}
static int provar_sysinfo(void){
    _Static_assert(sizeof(struct sysinfo)==112,"ABI sysinfo AMD64");
    _Static_assert(__builtin_offsetof(struct sysinfo,mem_unit)==104,"ABI mem_unit");
    struct sysinfo a,b,c;struct timespec tempo;
    memset(&a,0x55,sizeof a);
    if(sysinfo(&a)||clock_gettime(CLOCK_BOOTTIME,&tempo)||a.uptime>tempo.tv_sec||
       tempo.tv_sec-a.uptime>1||a.mem_unit!=4096||a.totalram!=4096||!a.freeram||
       a.freeram>=a.totalram||a.procs!=1||a.bufferram||a.totalswap||a.freeswap||
       a.totalhigh||a.freehigh||a.sharedram||a.loads[0]||a.loads[1]||a.loads[2])return 222;
    unsigned char *p=mmap(NULL,16384,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    if(p==MAP_FAILED||sysinfo(&b)||b.freeram+4>a.freeram||b.totalram!=a.totalram||
       b.mem_unit!=a.mem_unit||b.uptime<a.uptime)return 223;
    memset(p,0x34,16384);
    if(munmap(p,16384)||sysinfo(&c)||c.freeram!=a.freeram||c.uptime<b.uptime)return 224;
    memset(&a,0x55,sizeof a);
    errno=0;if(syscall(99,0x100000)!=-1||errno!=EFAULT)return 225;
    unsigned char *q=mmap(NULL,8192,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    if(q==MAP_FAILED||mprotect(q+4096,4096,PROT_NONE))return 226;
    memset(q+4096-56,0x55,56);
    errno=0;if(syscall(99,q+4096-56)!=-1||errno!=EFAULT)return 227;
    for(unsigned i=4096-56;i<4096;i++)if(q[i]!=0x55)return 228;
    if(munmap(q,8192))return 222;
    static const char msg[]="FURYA64: GLIBC SYSINFO MEMORIA REAL BOOT TAREFAS OK\n";
    return write(1,msg,sizeof msg-1)==sizeof msg-1?0:223;
}
static int provar_sync(void){
    struct statvfs sv;
    if(statvfs("/tmp",&sv)||sv.f_bsize!=4096||sv.f_frsize!=4096||sv.f_blocks!=8||sv.f_bfree!=8||sv.f_files!=8||sv.f_ffree!=8||sv.f_namemax!=63)return 222;
    int d=open("/tmp",O_RDONLY|O_DIRECTORY),fd=open("/tmp/sync.txt",O_CREAT|O_RDWR,0600);
    if(d<0||fd<0||write(fd,"abc",3)!=3||fsync(fd)||fdatasync(fd)||syncfs(fd)||fsync(d)||syncfs(d))return 223;
    int alias=dup(fd);if(alias<0||unlink("/tmp/sync.txt")||fsync(alias)||fdatasync(fd)||syncfs(alias)||lseek(fd,0,SEEK_CUR)!=3)return 224;
    char c[3];if(pread(alias,c,3,0)!=3||memcmp(c,"abc",3)||close(fd)||fsync(alias)||close(alias)||close(d))return 225;
    errno=0;if(fsync(fd)!=-1||errno!=EBADF)return 226;
    errno=0;if(fdatasync(255)!=-1||errno!=EBADF)return 227;
    errno=0;if(syncfs(-1)!=-1||errno!=EBADF)return 228;
    struct statfs fs;memset(&fs,0x55,sizeof fs);
    errno=0;if(fstatfs(1,&fs)!=-1||errno!=EOPNOTSUPP||fs.f_type!=0x5555555555555555L)return 222;
    errno=0;if(fsync(1)!=-1||errno!=EINVAL)return 223;
    errno=0;if(syncfs(1)!=-1||errno!=EOPNOTSUPP)return 224;
    int pp[2];if(pipe2(pp,O_NONBLOCK)||write(pp[1],"x",1)!=1)return 225;
    errno=0;if(fdatasync(pp[1])!=-1||errno!=EINVAL)return 226;
    errno=0;if(syncfs(pp[0])!=-1||errno!=EOPNOTSUPP||read(pp[0],c,1)!=1||c[0]!='x'||close(pp[0])||close(pp[1]))return 227;
    fd=open("/usuarios/sessao/documentos/furya-fixture.txt",O_RDONLY);
    if(fd<0||fsync(fd)||fdatasync(fd)||syncfs(fd)||close(fd))return 228;
    static const char msg[]="FURYA64: GLIBC FSYNC FDATASYNC SYNCFS VFS RAM OK\n";
    return write(1,msg,sizeof msg-1)==sizeof msg-1?0:222;
}
static int provar_mremap(void){
    unsigned char *p=mmap(NULL,12288,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    if(p==MAP_FAILED||munmap(p+8192,4096))return 195;
    memset(p,0x35,8192);
    if(mremap(p,8192,12288,0)!=p||p[0]!=0x35||p[8191]!=0x35)return 196;
    for(unsigned i=8192;i<12288;i++)if(p[i])return 197;
    if(mremap(p,12288,4096,0)!=p||p[4095]!=0x35)return 198;
    unsigned char v=0x55;errno=0;if(mincore(p+4096,1,&v)!=-1||errno!=ENOMEM||v!=0x55)return 199;
    unsigned char *b=mmap(p+4096,4096,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
    if(b!=p+4096)return 200;
    b[0]=0x64;errno=0;if(mremap(p,4096,8192,0)!=MAP_FAILED||errno!=ENOMEM||p[0]!=0x35||b[0]!=0x64)return 201;
    unsigned char *q=mremap(p,4096,8192,MREMAP_MAYMOVE);
    if(q==MAP_FAILED||q==p||q[0]!=0x35||q[4095]!=0x35||b[0]!=0x64)return 202;
    for(unsigned i=4096;i<8192;i++)if(q[i])return 203;
    v=0x55;errno=0;if(mincore(p,1,&v)!=-1||errno!=ENOMEM||v!=0x55)return 204;
    errno=0;if(mremap(q,4096,8192,MREMAP_MAYMOVE)!=MAP_FAILED||errno!=EINVAL)return 205;
    if(mprotect(q+4096,4096,PROT_NONE))return 206;
    errno=0;if(mremap(q,8192,4096,0)!=MAP_FAILED||errno!=EINVAL)return 207;
    if(mprotect(q+4096,4096,PROT_READ|PROT_WRITE))return 208;
    errno=0;if(syscall(25,q,8192,4096,2)!=-1||errno!=EINVAL)return 209;
    if(munmap(q,8192)||munmap(b,4096))return 210;
    int fd=open("/usuarios/sessao/documentos/furya-fixture.txt",O_RDONLY);if(fd<0)return 211;
    p=mmap(NULL,4096,PROT_READ,MAP_PRIVATE,fd,0);if(p==MAP_FAILED||close(fd))return 212;
    errno=0;if(mremap(p,4096,8192,MREMAP_MAYMOVE)!=MAP_FAILED||errno!=EINVAL||memcmp(p,"Furya",5)||munmap(p,4096))return 213;
    static const char msg[]="FURYA64: GLIBC MREMAP CRESCER MOVER ENCOLHER OK\n";
    return write(1,msg,sizeof msg-1)==sizeof msg-1?0:214;
}
static int provar_aleatorio(void){
    unsigned char dados[4200],outro[32];
    memset(dados,0x5a,sizeof dados);
    if(syscall(318,NULL,0,0)!=0)return 215;
    errno=0;if(syscall(318,NULL,0,2)!=-1||errno!=EINVAL)return 216;
    errno=0;if(syscall(318,0x100000,32,0)!=-1||errno!=EFAULT)return 217;
    if(syscall(318,dados,sizeof dados,1)!=4096)return 218;
    for(unsigned i=4096;i<sizeof dados;i++)if(dados[i]!=0x5a)return 219;
    if(syscall(318,outro,sizeof outro,0)!=sizeof outro||!memcmp(dados,outro,sizeof outro))return 220;
    static const char msg[]="FURYA64: GLIBC GETRANDOM PREFIXO 4096 RDRAND OK\n";
    return write(1,msg,sizeof msg-1)==sizeof msg-1?0:221;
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
    struct statfs fs;if(fstatfs(fd,&fs)||fs.f_type!=0x42524633L||!fs.f_blocks||fs.f_bfree||!(fs.f_flags&1)||fs.f_namelen!=63)return 166;
    char buf[64]={0}, prefixo[5];
    if(pread(fd,prefixo,5,0)!=5||memcmp(prefixo,"FURYA",5)||lseek(fd,0,SEEK_CUR)!=0)return 96;
    if(read(fd,buf,sizeof buf)!=st.st_size||read(fd,prefixo,1)!=0)return 97;
    const char *tag=!strcmp(buf,"FURYA-BRFS3-ATUAL\n")?"ATUAL":
                    !strcmp(buf,"FURYA-BRFS3-ANTIGO\n")?"ANTIGO":NULL;
    if(!tag||fsync(fd)||fdatasync(fd)||syncfs(fd)||syncfs(d)||close(fd))return 98;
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
        int r=provar_statx();if(r)return r;r=provar_tempo_cpu();if(r)return r;r=provar_cwd();if(r)return r;r=provar_access_at();if(r)return r;r=provar_residencia();if(r)return r;r=provar_ioctl();if(r)return r;r=provar_statfs();if(r)return r;r=provar_sync();if(r)return r;r=provar_sysinfo();if(r)return r;r=provar_identidade();if(r)return r;r=provar_stat_legado();if(r)return r;r=provar_openat2();if(r)return r;r=provar_mremap();if(r)return r;r=provar_aleatorio();if(r)return r;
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
    if(argc==1){int t=provar_temporarios();if(t)return t;t=provar_temporarios_ops();if(t)return t;t=provar_vetores();if(t)return t;t=provar_vetores_posicionais();if(t)return t;t=provar_vetores_v2();if(t)return t;t=provar_dup();if(t)return t;t=provar_epoll();if(t)return t;t=provar_timerfd();if(t)return t;t=provar_espera();if(t)return t;t=provar_eventfd();if(t)return t;t=provar_socketpair();if(t)return t;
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
