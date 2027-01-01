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

__attribute__((used))
int furya_linux_main(u64 argc, const char *const *argv, const char *const *envp, const u64 *auxv)
{
    u64 erro=0;
    if(!argc || argc>1024 || !argv[0] || !argv[0][0] || argv[argc] || envp!=argv+argc+1) erro=23;
    u64 pagesz=0, phdr=0, phent=0, phnum=0, entry=0;
    for(unsigned i=0; i<128 && auxv[2*i]; ++i) {
        u64 tipo=auxv[2*i], valor=auxv[2*i+1];
        if(tipo==3) phdr=valor;
        if(tipo==4) phent=valor;
        if(tipo==5) phnum=valor;
        if(tipo==6) pagesz=valor;
        if(tipo==9) entry=valor;
    }
    if(pagesz!=4096 || phent!=56 || phnum!=2 || phdr!=0x400040 ||
       entry<0x400000 || entry>=0x401000 || *(const unsigned *)phdr!=1) erro=24;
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
    return (int)erro;
}
