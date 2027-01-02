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
/* Mesmo motor iovec, sem modificar posição compartilhada do FD. */
static int provar_vetores_posicionais(void){
    int f=open("/tmp/reuso",O_RDWR|O_TRUNC);
    if(f<0||write(f,"abcdefgh",8)!=8||lseek(f,3,SEEK_SET)!=3)return 110;
    int alias=dup(f);if(alias<0)return 111;
    struct iovec origem[3]={{"XY",2},{NULL,0},{"Z",1}};
    if(pwritev(alias,origem,3,1)!=3||lseek(f,0,SEEK_CUR)!=3)return 112;
    char a[2]={0},b[6]={0};struct iovec destino[2]={{a,2},{b,6}};
    if(preadv(f,destino,2,0)!=8||memcmp(a,"aX",2)||memcmp(b,"YZefgh",6)||
       lseek(alias,0,SEEK_CUR)!=3)return 113;
    memset(a,0x5a,sizeof a);memset(b,0x5a,sizeof b);
    if(preadv(f,destino,2,7)!=1||a[0]!='h'||a[1]!=0x5a||b[0]!=0x5a||
       lseek(alias,0,SEEK_CUR)!=3)return 114;
    if(preadv(f,destino,2,1LL<<32)!=0||lseek(alias,0,SEEK_CUR)!=3)return 115;
    if(syscall(SYS_preadv,f,destino,2,0L,1L)!=8||memcmp(a,"aX",2)||memcmp(b,"YZefgh",6))return 116;
    struct iovec ruim[2]={{a,2},{(void*)0x1000,1}};
    a[0]='q';a[1]='q';errno=0;
    if(preadv(alias,ruim,2,0)!=-1||errno!=EFAULT||memcmp(a,"qq",2)||lseek(f,0,SEEK_CUR)!=3)return 117;
    errno=0;if(pwritev(alias,ruim,2,0)!=-1||errno!=EFAULT||lseek(f,0,SEEK_CUR)!=3)return 118;
    if(preadv(f,destino,2,0)!=8||memcmp(a,"aX",2)||memcmp(b,"YZefgh",6))return 119;
    errno=0;if(preadv(f,destino,2,-1)!=-1||errno!=EINVAL||lseek(f,0,SEEK_CUR)!=3)return 120;
    errno=0;if(pwritev(alias,origem,3,-1)!=-1||errno!=EINVAL||lseek(f,0,SEEK_CUR)!=3)return 121;
    if(syscall(SYS_preadv,f,NULL,0,0L,0L)||syscall(SYS_pwritev,alias,NULL,0,0L,0L))return 122;
    errno=0;if(syscall(SYS_preadv,f,destino,17,0L,0L)!=-1||errno!=EINVAL)return 123;
    int ap=open("/tmp/reuso",O_WRONLY|O_APPEND);
    if(ap<0||pwritev(ap,origem,3,0)!=3||lseek(ap,0,SEEK_CUR)!=0||close(ap)||
       preadv(f,destino,2,8)!=3||memcmp(a,"XY",2)||b[0]!='Z')return 124;
    struct iovec fim[2]={{"!",1},{"?",1}};
    if(pwritev(alias,fim,2,4095)!=1||lseek(f,0,SEEK_CUR)!=3||preadv(f,destino,2,4095)!=1||a[0]!='!')return 125;
    errno=0;if(pwritev(alias,fim,2,4096)!=-1||errno!=ENOSPC||lseek(f,0,SEEK_CUR)!=3)return 126;
    int ro=open("/furya-fixture.txt",O_RDONLY);
    if(ro<0||preadv(ro,destino,2,0)!=8||memcmp(a,"Fu",2)||memcmp(b,"rya OS",6)||lseek(ro,0,SEEK_CUR)!=0)return 127;
    errno=0;if(pwritev(ro,origem,3,0)!=-1||errno!=EBADF||lseek(ro,0,SEEK_CUR)!=0)return 128;
    errno=0;if(preadv(0,destino,2,0)!=-1||errno!=ESPIPE)return 129;
    errno=0;if(preadv(99,destino,2,0)!=-1||errno!=EBADF)return 130;
    int d=open("/tmp",O_RDONLY|O_DIRECTORY);if(d<0)return 131;
    errno=0;if(preadv(d,destino,2,0)!=-1||errno!=EISDIR||close(d))return 132;
    if(close(ro)||close(alias)||close(f))return 133;
    static const char msg[]="FURYA64: GLIBC PREADV PWRITEV POSICAO ALIASES OK\n";
    return write(1,msg,sizeof msg-1)==(ssize_t)(sizeof msg-1)?0:134;
}
/* ABI v2: offset -1 atualiza a descrição compartilhada, flags não suportadas
   não modificam dados nem posição, inclusive chamadas brutas. */
