#ifndef FURYA_PROVA_DUP64_H
#define FURYA_PROVA_DUP64_H
/* Executa somente na VM, após o teste de I/O. */
static int provar_dup(void){
    int f=open("/tmp/reuso",O_RDWR|O_TRUNC|O_CLOEXEC);
    if(f<0||fcntl(f,F_GETFD)!=FD_CLOEXEC)return 190;
    int d=dup(f);
    if(d<0||d==f||fcntl(d,F_GETFD)!=0||write(f,"abc",3)!=3||lseek(d,0,SEEK_SET)!=0)return 191;
    char buf[5]={0};
    if(read(d,buf,1)!=1||buf[0]!='a'||lseek(f,0,SEEK_CUR)!=1||
       read(f,buf,1)!=1||buf[0]!='b'||lseek(d,0,SEEK_CUR)!=2)return 192;
    if(fcntl(d,F_SETFD,FD_CLOEXEC)||fcntl(f,F_SETFD,0)||
       fcntl(d,F_GETFD)!=FD_CLOEXEC||fcntl(f,F_GETFD)!=0)return 193;
    if(fcntl(d,F_SETFL,O_APPEND)||!(fcntl(f,F_GETFL)&O_APPEND)||
       lseek(f,0,SEEK_SET)!=0||write(f,"!",1)!=1||lseek(d,0,SEEK_CUR)!=4)return 194;
    int alvo=open("/tmp/arquivo-c",O_RDONLY);
    if(alvo<0||dup2(f,alvo)!=alvo||fcntl(alvo,F_GETFD)!=0||lseek(alvo,0,SEEK_CUR)!=4)return 195;
    if(syscall(SYS_dup3,f,alvo,O_CLOEXEC)!=alvo||fcntl(alvo,F_GETFD)!=FD_CLOEXEC||fcntl(f,F_GETFD)!=0)return 196;
    int alto=fcntl(f,F_DUPFD,7),outro=fcntl(d,F_DUPFD_CLOEXEC,8);
    if(alto<7||outro<8||fcntl(alto,F_GETFD)!=0||fcntl(outro,F_GETFD)!=FD_CLOEXEC)return 197;
    int extras[3];
    for(unsigned i=0;i<3;++i){extras[i]=dup(f);if(extras[i]<0)return 210;}
    errno=0;
    if(dup(f)!=-1||errno!=EMFILE||lseek(f,0,SEEK_CUR)!=4)return 211;
    for(unsigned i=0;i<3;++i)if(close(extras[i]))return 212;
    errno=0;
    if(dup2(999,alvo)!=-1||errno!=EBADF||fcntl(alvo,F_GETFD)!=FD_CLOEXEC)return 213;
    errno=0;
    if(syscall(SYS_dup3,f,alvo,1)!=-1||errno!=EINVAL||fcntl(alvo,F_GETFD)!=FD_CLOEXEC)return 214;
    if(dup2(f,f)!=f)return 198;
    errno=0;
    if(syscall(SYS_dup3,f,f,0)!=-1||errno!=EINVAL)return 199;
    errno=0;
    if(dup(999)!=-1||errno!=EBADF)return 200;
    errno=0;
    if(fcntl(f,F_DUPFD,100)!=-1||errno!=EINVAL)return 201;
    if(close(f)||lseek(d,0,SEEK_SET)!=0||read(alvo,buf,4)!=4||memcmp(buf,"abc!",4)||
       lseek(alto,0,SEEK_CUR)!=4)return 202;
    struct stat st;
    if(unlink("/tmp/reuso")||fstat(outro,&st)||st.st_nlink||
       pread(d,buf,4,0)!=4||memcmp(buf,"abc!",4))return 203;
    if(close(d)||close(alvo)||close(alto)||close(outro))return 204;
    f=open("/tmp/reuso",O_CREAT|O_EXCL|O_RDWR,0600);
    if(f<0||fstat(f,&st)||st.st_size||close(f))return 205;
    int p[2];
    if(syscall(SYS_pipe2,p,O_NONBLOCK|O_CLOEXEC)||fcntl(p[0],F_GETFD)!=FD_CLOEXEC||
       fcntl(p[1],F_GETFD)!=FD_CLOEXEC||!(fcntl(p[0],F_GETFL)&O_NONBLOCK)||
       (fcntl(p[1],F_GETFL)&O_ACCMODE)!=O_WRONLY)return 206;
    int pr=dup(p[0]),pw=dup(p[1]);
    if(pr<0||pw<0||fcntl(pr,F_GETFD)!=0||fcntl(pw,F_GETFD)!=0||
       !(fcntl(pr,F_GETFL)&O_NONBLOCK)||(fcntl(pw,F_GETFL)&O_ACCMODE)!=O_WRONLY||
       close(p[0])||close(p[1])||write(pw,"xy",2)!=2||read(pr,buf,2)!=2||memcmp(buf,"xy",2))return 207;
    if(close(pw)||read(pr,buf,1)!=0||close(pr))return 208;
    static const char msg[]="FURYA64: GLIBC DUP DESCRICAO COMPARTILHADA CLOEXEC PIPE OK\n";
    return write(1,msg,sizeof msg-1)==(ssize_t)(sizeof msg-1)?0:209;
}
#endif
