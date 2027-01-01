/* Este ELF tem PT_INTERP e DT_NEEDED reais. Sem libc. */
typedef __UINT64_TYPE__ u64;
extern volatile u64 furya_demo_valor;
extern u64 furya_demo_soma(u64);
static const char mensagem[]="FURYA64: PT_INTERP EXECUTOU APLICATIVO COM BIBLIOTECA SEPARADA OK\n";
static const char * const volatile texto __attribute__((section(".data.rel.ro")))=mensagem;
static long sys3(u64 n,u64 a,u64 b,u64 d){
    register u64 rax __asm__("rax")=n;
    __asm__ volatile("syscall":"+a"(rax):"D"(a),"S"(b),"d"(d):"rcx","r11","memory","cc");
    return (long)rax;
}
__attribute__((used))
int furya_linux_main(u64 argc,const char *const *argv,const char *const *envp,const u64 *auxv){
    u64 base=0,entry=0;
    if(argc!=1 || !argv[0] || argv[1] || envp!=argv+2)return 31;
    for(unsigned i=0;i<64 && auxv[i*2];++i){
        if(auxv[i*2]==7)base=auxv[i*2+1];
        if(auxv[i*2]==9)entry=auxv[i*2+1];
    }
    if(!base || !entry || base==entry || texto!=mensagem)return 32;
    if(furya_demo_valor!=0x700 || furya_demo_soma(1)!=0x708)return 33;
    ++furya_demo_valor;
    if(furya_demo_soma(1)!=0x709)return 34;
    --furya_demo_valor;
    if(sys3(158,0x1003,(u64)&texto,0)!=-14)return 35;
    if(sys3(1,1,(u64)texto,sizeof mensagem-1)!=(long)sizeof mensagem-1)return 36;
    return 0;
}