static int provar_vetores_v2(void){
    int f=open("/tmp/reuso",O_RDWR|O_TRUNC);
    if(f<0||write(f,"abcdefgh",8)!=8||lseek(f,2,SEEK_SET)!=2)return 135;
    int alias=dup(f);if(alias<0)return 136;
    char a[2]={0},b[2]={0};struct iovec out[2]={{a,2},{b,2}};
    struct iovec in[2]={{"XY",2},{"Z",1}};
    if(preadv2(alias,out,2,-1,0)!=4||memcmp(a,"cd",2)||memcmp(b,"ef",2)||lseek(f,0,SEEK_CUR)!=6)return 137;
    if(pwritev2(f,in,2,-1,0)!=3||lseek(alias,0,SEEK_CUR)!=9)return 138;
    if(preadv2(f,out,2,5,0)!=4||memcmp(a,"fX",2)||memcmp(b,"YZ",2)||lseek(alias,0,SEEK_CUR)!=9)return 139;
    if(pwritev2(alias,in,2,0,0)!=3||lseek(f,0,SEEK_CUR)!=9||preadv2(f,out,2,0,0)!=4||memcmp(a,"XY",2)||memcmp(b,"Zd",2))return 140;
    if(syscall(SYS_preadv2,f,out,2,0L,1L,0L)!=4||memcmp(a,"XY",2)||lseek(f,0,SEEK_CUR)!=9)return 141;
    if(lseek(f,1,SEEK_SET)!=1)return 142;
    errno=0;if(pwritev2(alias,in,2,-1,0x40000000)!=-1||errno!=EOPNOTSUPP||lseek(f,0,SEEK_CUR)!=1)return 143;
    errno=0;if(preadv2(f,out,2,-1,0x40000000)!=-1||errno!=EOPNOTSUPP||lseek(alias,0,SEEK_CUR)!=1)return 144;
    struct iovec ruim[2]={{a,2},{(void*)0x1000,1}};a[0]=a[1]='q';
    errno=0;if(preadv2(f,ruim,2,-1,0)!=-1||errno!=EFAULT||memcmp(a,"qq",2)||lseek(alias,0,SEEK_CUR)!=1)return 145;
    errno=0;if(pwritev2(alias,ruim,2,-1,0)!=-1||errno!=EFAULT||lseek(f,0,SEEK_CUR)!=1)return 146;
    if(preadv2(f,out,2,0,0)!=4||memcmp(a,"XY",2)||memcmp(b,"Zd",2))return 147;
    errno=0;if(preadv2(f,out,2,-2,0)!=-1||errno!=EINVAL||lseek(f,0,SEEK_CUR)!=1)return 148;
    if(preadv2(f,out,2,1LL<<32,0)||lseek(alias,0,SEEK_CUR)!=1)return 149;
    int ap=open("/tmp/reuso",O_WRONLY|O_APPEND);if(ap<0||pwritev2(ap,in,2,-1,0)!=3||lseek(ap,0,SEEK_CUR)!=12||pwritev2(ap,in,2,0,0)!=3||lseek(ap,0,SEEK_CUR)!=12||close(ap))return 150;
    if(preadv2(f,out,2,11,0)!=4||memcmp(a,"ZX",2)||memcmp(b,"YZ",2))return 151;
    int ro=open("/furya-fixture.txt",O_RDONLY);if(ro<0||preadv2(ro,out,2,-1,0)!=4||memcmp(a,"Fu",2)||memcmp(b,"ry",2)||lseek(ro,0,SEEK_CUR)!=4)return 152;
    errno=0;if(pwritev2(ro,in,2,-1,0)!=-1||errno!=EBADF||lseek(ro,0,SEEK_CUR)!=4)return 153;
    /* A escrita parcial na borda RAM avança apenas pelos bytes escritos.
       ENOSPC/EOF e vetores nulos/zero não movem a descrição. */
    if(lseek(f,4095,SEEK_SET)!=4095||pwritev2(alias,in,2,-1,0)!=1||lseek(f,0,SEEK_CUR)!=4096)return 156;
    errno=0;if(pwritev2(alias,in,2,-1,0)!=-1||errno!=ENOSPC||lseek(f,0,SEEK_CUR)!=4096)return 157;
    memset(a,0x5a,sizeof a);memset(b,0x5a,sizeof b);
    if(preadv2(f,out,2,-1,0)!=0||a[0]!=0x5a||a[1]!=0x5a||b[0]!=0x5a||b[1]!=0x5a||lseek(alias,0,SEEK_CUR)!=4096)return 158;
    if(lseek(alias,4095,SEEK_SET)!=4095||preadv2(f,out,2,-1,0)!=1||a[0]!='X'||a[1]!=0x5a||b[0]!=0x5a||lseek(alias,0,SEEK_CUR)!=4096)return 159;
    struct iovec zero[2]={{NULL,0},{NULL,0}};
    if(syscall(SYS_preadv2,f,NULL,0,-1L,0L,0L)||syscall(SYS_pwritev2,alias,NULL,0,-1L,0L,0L)||preadv2(f,zero,2,-1,0)||pwritev2(alias,zero,2,-1,0)||lseek(f,0,SEEK_CUR)!=4096)return 160;
    errno=0;if(pwritev2(alias,in,2,-2,0)!=-1||errno!=EINVAL||lseek(f,0,SEEK_CUR)!=4096)return 161;
    errno=0;if(syscall(SYS_preadv2,99,out,2,-1L,0L,0L)!=-1||errno!=EBADF)return 162;
    errno=0;if(syscall(SYS_pwritev2,f,in,17,-1L,0L,0L)!=-1||errno!=EINVAL||lseek(alias,0,SEEK_CUR)!=4096)return 163;
    /* RWF_APPEND por chamada: offset explícito conserva descrição;
       -1 avança ao EOF. F_GETFL não é alterado, writev normal não vaza flag. */
    if(ftruncate(f,0)||lseek(alias,0,SEEK_SET)!=0||write(f,"abc",3)!=3||lseek(alias,1,SEEK_SET)!=1)return 164;
    if(pwritev2(alias,in,2,0,RWF_APPEND)!=3||lseek(f,0,SEEK_CUR)!=1||
       (fcntl(f,F_GETFL)&O_APPEND)||preadv2(f,out,2,2,0)!=4||memcmp(a,"cX",2)||memcmp(b,"YZ",2))return 165;
    if(pwritev2(f,in,2,-1,RWF_APPEND)!=3||lseek(alias,0,SEEK_CUR)!=9||(fcntl(alias,F_GETFL)&O_APPEND))return 166;
    if(lseek(f,1,SEEK_SET)!=1||writev(alias,in,2)!=3||lseek(f,0,SEEK_CUR)!=4||
       preadv2(f,out,2,0,0)!=4||memcmp(a,"aX",2)||memcmp(b,"YZ",2))return 167;
    if(preadv2(f,out,2,0,RWF_APPEND)!=4||lseek(f,0,SEEK_CUR)!=4||memcmp(a,"aX",2)||memcmp(b,"YZ",2))return 168;
    errno=0;if(pwritev2(f,ruim,2,-1,RWF_APPEND)!=-1||errno!=EFAULT||lseek(alias,0,SEEK_CUR)!=4)return 169;
    errno=0;if(pwritev2(f,in,2,-2,RWF_APPEND)!=-1||errno!=EINVAL||lseek(f,0,SEEK_CUR)!=4)return 174;
    if(pwritev2(f,zero,2,-1,RWF_APPEND)||lseek(alias,0,SEEK_CUR)!=4)return 175;
    if(ftruncate(f,4095)||pwritev2(alias,in,2,0,RWF_APPEND)!=1||lseek(f,0,SEEK_CUR)!=4)return 176;
    errno=0;if(pwritev2(f,in,2,-1,RWF_APPEND)!=-1||errno!=ENOSPC||lseek(alias,0,SEEK_CUR)!=4)return 177;
    if(preadv2(f,out,2,4095,0)!=1||a[0]!='X'||(fcntl(f,F_GETFL)&O_APPEND))return 178;
    errno=0;if(pwritev2(f,in,2,-1,RWF_APPEND|0x40000000)!=-1||errno!=EOPNOTSUPP||lseek(f,0,SEEK_CUR)!=4)return 179;
    errno=0;if(pwritev2(ro,in,2,-1,RWF_APPEND)!=-1||errno!=EBADF)return 180;
    static const char append_msg[]="FURYA64: GLIBC RWF APPEND POR CHAMADA OK\n";
    if(write(1,append_msg,sizeof append_msg-1)!=(ssize_t)(sizeof append_msg-1))return 181;
    /* Linux >=6.9: RWF_NOAPPEND (raw 0x20) suprime O_APPEND só nesta
       chamada; RWF_APPEND/NOAPPEND são no-op na leitura, conflito EINVAL. */
    if(ftruncate(f,0)||lseek(f,0,SEEK_SET)!=0||write(f,"abc",3)!=3||
       fcntl(f,F_SETFL,fcntl(f,F_GETFL)|O_APPEND)||lseek(alias,1,SEEK_SET)!=1)return 182;
    if(pwritev2(alias,in,2,0,0x20)!=3||lseek(f,0,SEEK_CUR)!=1||
       !(fcntl(f,F_GETFL)&O_APPEND)||preadv2(f,out,2,0,0x20)!=3||memcmp(a,"XY",2)||b[0]!='Z')return 183;
    if(pwritev2(f,in,2,-1,0x20)!=3||lseek(alias,0,SEEK_CUR)!=4||!(fcntl(alias,F_GETFL)&O_APPEND))return 184;
    if(lseek(f,0,SEEK_SET)!=0||writev(alias,in,2)!=3||lseek(f,0,SEEK_CUR)!=7||!(fcntl(f,F_GETFL)&O_APPEND))return 185;
    if(preadv2(f,out,2,0,RWF_APPEND)!=4||memcmp(a,"XX",2)||memcmp(b,"YZ",2)||lseek(f,0,SEEK_CUR)!=7)return 186;
    errno=0;if(pwritev2(f,in,2,-1,0x30)!=-1||errno!=EINVAL||lseek(alias,0,SEEK_CUR)!=7)return 187;
    errno=0;if(preadv2(alias,out,2,-1,0x30)!=-1||errno!=EINVAL||lseek(f,0,SEEK_CUR)!=7)return 188;
    errno=0;if(pwritev2(alias,ruim,2,-1,0x20)!=-1||errno!=EFAULT||lseek(f,0,SEEK_CUR)!=7)return 189;
    if(pwritev2(f,zero,2,-1,0x20)||lseek(alias,0,SEEK_CUR)!=7)return 190;
    if(ftruncate(f,4096)||lseek(f,4095,SEEK_SET)!=4095||pwritev2(alias,in,2,-1,0x20)!=1||lseek(f,0,SEEK_CUR)!=4096)return 191;
    errno=0;if(pwritev2(alias,in,2,-1,0x20)!=-1||errno!=ENOSPC||lseek(f,0,SEEK_CUR)!=4096)return 192;
    if(preadv2(f,out,2,4095,0x20)!=1||a[0]!='X'||!(fcntl(f,F_GETFL)&O_APPEND))return 193;
    errno=0;if(pwritev2(ro,in,2,-1,0x20)!=-1||errno!=EBADF)return 194;
    static const char noappend_msg[]="FURYA64: GLIBC RWF NOAPPEND POR CHAMADA OK\n";
    if(write(1,noappend_msg,sizeof noappend_msg-1)!=(ssize_t)(sizeof noappend_msg-1))return 195;
    if(close(ro)||close(alias)||close(f))return 154;
    static const char msg[]="FURYA64: GLIBC PREADV2 PWRITEV2 OFFSET CORRENTE FLAGS OK\n";
    return write(1,msg,sizeof msg-1)==(ssize_t)(sizeof msg-1)?0:155;
}
#endif
