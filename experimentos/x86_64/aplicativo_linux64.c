/* O mesmo ELF64 é executado no Linux host e no laboratório Furya:
 * não usa INT 80h próprio, mas a instrução SYSCALL e números ABI AMD64 Linux. */
typedef __UINT64_TYPE__ u64;
__attribute__((section(".data.inicial"))) static volatile u64 resultado = 0x1234;
static const char texto[] = "FURYA64: ELF64 COM SYSCALL LINUX ESCREVEU OK\n";

static inline long syscall6(u64 n, u64 a, u64 b, u64 c, u64 d, u64 e, u64 f)
{
    register u64 rax __asm__("rax")=n;
    register u64 rdi __asm__("rdi")=a;
    register u64 rsi __asm__("rsi")=b;
    register u64 rdx __asm__("rdx")=c;
    register u64 r10 __asm__("r10")=d;
    register u64 r8 __asm__("r8")=e;
    register u64 r9 __asm__("r9")=f;
    __asm__ volatile("syscall" : "+a"(rax) : "D"(rdi), "S"(rsi), "d"(rdx),"r"(r10),"r"(r8),"r"(r9) : "rcx","r11","memory","cc");
    return (long)rax;
}

static inline long syscall3(u64 n,u64 a,u64 b,u64 c) {return syscall6(n,a,b,c,0,0,0);}

#ifdef AMPLA_RUNTIME
int furya_amplo_prova(void);
int furya_amplo_vazamentos(void);
#define PHNUM_ESPERADO 3
#else
#define PHNUM_ESPERADO 2
#endif

