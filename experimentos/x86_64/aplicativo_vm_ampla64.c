/* ELF com segmentos em PDEs diferentes e BSS que cruza outra PDE.
 * Mesmo binário corre no Nobara e no laboratório Furya. */
typedef __UINT64_TYPE__ u64;
typedef unsigned char byte;
static volatile byte dados[0x200000+8192];
__attribute__((section(".data.inicial"))) static volatile u64 inicio=0xfeedface;
static const char aviso[]="FURYA64: VM AMPLA 12 MIB BSS E MMAP CRUZAM PDE OK\n";
struct pagina_ro {byte antes[4080];char texto[80];byte depois[32];};
__attribute__((section(".rodata.cruzada"))) static const struct pagina_ro cruzada={
    .texto="FURYA64: BUFFER RO CONTIGUO ATRAVESSOU LIMITE PDE OK\n"
};
static inline long sys6(u64 n,u64 a,u64 b,u64 d,u64 e,u64 f,u64 g){
    register u64 rax __asm__("rax")=n;
    register u64 r10 __asm__("r10")=e;
    register u64 r8 __asm__("r8")=f;
    register u64 r9 __asm__("r9")=g;
    __asm__ volatile("syscall":"+a"(rax):"D"(a),"S"(b),"d"(d),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory","cc");
    return (long)rax;
}
static inline long sys(u64 n,u64 a,u64 b,u64 d){return sys6(n,a,b,d,0,0,0);}
__attribute__((noinline,section(".text.alta"))) static u64 alta(u64 x){
    return sys(39,0,0,0)>0?x+1:0;
}
__attribute__((noreturn,used,section(".text.entrada64"))) void _start(void){
    u64 erro=0;
    if(inicio!=0xfeedface||alta(inicio)!=0xfeedfacf)erro=1;
    if(dados[0]||dados[sizeof dados-1])erro=2;
    const char *ro=cruzada.texto;
    u64 rlen=sizeof("FURYA64: BUFFER RO CONTIGUO ATRAVESSOU LIMITE PDE OK\n")-1;
    if(sys(1,1,(u64)ro,rlen)!=(long)rlen)erro=3;
    u64 borda=((u64)dados+0x200000)&~0x1fffffULL;
    volatile byte *du=(volatile byte*)(borda-16);
    if((u64)du<(u64)dados||(u64)du+32>(u64)dados+sizeof dados)erro=4;
    else{
        for(unsigned j=0;j<32;++j)if(du[j])erro=5;
        for(unsigned j=0;j<32;++j)du[j]=(byte)(0x30+j);
        for(unsigned j=0;j<32;++j)if(du[j]!=(byte)(0x30+j))erro=6;
    }
    dados[0]=77;dados[sizeof dados-1]=91;
    if(dados[0]!=77||dados[sizeof dados-1]!=91)erro=7;
    const u64 N=0x200000+8192;
    long m=sys6(9,0,N,3,0x22,(u64)-1,0);
    if(m<0)sys(60,8,0,0);
    volatile byte *p=(volatile byte*)m;
    u64 fronteira=((u64)p+0x200000)&~0x1fffffULL;
    volatile byte *q=(volatile byte*)(fronteira-16);
    if((u64)q<(u64)p||(u64)q+32>(u64)p+N)erro=9;
    else{
        for(unsigned j=0;j<32;++j)if(q[j])erro=10;
        for(unsigned j=0;j<32;++j)q[j]=(byte)(j+1);
        for(unsigned j=0;j<32;++j)if(q[j]!=(byte)(j+1))erro=11;
        /* Duas páginas atravessando uma PDE, proteção e restauração. */
        if(sys(10,fronteira-4096,8192,1)!=0)erro=12;
        if(sys(158,0x1003,(u64)q,0)!=-14)erro=13;
        if(sys(10,fronteira-4096,8192,3)!=0)erro=14;
        q[0]=99;
        if(q[0]!=99)erro=15;
    }
    p[0]=31;p[N-1]=59;
    if(p[0]!=31||p[N-1]!=59)erro=16;
    if(sys(11,(u64)p,N,0)!=0)erro=17;
    m=sys6(9,0,N,3,0x22,(u64)-1,0);
    if(m<0)sys(60,18,0,0);
    p=(volatile byte*)m;
    if(p[0]||p[N-1])erro=19;
    if(sys(11,(u64)p,N,0)!=0)erro=20;
    if(sys(1,1,(u64)aviso,sizeof aviso-1)!=(long)sizeof aviso-1)erro=21;
    sys(60,erro,0,0);
    for(;;)__asm__ volatile("ud2");
}

/* Os entrypoints negativos só executam no QEMU. */
static const char alerta[]="FURYA64: VM AMPLA PROVA DE GUARDA OU PROTECAO HW\n";
__attribute__((noreturn,used))
void furya_vm_guard(void){
    sys(1,1,(u64)alerta,sizeof alerta-1);
    __asm__ volatile("mov (%0),%%rax"::"r"(0xffd000ULL):"rax","memory");
    sys(60,22,0,0);
    for(;;)__asm__ volatile("ud2");
}
__attribute__((noreturn,used))
void furya_vm_nx(void){
    sys(1,1,(u64)alerta,sizeof alerta-1);
    __asm__ volatile("jmp *%0"::"r"(0xa00000ULL):"memory");
    __builtin_unreachable();
}
__attribute__((noreturn,used))
void furya_vm_ro(void){
    sys(1,1,(u64)alerta,sizeof alerta-1);
    __asm__ volatile("movb $0,(%0)"::"r"(0x600000ULL):"memory");
    sys(60,23,0,0);
    for(;;)__asm__ volatile("ud2");
}
