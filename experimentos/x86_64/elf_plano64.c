/* Planejador ELF64 estático/PIE. Não faz mapeamentos nem executa PT_INTERP.
 * Saída transacional: plano inalterado se a validação falhar.
 * Janela de imagem de laboratório de 4 MiB..~6 MiB (480 páginas).
 */
typedef __UINT64_TYPE__ u64;
typedef __UINT32_TYPE__ u32;
typedef unsigned char byte;
#define BASE 0x400000ULL
#define PAG 4096ULL
#define NP 480U
#define MAX_SEG 16U
#define LIM (BASE+PAG*NP)
struct segmento64 {u64 va,off,arq,mem,flags;};
struct plano64 {
    u64 entrada,phdr,phnum,phent,topo,bias,interp_off,interp_len,dinamico,tls_va,tls_arq,tls_mem,tls_alin,relro_va,relro_mem,nseg,npag;
    struct segmento64 seg[MAX_SEG];
    byte permissoes[NP];
};
_Static_assert(sizeof(struct plano64)==1256,"ABI plano64");
_Static_assert(__builtin_offsetof(struct plano64,permissoes)==776,"ABI permissoes");
_Static_assert(__builtin_offsetof(struct plano64,seg)==136,"ABI segmentos");
static u64 ler(const byte *p,unsigned n){
    u64 v=0; for(unsigned i=0;i<n;++i)v|=(u64)p[i]<<(8*i); return v;
}
static int intervalo(u64 off,u64 size,u64 limite){return off<=limite && size<=limite-off;}
static int pot2(u64 a){return a && !(a&(a-1));}
static int na_imagem(u64 va,u64 len){return va>=BASE && va<LIM && len && len<=LIM-va;}

__attribute__((used,section(".text.entrada64")))
int elf_plano64(const byte *f,u64 n,u64 bias,struct plano64 *saida)
{
    if(!f || !saida || n<64 || ler(f,4)!=0x464c457f || f[4]!=2 || f[5]!=1 || f[6]!=1 ||
       ler(f+18,2)!=62 || ler(f+20,4)!=1 || ler(f+52,2)!=64 || ler(f+54,2)!=56) return -1;
    u64 tipo=ler(f+16,2), phoff=ler(f+32,8), phnum=ler(f+56,2), entry=ler(f+24,8);
    if((tipo!=2 && tipo!=3) || (tipo==2 && bias) || (tipo==3 && ((bias&4095)||bias<BASE)) ||
       entry>~(u64)0-bias || !phnum || phnum>32 || phoff<64 || !intervalo(phoff,phnum*56,n))return -2;
    struct plano64 p;
    for(u64 j=0;j<sizeof p;++j)((byte *)&p)[j]=0;
    p.entrada=entry+bias;p.phnum=phnum;p.phent=56;p.bias=bias;
    int entrada_ok=0;
    u64 dyn_mem=0;
    for(u64 i=0;i<phnum;++i){
        const byte *h=f+phoff+i*56;
        u64 t=ler(h,4), flags=ler(h+4,4),off=ler(h+8,8),v=ler(h+16,8),arq=ler(h+32,8),mem=ler(h+40,8),al=ler(h+48,8);
        if(t==0)continue;
        if(t==0x6474e551){if(flags&1)return -3;continue;} /* GNU_STACK não executável */
        if(arq>mem || !intervalo(off,arq,n) || v>~(u64)0-bias)return -4;
        u64 va=v+bias;
        if(t==3){ /* PT_INTERP: apenas metadado, não carrega. */
            if(p.interp_len || arq<2 || arq>256 || f[off]!='/' || f[off+arq-1]!=0)return -5;
            for(u64 j=0;j+1<arq;++j)if(!f[off+j])return -5;
            p.interp_off=off;p.interp_len=arq;continue;
        }
        if(t==2){if(p.dinamico || !na_imagem(va,mem))return -5;p.dinamico=va;dyn_mem=mem;continue;}
        if(t==7){if(p.tls_mem || !na_imagem(va,mem) || (al>1&&!pot2(al)))return -5;p.tls_va=va;p.tls_arq=arq;p.tls_mem=mem;p.tls_alin=al;continue;}
        if(t==0x6474e552){if(p.relro_mem || !na_imagem(va,mem))return -5;p.relro_va=va;p.relro_mem=mem;continue;}
        if(t==4 || t==6 || t==0x6474e550 || t==0x6474e553)continue; /* Nota, PHDR, EH frame, GNU property */
        if(t!=1)return -6;
        if(!na_imagem(va,mem) || p.nseg>=MAX_SEG || !(flags&4) || (flags&~7ULL) || (flags&3)==3 ||
           (al>1 && (!pot2(al) || al>0x200000 || ((off^va)&(al-1)))))return -7;
        for(u64 j=0;j<p.nseg;++j){
            const struct segmento64 *s=&p.seg[j];
            if(va<s->va+s->mem && va+mem>s->va)return -8;
        }
        for(u64 j=(va-BASE)/PAG;j<=(va+mem-1-BASE)/PAG;++j){
            if(p.permissoes[j] && p.permissoes[j]!=flags)return -9;
            if(!p.permissoes[j]){p.permissoes[j]=(byte)flags;++p.npag;}
        }
        p.seg[p.nseg++]=(struct segmento64){va,off,arq,mem,flags};
        if(va+mem>p.topo)p.topo=va+mem;
        if((flags&1) && p.entrada>=va && p.entrada-va<arq)entrada_ok=1;
        if(phoff>=off && intervalo(phoff-off,phnum*56,arq))p.phdr=va+(phoff-off);
    }
    if(!p.nseg || !entrada_ok || !p.phdr)return -10;
    /* Metadados que referenciam memória precisam pertencer a algum PT_LOAD. */
    u64 meta_va[3]={p.dinamico,p.tls_va,p.relro_va},meta_mem[3]={dyn_mem,p.tls_mem,p.relro_mem};
    for(unsigned i=0;i<3;++i)if(meta_mem[i]){
        int ok=0;
        for(u64 j=0;j<p.nseg;++j)if(meta_va[i]>=p.seg[j].va &&
            intervalo(meta_va[i]-p.seg[j].va,meta_mem[i],p.seg[j].mem)){ok=1;break;}
        if(!ok)return -11;
    }
    p.topo=(p.topo+PAG-1)&~(PAG-1);
    for(u64 j=0;j<sizeof p;++j)((byte *)saida)[j]=((const byte *)&p)[j];
    return 0;
}
