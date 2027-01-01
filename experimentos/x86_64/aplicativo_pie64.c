/* Módulo ET_DYN próprio, sem libc, sem imports. O mesmo arquivo é carregado
 * por ctypes/dlopen no Linux e pelo perfil PIE controlado no Furya. */
typedef __UINT64_TYPE__ u64;
static const char mensagem[]="FURYA64: PIE ET_DYN RELOCADO E EXECUTADO OK\n";
static volatile u64 dado=0x123456789ULL;
static const char * const volatile texto_relocado __attribute__((section(".data.rel.ro"))) = mensagem;
static volatile u64 * volatile dado_relocado=&dado;

__attribute__((visibility("default"),noinline))
u64 furya_pie_prova(void)
{
    if(texto_relocado!=mensagem || dado_relocado!=&dado || *dado_relocado!=0x123456789ULL)
        return 0;
    return *dado_relocado+0x42;
}

static inline long sys(u64 n,u64 a,u64 b,u64 d)
{
    register u64 rax __asm__("rax")=n;
    __asm__ volatile("syscall":"+a"(rax):"D"(a),"S"(b),"d"(d):"rcx","r11","memory","cc");
    return (long)rax;
}
__attribute__((visibility("hidden"),noreturn,used))
void furya_pie_entrada(void)
{
    u64 erro=0;
    if(furya_pie_prova()!=0x1234567cbULL)erro=1;
    *dado_relocado+=1;
    if(dado!=0x12345678aULL)erro=2;
    *dado_relocado-=1;
    if(sys(39,0,0,0)<=0)erro=3;
    /* O kernel não pode escrever nem mesmo via syscall em página RELRO. */
    if(sys(158,0x1003,(u64)&texto_relocado,0)!=-14)erro=4;
    if(sys(1,1,(u64)texto_relocado,sizeof mensagem-1)!=(long)sizeof mensagem-1)erro=5;
    sys(60,erro,0,0);
    for(;;)__asm__ volatile("ud2");
}

/* A variante de teste do núcleo usa outro entrypoint no mesmo código.
 * Deve gerar #PF de escrita de usuário na página RELRO efetivamente protegida. */
__attribute__((visibility("hidden"),noreturn,used))
void furya_pie_falta(void)
{
    static const char aviso[]="FURYA64: PIE TENTA ESCREVER EM RELRO\n";
    if(furya_pie_prova()!=0x1234567cbULL)sys(60,6,0,0);
    if(sys(1,1,(u64)aviso,sizeof aviso-1)!=(long)sizeof aviso-1)sys(60,7,0,0);
    __asm__ volatile("movq $0,(%0)"::"r"(&texto_relocado):"memory");
    sys(60,8,0,0);
    for(;;)__asm__ volatile("ud2");
}
