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
static int mmap_arquivo(void){
    const char nome[]="libfurya-demo.so";
    const char msg[]="FURYA64: MMAP ARQUIVO PRIVADO OFFSET FIXED NOREPLACE CAUDA OK\n";
    u64 st[18];
    byte bloco[128];
    long fd=sys(257,(u64)(unsigned)-100,(u64)nome,0);
    if(fd<0)return 31;
    if(sys(5,fd,(u64)st,0)||st[6]<=4096||!(st[6]&4095))return 32;
    u64 st2[18];
    if(sys(21,(u64)nome,4,0)!=0||sys(21,(u64)"furya-nao-existe",0,0)!=-2)return 83;
    if(sys6(262,(u64)(unsigned)-100,(u64)nome,(u64)st2,0,0,0)||st2[6]!=st[6])return 84;
    if(sys6(262,fd,(u64)"",(u64)st2,0x1000,0,0)||st2[6]!=st[6])return 85;
    if(sys6(17,fd,(u64)bloco,5,4096,0,0)!=5||sys(8,fd,0,1)!=0)return 86;
    if(sys6(17,fd,0x100000,5,4096,0,0)!=-14||sys(8,fd,0,1)!=0)return 90;
    if(sys6(262,fd,(u64)"",0x100000,0x1000,0,0)!=-14)return 91;
    if(sys6(262,999,(u64)"",(u64)st2,0x1000,0,0)!=-9)return 92;
    u64 tamanho=st[6], arredondado=(tamanho+4095)&~4095ULL;
    long a=sys6(9,0,arredondado,1,0x1802,fd,0);
    if(a<0)return 33;
    volatile byte *p=(volatile byte*)a;
    for(unsigned j=0;j<5;++j)if(bloco[j]!=p[4096+j])return 87;
    if(sys(8,fd,0,1)!=0)return 34;
    for(u64 off=0;off<tamanho;){
        u64 n=tamanho-off;if(n>sizeof bloco)n=sizeof bloco;
        if(sys(0,fd,(u64)bloco,n)!=(long)n)return 35;
        for(u64 j=0;j<n;++j)if(p[off+j]!=bloco[j])return 36;
        off+=n;
    }
    for(u64 off=tamanho;off<arredondado;++off)if(p[off])return 37;
    long b=sys6(9,0,8192,0,0x22,(u64)-1,0);
    if(b<0)return 38;
    if(sys6(9,b,4096,1,0x100002,fd,4096)!=-17)return 39;
    if(sys6(9,b,4096,3,0x12,fd,4096)!=b)return 40;
    volatile byte *q=(volatile byte*)b;
    for(unsigned j=0;j<4096;++j)if(q[j]!=p[4096+j])return 41;
    byte original=q[0];q[0]^=0xff;
    if(q[0]!=(byte)(original^0xff)||p[4096]!=original)return 42;
    if(sys(8,fd,0,1)!=(long)tamanho)return 43;
    if(sys(11,b+4096,4096,0))return 44;
    if(sys6(9,b+4096,4096,1,0x100002,fd,0)!=b+4096)return 45;
    for(unsigned j=0;j<4096;++j)if(q[4096+j]!=p[j])return 46;
    if(sys6(9,b,4096,3,0x32,(u64)-1,0)!=b)return 47;
    for(unsigned j=0;j<4096;++j)if(q[j])return 48;
    if(sys6(9,0,4096,1,2,fd,1)!=-22)return 49;
    if(sys(3,fd,0,0))return 50;
    if(sys6(9,0,4096,1,2,fd,0)!=-9)return 51;
    if(q[4096]!=p[0])return 52; /* mapeamento sobrevive ao close */
    q=(volatile byte*)b;q[4095]='x';
    /* a página seguinte está ocupada, mas PROT_NONE para verificar nome incompleto. */
    if(sys(10,b+4096,4096,0)||sys(257,(u64)(unsigned)-100,b+4095,0)!=-14)return 93;
    if(sys(11,a,arredondado,0)||sys(11,b,8192,0))return 53;
    if(sys(1,1,(u64)msg,sizeof msg-1)!=(long)sizeof msg-1)return 54;
    return 0;
}
static int provar_modulo(void){
    const char nome[]="libc.so.6";
    long fd=sys(257,(u64)-100,(u64)nome,0);
    if(fd==-2)return 0;
    if(fd<0)return 70;
    u64 st[18];
    if(sys(5,fd,(u64)st,0)||st[6]<64||st[6]>0x400000)return 71;
    u64 n=st[6],hash=0xcbf29ce484222325ULL,hash2=hash;
    long m=sys6(9,0,n,3,2,fd,0);
    if(m<0)return 72;
    volatile byte *map=(volatile byte*)m;
    if(map[0]!=0x7f||map[1]!='E'||map[2]!='L'||map[3]!='F')return 73;
    byte buf[1024];
    for(u64 off=0;off<n;){
        u64 k=n-off;if(k>sizeof buf)k=sizeof buf;
        if(sys(0,fd,(u64)buf,k)!=(long)k)return 74;
        for(u64 j=0;j<k;++j){
            hash=(hash^buf[j])*0x100000001b3ULL;
            hash2=(hash2^map[off+j])*0x100000001b3ULL;
        }
        off+=k;
    }
    if(hash!=hash2||sys(0,fd,(u64)buf,1)!=0)return 75;
    if(sys(3,fd,0,0))return 76;
    map[0]=0;
    const char alias[]="/usr/lib64/libc.so.6";
    fd=sys(257,(u64)-100,(u64)alias,0);
    if(fd<0||sys(0,fd,(u64)buf,1)!=1||buf[0]!=0x7f)return 77;
    if(sys(3,fd,0,0)||sys(11,m,n,0))return 78;
    /* O endereço físico supervisor do módulo nunca é buffer de usuário. */
    if(sys(1,1,0x2000000,1)!=-14)return 79;
    char linha[]="FURYA64: LIBC PRIVADA READ MMAP FNV 0000000000000000\n";
    const char digitos[]="0123456789abcdef";
    for(unsigned j=0;j<16;++j)linha[sizeof linha-18+j]=digitos[(hash>>(60-4*j))&15];
    if(sys(1,1,(u64)linha,sizeof linha-1)!=(long)sizeof linha-1)return 80;
    return 0;
}
__attribute__((noreturn,used,section(".text.entrada64"))) void _start(void){
    u64 erro=0,simd=0;
    unsigned short cw=0;
    unsigned mxcsr=0;
    __asm__ volatile("fnstcw %0; stmxcsr %1":"=m"(cw),"=m"(mxcsr)::"memory");
    if(cw!=0x37f||mxcsr!=0x1f80)erro=55;
    u64 sentinel=0x0123456789abcdefULL;
    __asm__ volatile("movq %0,%%xmm15; paddq %%xmm15,%%xmm15"::"r"(sentinel):"memory");
    struct {long s,ns;} espera={0,20000000};
    if(sys(35,(u64)&espera,0,0))erro=56;
    __asm__ volatile("movq %%xmm15,%0":"=r"(simd)::"memory");
    if(simd!=sentinel*2)erro=57;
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
    /* Tipos int da ABI e consulta real do limite de pilha sem alterá-lo. */
    long tid=sys(186,0,0,0);u64 limites[2]={0,0};
    if(tid!=sys(39,0,0,0)||sys6(302,0,3,0,(u64)limites,0,0)||!limites[0]||limites[0]>limites[1])erro=88;
    if(sys(1,1,0x100000,1)!=-14)erro=89;
    int modulo=provar_modulo();
    if(modulo)erro=(u64)modulo;
    int arquivo=mmap_arquivo();
    if(arquivo)erro=(u64)arquivo;
    struct {u64 base,len;} iov[3]={{0x100000,0},{(u64)"FURYA64: WRITEV ",16},{(u64)"VETORES VALIDADOS OK\n",21}};
    if(sys(20,1,(u64)iov,3)!=37)erro=59;
    if(sys(20,999,(u64)iov,3)!=-9)erro=60;
    if(sys(20,1,0x100000,1)!=-14)erro=61;
    iov[0].len=1;
    if(sys(20,1,(u64)iov,3)!=-14)erro=62;
    static const char fpu_ok[]="FURYA64: FPU SSE2 ESTADO PRESERVADO SYSCALL PIT OK\n";
    if(sys(1,1,(u64)fpu_ok,sizeof fpu_ok-1)!=(long)sizeof fpu_ok-1)erro=58;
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

__attribute__((noreturn,used))
void furya_vm_modulo_pf(void){
    static const char msg[]="FURYA64: TENTATIVA RING3 DE LER MODULO SUPERVISOR\n";
    sys(1,1,(u64)msg,sizeof msg-1);
    __asm__ volatile("mov (%0),%%rax"::"r"(0x2000000ULL):"rax","memory");
    sys(60,81,0,0);
    for(;;)__asm__ volatile("ud2");
}
