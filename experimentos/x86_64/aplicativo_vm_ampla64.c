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
static int mmap_arquivo(int convidado){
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
    if(convidado){
        /* A reserva usada pelo ld.so pode exceder o EOF. O final
         * parcial é legível e zero; página toda além continua inacessível. */
        long c=sys6(9,0,8192,1,2,fd,arredondado-4096);
        if(c<0)return 55;
        volatile byte *g=(volatile byte*)c;
        for(unsigned j=0;j<4096;++j)if(g[j]!=p[arredondado-4096+j])return 56;
        byte resid[2]={9,9};
        if(sys(27,c,8192,(u64)resid)||resid[0]!=1||resid[1]!=0||
           sys(1,1,c+4096,1)!=-14||sys(10,c,8192,3)||
           sys(1,1,c+4096,1)!=-14||sys(28,c+4096,4096,4)!=-22)return 57;
        if(sys6(9,0,4096,1,2,fd,arredondado)!=-22||
           sys6(9,c+4096,4096,3,0x100022,(u64)-1,0)!=-17||
           sys6(9,c+4096,4096,3,0x32,(u64)-1,0)!=c+4096||
           sys(27,c,8192,(u64)resid)||resid[0]!=1||resid[1]!=1||g[4096])return 57;
        g[4096]=42;if(g[4096]!=42||sys(11,c,8192,0))return 57;
        static const char cauda[]="FURYA64: MMAP EOF RESERVA GUARDA FIXED ANONIMO OK\n";
        if(sys(1,1,(u64)cauda,sizeof cauda-1)!=(long)sizeof cauda-1)return 57;
    }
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
static int provar_modulo(int convidado){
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
    /* No host Debian a cópia original vem de multiarch; no guest
     * o alias Fedora continua obrigatório, sem fallback. */
    if(fd==-2&&!convidado)
        fd=sys(257,(u64)-100,(u64)"/lib/x86_64-linux-gnu/libc.so.6",0);
    if(fd<0||sys(0,fd,(u64)buf,1)!=1||buf[0]!=0x7f)return 77;
    if(sys(3,fd,0,0))return 78;
    if(convidado){
        static const char *const caminhos[]={
            "/lib/x86_64-linux-gnu/libc.so.6",
            "/usr/lib/x86_64-linux-gnu/libc.so.6"};
        for(unsigned i=0;i<2;++i){
            u64 outro[18];
            fd=sys(257,(u64)-100,(u64)caminhos[i],0);
            if(fd<0||sys(5,fd,(u64)outro,0)||outro[1]!=st[1]||
               outro[3]!=st[3]||outro[6]!=n||
               sys(0,fd,(u64)buf,1)!=1||buf[0]!=0x7f||
               sys(3,fd,0,0)||sys(257,(u64)-100,(u64)caminhos[i],1)!=-30)return 77;
        }
    }
    if(sys(11,m,n,0))return 78;
    /* O endereço físico supervisor do módulo nunca é buffer de usuário. */
    if(sys(1,1,0x2000000,1)!=-14)return 79;
    char linha[]="FURYA64: LIBC PRIVADA READ MMAP FNV 0000000000000000\n";
    const char digitos[]="0123456789abcdef";
    for(unsigned j=0;j<16;++j)linha[sizeof linha-18+j]=digitos[(hash>>(60-4*j))&15];
    if(sys(1,1,(u64)linha,sizeof linha-1)!=(long)sizeof linha-1)return 80;
    return 0;
}
static int vfs_igual(const byte *p,const char *q,unsigned limite){
    unsigned i=0;
    while(i<limite&&p[i]&&q[i]&&p[i]==(byte)q[i])++i;
    return i<limite&&p[i]==0&&q[i]==0;
}
static u64 vfs_le(const byte *p,unsigned n){
    u64 v=0;for(unsigned i=0;i<n;++i)v|=(u64)p[i]<<(i*8);return v;
}
static int provar_vfs(void){
    static const char *const nomes[]={".","..","sistema","programas","usuarios","dados","config","temporarios","volumes","compat"};
    static const char msg[]="FURYA64: VFS DIRETORIOS ALIASES COOKIES E PROTECAO OK\n";
    u64 st[18],outro[18],base=(u64)(unsigned)-100;
    byte buf[64];
    long raiz=sys(257,base,(u64)"/",0x90000);
    if(raiz<0)return 100;
    if(sys(5,raiz,(u64)st,0)||st[1]!=16||(st[3]&0xf000)!=0x4000)return 101;
    if(sys(217,raiz,(u64)buf,1)!=-22||sys(217,raiz,0x100000,64)!=-14)return 102;
    unsigned n=0;u64 cookie=0;
    for(unsigned rodada=0;rodada<20;++rodada){
        long r=sys(217,raiz,(u64)buf,sizeof buf);
        if(r<0||r>(long)sizeof buf)return 103;
        if(!r)break;
        for(unsigned i=0;i<(unsigned)r;){
            if((unsigned)r-i<20)return 104;
            unsigned rec=(unsigned)vfs_le(buf+i+16,2);
            if(rec<24||rec%8||rec>(unsigned)r-i||n>=sizeof nomes/sizeof nomes[0]||
               buf[i+18]!=4||!vfs_igual(buf+i+19,nomes[n],rec-19))return 105;
            u64 prox=vfs_le(buf+i+8,8);
            if(prox<=cookie)return 106;
            cookie=prox;++n;i+=rec;
        }
    }
    if(n!=sizeof nomes/sizeof nomes[0])return 107;
    if(sys(8,raiz,0,0)||sys(217,raiz,(u64)buf,24)!=24||!vfs_igual(buf+19,".",5))return 108;
    if(sys(0,raiz,(u64)buf,1)!=-21||sys6(17,raiz,(u64)buf,1,0,0,0)!=-21)return 109;
    if(sys(21,(u64)"/sistema",5,0)||sys(21,(u64)"/sistema",2,0)!=-13)return 110;
    long sistema=sys(257,raiz,(u64)"sistema",0x10000);
    if(sistema<0)return 111;
    long libs=sys(257,sistema,(u64)"bibliotecas",0x10000);
    if(libs<0||sys(5,libs,(u64)st,0)||st[1]!=18)return 112;
    long alias=sys(257,999,(u64)"/lib64",0x10000);
    if(alias<0||sys(5,alias,(u64)outro,0)||outro[1]!=st[1])return 113;
    if(sys6(262,libs,(u64)"libfurya-demo.so",(u64)st,0,0,0)||
       sys6(262,base,(u64)"/usr/lib64/libfurya-demo.so",(u64)outro,0,0,0)||
       st[1]!=2||outro[1]!=st[1]||outro[6]!=st[6])return 114;
    long lib=sys(257,raiz,(u64)"lib",0x10000);
    if(lib<0||sys(5,lib,(u64)outro,0)||outro[1]!=4||
       sys6(262,base,(u64)"/usr/lib",(u64)st,0,0,0)||st[1]!=outro[1])return 114;
    long multi=sys(257,lib,(u64)"x86_64-linux-gnu",0x10000);
    if(multi<0||sys(5,multi,(u64)outro,0)||outro[1]!=18||
       sys6(262,multi,(u64)"libfurya-demo.so",(u64)st,0,0,0)||st[1]!=2||
       sys6(262,base,(u64)"/usr/lib/x86_64-linux-gnu/libfurya-demo.so",(u64)outro,0,0,0)||
       st[1]!=outro[1]||st[3]!=outro[3]||st[6]!=outro[6]||
       sys(257,multi,(u64)"libfurya-demo.so",1)!=-30||
       sys(3,multi,0,0)||sys(3,lib,0,0))return 114;
    long f=sys(257,libs,(u64)"./libfurya-demo.so",0);
    if(f<0||sys(0,f,(u64)buf,4)!=4||buf[0]!=0x7f||buf[1]!='E')return 115;
    if(sys(257,f,(u64)"inexistente",0)!=-20||sys(257,999,(u64)"sistema",0)!=-9||
       sys(257,raiz,(u64)"../sistema",0)!=-13||sys(257,sistema,(u64)"../../sistema",0)!=-13||
       sys(257,raiz,(u64)"ausente/../sistema",0)!=-2||
       sys(257,libs,(u64)"libfurya-demo.so/",0)!=-20||
       sys(257,libs,(u64)"libfurya-demo.so",0x10000)!=-20||
       sys(257,libs,(u64)"libfurya-demo.so",1)!=-30)return 116;
    if(sys(3,f,0,0)||sys(3,alias,0,0)||sys(3,libs,0,0)||sys(3,sistema,0,0)||sys(3,raiz,0,0))return 117;
    if(sys(1,1,(u64)msg,sizeof msg-1)!=(long)sizeof msg-1)return 118;
    return 0;
}
#ifdef BRFS_PROVA
/* Montagem opcional real: não se confunde com os objetos fixos do ramfs. */
static int provar_brfs(void){
    const char pasta[]="/volumes/brfs/usuarios/sessao/documentos";
    const char nome[]="relatorio-de-testes-do-kernel.txt";
    const char atual[]="FURYA-BRFS3-ATUAL\n",antigo[]="FURYA-BRFS3-ANTIGO\n";
    u64 base=(u64)(unsigned)-100,st[18],outra[18];
    byte buf[128];
    long raiz=sys(257,base,(u64)"/volumes/brfs",0x10000);
    if(raiz==-2)return 0; /* disco ausente ou recusado mantém VFS nativa */
    if(raiz<0||sys(5,raiz,(u64)st,0)||st[1]!=31||st[3]!=0x416d)return 130;
    long d=sys(257,raiz,(u64)"usuarios/sessao/documentos",0x10000);
    if(d<0||sys(5,d,(u64)st,0)||st[3]!=0x416d)return 131;
    long n=sys(217,d,(u64)buf,sizeof buf),inode=0;
    if(n<0||n>(long)sizeof buf)return 132;
    unsigned achados=0;
    for(unsigned i=0;i<(unsigned)n;){
        if((unsigned)n-i<20)return 133;
        unsigned rec=(unsigned)vfs_le(buf+i+16,2);
        if(rec<24||rec%8||rec>(unsigned)n-i)return 133;
        if(buf[i+18]==8&&vfs_igual(buf+i+19,nome,rec-19)){
            inode=(long)vfs_le(buf+i,8);achados++;
        }
        i+=rec;
    }
    if(achados!=1||inode<32||sys(217,d,(u64)buf,sizeof buf)!=0)return 134;
    if(sys(8,d,0,0))return 135;
    if(sys6(262,d,(u64)nome,(u64)st,0,0,0)||st[1]!=(u64)inode||st[3]!=0x8124)return 136;
    if(sys6(262,base,(u64)pasta,(u64)outra,0,0,0)||outra[3]!=0x416d)return 137;
    if(sys(257,d,(u64)nome,1)!=-30)return 138;
    long f=sys(257,d,(u64)nome,0);
    if(f<0||sys(5,f,(u64)outra,0)||outra[1]!=st[1]||outra[6]!=st[6])return 139;
    if(st[6]!=sizeof atual-1&&st[6]!=sizeof antigo-1)return 140;
    if(sys6(17,f,(u64)buf,5,0,0,0)!=5||sys(8,f,0,1)!=0)return 141;
    if(sys(0,f,(u64)buf,st[6])!=(long)st[6])return 142;
    buf[st[6]]=0;
    int eh_atual=vfs_igual(buf,atual,sizeof buf),eh_antigo=vfs_igual(buf,antigo,sizeof buf);
    if(!eh_atual&&!eh_antigo)return 143;
    long mapa=sys6(9,0,4096,3,2,f,0);
    if(mapa<0)return 144;
    volatile byte *m=(volatile byte*)mapa;
    for(u64 i=0;i<st[6];++i)if(m[i]!=buf[i])return 145;
    for(u64 i=st[6];i<4096;++i)if(m[i])return 146;
    m[0]='X'; /* MAP_PRIVATE: altera só a cópia, o volume permanece íntegro. */
    if(sys6(17,f,(u64)buf,1,0,0,0)!=1||buf[0]!='F')return 147;
    if(sys(11,mapa,4096,0)||sys(3,f,0,0)||sys(3,d,0,0)||sys(3,raiz,0,0))return 148;
    static const char a[]="FURYA64: BRFS VFS ATUAL LEITURA GETDENTS STAT MMAP PRIVADO OK\n";
    static const char b[]="FURYA64: BRFS VFS ANTIGO LEITURA GETDENTS STAT MMAP PRIVADO OK\n";
    if(sys(1,1,(u64)(eh_atual?a:b),eh_atual?sizeof a-1:sizeof b-1)<0)return 149;
    return 0;
}
#endif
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
    int convidado=tid==55&&limites[0]==8192&&limites[1]==8192;
    if(convidado){
        int v=provar_vfs();if(v)erro=(u64)v;
        if(sys(1,1,0x240000,1)!=-14||sys(1,1,0x241000,1)!=-14)erro=156;
        if(sys(0x46590002,0,0,0)!=-38||sys(0x46590003,0,0,0)!=-38||sys(0x46590004,0,0,0)!=-38||sys(0x46590005,0,0,0)!=-38||sys(0x46590017,0,0,0)!=-38||sys(0x46590018,0,0,0)!=-38)erro=155;
#ifdef BRFS_PROVA
        int b=provar_brfs();if(b)erro=(u64)b;
#endif
    }
    int modulo=provar_modulo(convidado);
    if(modulo)erro=(u64)modulo;
    int arquivo=mmap_arquivo(convidado);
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
    if(convidado){
        u64 st0[18],st1[18];byte b=0;
        if(sys(5,0,(u64)st0,0)||sys(5,1,(u64)st1,0)||st0[3]!=(1000ULL<<32|0x2124)||
           st1[3]!=(1000ULL<<32|0x2092)||(unsigned)st0[4]!=1000||(unsigned)st1[4]!=1000||st0[1]==st1[1]||sys(5,2,0x100000,0)!=-14||
           sys(72,0,3,0)!=0||sys(72,1,3,0)!=1||sys(72,2,1,0)!=0||
           sys(8,1,0,1)!=-29||sys(0,0,(u64)&b,1)!=0)erro=150;
        long f=sys(257,(u64)(unsigned)-100,(u64)"/usuarios/sessao/documentos/furya-fixture.txt",0);
        if(f<0||sys6(221,f,0,0,2,0,0)||sys6(221,f,0,0,6,0,0)!=-22||
           sys6(221,f,(u64)-1,0,0,0,0)!=-22||sys(3,f,0,0)||
           sys6(221,f,0,0,0,0,0)!=-9)erro=151;
        if(sys(3,0,0,0)||sys(0,0,(u64)&b,1)!=-9||sys(5,0,(u64)st0,0)!=-9||
           sys(3,2,0,0)||sys(1,2,(u64)&b,1)!=-9||sys(72,2,3,0)!=-9)erro=152;
        static const char std_ok[]="FURYA64: STD FD FSTAT FCNTL CLOSE FADVISE E PROTECAO OK\n";
        if(sys(1,1,(u64)std_ok,sizeof std_ok-1)!=(long)sizeof std_ok-1)erro=153;
        if(sys(3,1,0,0)||sys(3,1,0,0)!=-9||sys(20,1,(u64)iov,3)!=-9||
           sys(1,1,(u64)&b,1)!=-9)erro=154;
    }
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

#ifdef BRFS_PROVA
__attribute__((noreturn,used))
void furya_vm_brfs_pf(void){
    static const char msg[]="FURYA64: TENTATIVA RING3 DE LER BRFS SUPERVISOR\n";
    sys(1,1,(u64)msg,sizeof msg-1);
#ifdef BRFS_COM_LIBC
    u64 endereco=0x2800000ULL;
#else
    u64 endereco=0x2000000ULL;
#endif
    __asm__ volatile("mov (%0),%%rax"::"r"(endereco):"rax","memory");
    sys(60,81,0,0);
    for(;;)__asm__ volatile("ud2");
}
#endif
