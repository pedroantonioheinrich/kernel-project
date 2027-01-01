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
__attribute__((noreturn,used,section(".text.entrada64")))
void _start(void){
    u64 erro=0;
    for(unsigned i=0;i<1024;++i)if(dados[i])erro=1;
    if(inicial!=0xabc || segunda(inicial)!=0x100000abcULL)erro=2;
    dados[0]=segunda(1);dados[1023]=segunda(2);
    if(dados[0]!=0x100000001ULL || dados[1023]!=0x100000002ULL)erro=3;
    if(sys(39,0,0,0)<=0)erro=4;
    if(sys(1,1,(u64)mensagem,sizeof mensagem-1)!=(long)sizeof mensagem-1)erro=5;
    sys(60,erro,0,0);
    for(;;)__asm__ volatile("ud2");
}
