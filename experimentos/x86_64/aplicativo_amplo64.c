/* ELF64 com código em duas páginas, rodata independente e BSS > 8 KiB. */
typedef __UINT64_TYPE__ u64;
static volatile u64 dados[1024];
__attribute__((section(".data.inicial"))) static volatile u64 inicial=0xabc;
static const char mensagem[]="FURYA64: ELF64 MULTIPAGINA RX R RW E BSS EXECUTADO OK\n";
__attribute__((noinline,section(".text.segunda")))
static u64 segunda(u64 x){
    register u64 rax __asm__("rax")=39;
    __asm__ volatile("syscall":"+a"(rax)::"rcx","r11","memory","cc");
    return ((long)rax>0)?x+0x100000000ULL:0;
}
static inline long sys(u64 n,u64 a,u64 b,u64 d){
    register u64 rax __asm__("rax")=n;
    __asm__ volatile("syscall":"+a"(rax):"D"(a),"S"(b),"d"(d):"rcx","r11","memory","cc");
    return (long)rax;
}
__attribute__((used))
int furya_amplo_prova(void){
    u64 erro=0;
    for(unsigned i=0;i<1024;++i)if(dados[i])erro=1;
    if(inicial!=0xabc || segunda(inicial)!=0x100000abcULL)erro=2;
    dados[0]=segunda(1);dados[1023]=segunda(2);
    if(dados[0]!=0x100000001ULL || dados[1023]!=0x100000002ULL)erro=3;
    if(sys(39,0,0,0)<=0)erro=4;
    if(sys(1,1,(u64)mensagem,sizeof mensagem-1)!=(long)sizeof mensagem-1)erro=5;
    return (int)erro;
}

/* Simula um processo que termina sem liberacao voluntaria dos recursos. */
static inline long sys6(u64 n,u64 a,u64 b,u64 d,u64 e,u64 f,u64 g){
    register u64 rax __asm__("rax")=n;
    register u64 r10 __asm__("r10")=e;
    register u64 r8 __asm__("r8")=f;
    register u64 r9 __asm__("r9")=g;
    __asm__ volatile("syscall":"+a"(rax):"D"(a),"S"(b),"d"(d),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory","cc");
    return (long)rax;
}
int furya_amplo_vazamentos(void){
    static const char caminho[]="furya-fixture.txt";
    static const char aviso[]="FURYA64: PROCESSO TERMINA COM RECURSOS ABERTOS OK\n";
    int pp[2]={-1,-1};
    long m=sys6(9,0,8192,3,0x22,(u64)-1,0);
    if(m<=0)return 48;
    volatile u64 *v=(volatile u64 *)m;
    v[0]=0x12345;v[512]=0x67890;
    long base=sys(12,0,0,0);
    if(base<=0 || sys(12,(u64)base+4096,0,0)!=base+4096)return 49;
    *(volatile u64 *)base=0xabcdef;
    if(sys(293,(u64)pp,0x80800,0)!=0)return 50;
    if(sys(257,(u64)-100,(u64)caminho,0)<3)return 51;
    if(sys(1,pp[1],(u64)aviso,5)!=5)return 52;
    if(sys(158,0x1002,(u64)m,0)!=0)return 53;
    if(sys(1,1,(u64)aviso,sizeof aviso-1)!=(long)sizeof aviso-1)return 54;
    return 0;
}