__attribute__((used))
int furya_linux_main(u64 argc, const char *const *argv, const char *const *envp, const u64 *auxv)
{
    u64 erro=0;
    if(!argc || argc>1024 || !argv[0] || !argv[0][0] || argv[argc] || envp!=argv+argc+1) erro=23;
    u64 pagesz=0, phdr=0, phent=0, phnum=0, entry=0;
    u64 vistos=0,uid=0,euid=0,gid=0,egid=0,seguro=1,hz=0,random=0,execfn=0,platform=0,hwcap=0,hwcap2=0;
    for(unsigned i=0; i<128 && auxv[2*i]; ++i) {
        u64 tipo=auxv[2*i], valor=auxv[2*i+1];
        if(tipo<64){if(vistos&(1ULL<<tipo))erro=57;vistos|=1ULL<<tipo;}
        if(tipo==11)uid=valor;
        if(tipo==12)euid=valor;
        if(tipo==13)gid=valor;
        if(tipo==14)egid=valor;
        if(tipo==23)seguro=valor;
        if(tipo==16)hwcap=valor;
        if(tipo==26)hwcap2=valor;
        if(tipo==17)hz=valor;
        if(tipo==31)execfn=valor;
        if(tipo==15)platform=valor;
        if(tipo==25)random=valor;
        if(tipo==3) phdr=valor;
        if(tipo==4) phent=valor;
        if(tipo==5) phnum=valor;
        if(tipo==6) pagesz=valor;
        if(tipo==9) entry=valor;
    }
    if(pagesz!=4096 || phent!=56 || phnum!=PHNUM_ESPERADO || phdr!=0x400040 ||
       entry<0x400000 || entry>=0x401000 || *(const unsigned *)phdr!=1) erro=24;
#ifdef AMPLA_RUNTIME
    if(argc==2 && argv[1][0]=='l' && argv[1][1]=='e' && argv[1][2]=='a' && argv[1][3]=='k' && !argv[1][4])
        return erro?(int)erro:furya_amplo_vazamentos();
    if(argc==2 && argv[1][0] && argv[1][1] && !argv[1][2]) {
        int e=erro?(int)erro:furya_amplo_vazamentos();
        if(e)return e;
        if(argv[1][0]=='p' && argv[1][1]=='f')return *(volatile int *)0x100000;
        if(argv[1][0]=='g' && argv[1][1]=='p') {
            __asm__ volatile("outb %%al,$0x80"::"a"(0):"memory");
            return 55;
        }
        if(argv[1][0]=='u' && argv[1][1]=='d') __asm__ volatile("ud2");
        return 56;
    }
    if(furya_amplo_prova()!=0) erro=47;
#endif
    const u64 obrig=(1ULL<<11)|(1ULL<<12)|(1ULL<<13)|(1ULL<<14)|(1ULL<<23)|(1ULL<<16)|(1ULL<<26)|(1ULL<<17)|(1ULL<<31)|(1ULL<<15);
    if((vistos&obrig)!=obrig||seguro||hz!=100||!execfn||!platform)erro=58;
    if(execfn && !*(const char *)execfn)erro=59;
    if(platform){const char *p=(const char*)platform;const char e[]="x86_64";for(unsigned j=0;j<sizeof e;++j)if(p[j]!=e[j])erro=60;}
    if(uid!=(u64)syscall3(102,0,0,0)||euid!=(u64)syscall3(107,0,0,0)||
       gid!=(u64)syscall3(104,0,0,0)||egid!=(u64)syscall3(108,0,0,0))erro=61;
    if(argv[0][0]=='f'&&argv[0][1]=='u'&&argv[0][2]=='r'&&argv[0][3]=='y'){
        unsigned eax=1,ebx,ecx,edx;
        __asm__ volatile("cpuid":"+a"(eax),"=b"(ebx),"=c"(ecx),"=d"(edx));
        if(hwcap!=(edx&0x07008111)||hwcap2||execfn!=(u64)argv[0])erro=62;
        if(random && (random!=(u64)argv[0]-32||(random&15)))erro=63;
    }
    long pid=syscall3(39,0,0,0);
    if (pid<=0) erro=1;
    resultado=(u64)pid;
    if (syscall3(1,1,(u64)texto,sizeof texto-1)!=(long)(sizeof texto-1)) erro=2;
    if (syscall3(1,999,(u64)texto,1)!=-9) erro=3;
    if (syscall3(1,1,0x100000,1)!=-14) erro=4;
    if (syscall3(10000,0,0,0)!=-38) erro=5;
    long m=syscall6(9,0,8192,3,0x22,(u64)-1,0);
    if(m<0) syscall3(60,6,0,0);
    volatile u64 *v=(volatile u64 *)m;
    if(v[0] || v[512]) erro=7;
    v[0]=0x123456789abcdef0ULL;
    v[512]=0x9876543210abcdefULL;
    if(syscall3(10,(u64)v,4096,1)!=0 || v[0]!=0x123456789abcdef0ULL) erro=8;
    if(syscall3(10,(u64)v,4096,0)!=0 || syscall3(1,1,(u64)v,1)!=-14) erro=9;
    if(syscall3(10,(u64)v,4096,3)!=0 || v[0]!=0x123456789abcdef0ULL) erro=10;
    if(syscall3(11,(u64)v,8192,0)!=0 || syscall3(1,1,(u64)v,1)!=-14) erro=11;
    m=syscall6(9,0,8192,3,0x22,(u64)-1,0);
    if(m<0) syscall3(60,12,0,0);
    v=(volatile u64 *)m;
    if(v[0] || v[512]) erro=13;
    if(syscall3(11,(u64)v,8192,0)!=0) erro=14;
    volatile u64 tls=0xfa64fa64fa64fa64ULL;
    u64 fs_get=0,fs_val=0;
    if(syscall3(158,0x1002,(u64)&tls,0)!=0) erro=15;
    __asm__ volatile("mov %%fs:0,%0" : "=r"(fs_val) : : "memory");
    if(fs_val!=tls || syscall3(158,0x1003,(u64)&fs_get,0)!=0 || fs_get!=(u64)&tls) erro=16;
    if(syscall3(158,0x1003,(u64)texto,0)!=-14 || syscall3(158,0x1002,0,0)!=0) erro=17;
    long base=syscall3(12,0,0,0);
    if(base<=0 || syscall3(12,(u64)base+4096,0,0)!=base+4096) syscall3(60,18,0,0);
    v=(volatile u64 *)base;
    if(*v) erro=19;
    *v=0x12345678;
    if(syscall3(12,(u64)base,0,0)!=base) erro=20;
    if(syscall3(12,(u64)base+4096,0,0)!=base+4096 || *v) erro=21;
    if(syscall3(12,(u64)base,0,0)!=base) erro=22;
    struct {long s,ns;} antes={0},depois={0},real={0},pedido={0,20000000};
    if(syscall3(228,1,(u64)&antes,0)!=0 || syscall3(35,(u64)&pedido,0,0)!=0 ||
       syscall3(228,1,(u64)&depois,0)!=0 || (depois.s-antes.s)*1000000000L+depois.ns-antes.ns<20000000L) erro=25;
    if(syscall3(228,0,(u64)&real,0)!=0 || real.s<1700000000L || real.ns<0 || real.ns>=1000000000L) erro=26;
    u64 alea[2]={0},alea2[2]={0};
    long r1=syscall3(318,(u64)alea,16,0),r2=syscall3(318,(u64)alea2,16,0);
    if(!((r1==16 && r2==16 && (alea[0]!=alea2[0] || alea[1]!=alea2[1])) || (r1==-38 && r2==-38))) erro=27;
    if(r1==16 && r2==16){
        if(!random)erro=64;
        else{
            const unsigned char *p=(const unsigned char*)random;
            unsigned distinto1=0,distinto2=0;
            for(unsigned j=0;j<16;++j){distinto1|=p[j]^((unsigned char*)alea)[j];distinto2|=p[j]^((unsigned char*)alea2)[j];}
            if(!distinto1||!distinto2)erro=65;
        }
    }else if(random||(vistos&(1ULL<<25)))erro=66;
    static const char caminho[]="furya-fixture.txt", ausente[]="furya-nao-existe";
    static const char esperado[]="Furya OS: arquivo de teste.\n";
    unsigned char a[sizeof esperado],b[5];
    u64 st[18]={0};
    long fd1=syscall3(257,(u64)-100,(u64)caminho,0x80000);
    long fd2=syscall3(257,(u64)-100,(u64)caminho,0);
    if(fd1<3 || fd2<3 || fd1==fd2) syscall3(60,28,0,0);
    if(syscall3(0,fd1,(u64)a,5)!=5 || syscall3(0,fd2,(u64)b,5)!=5) erro=29;
    for(unsigned i=0;i<5;++i)if(a[i]!=b[i] || a[i]!=(unsigned char)esperado[i]) erro=30;
    if(syscall3(5,fd1,(u64)st,0)!=0 || st[6]!=sizeof esperado-1 || (st[3]&0xf000)!=0x8000) erro=31;
    if(syscall3(8,fd1,0,0)!=0 || syscall3(0,fd1,(u64)a,sizeof esperado-1)!=(long)sizeof esperado-1) erro=32;
    for(unsigned i=0;i<sizeof esperado-1;++i)if(a[i]!=(unsigned char)esperado[i]) erro=33;
    if(syscall3(0,fd1,(u64)a,1)!=0 || syscall3(8,fd1,0,0)!=0) erro=34;
    if(syscall3(0,fd1,0x100000,1)!=-14 || syscall3(0,fd1,(u64)a,1)!=1 || a[0]!=(unsigned char)esperado[0]) erro=35;
    if(syscall3(3,fd1,0,0)!=0 || syscall3(3,fd2,0,0)!=0 ||
       syscall3(0,fd1,(u64)a,1)!=-9 || syscall3(257,(u64)-100,(u64)ausente,0)!=-2) erro=36;
    int pipefd[2]={-1,-1};
    struct {int fd; short eventos,reventos;} pol={0,1,0};
    if(syscall3(293,(u64)pipefd,0x80800,0)!=0) syscall3(60,37,0,0);
    pol.fd=pipefd[0];
    if(syscall3(0,pipefd[0],(u64)a,1)!=-11) erro=38;
    if(syscall3(7,(u64)&pol,1,0)!=0 || pol.reventos) erro=39;
    if(syscall3(1,pipefd[1],(u64)esperado,5)!=5) erro=40;
    if(syscall3(7,(u64)&pol,1,0)!=1 || !(pol.reventos&1)) erro=41;
    if(syscall3(0,pipefd[0],(u64)a,5)!=5) erro=42;
    for(unsigned i=0;i<5;++i)if(a[i]!=(unsigned char)esperado[i]) erro=43;
    if(syscall3(3,pipefd[1],0,0)!=0) erro=44;
    if(syscall3(7,(u64)&pol,1,0)!=1 || !(pol.reventos&0x10)) erro=45;
    if(syscall3(0,pipefd[0],(u64)a,1)!=0 || syscall3(3,pipefd[0],0,0)!=0) erro=46;
    return (int)erro;
}
