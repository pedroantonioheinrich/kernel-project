/* ELF64 estático, perfil mínimo do laboratório. Validação integral antes
 * de modificar as páginas de destino. Nenhuma dependência de libc. */
typedef __UINT64_TYPE__ u64;
typedef __UINT32_TYPE__ u32;
typedef __UINT16_TYPE__ u16;
typedef unsigned char byte;
#define PAGINA 4096UL
#define VA_CODIGO 0x400000UL
#define VA_DADOS  0x402000UL

static u64 ler(const byte *p, unsigned n)
{
    u64 v = 0;
    for (unsigned i=0; i<n; ++i) v |= (u64)p[i] << (8*i);
    return v;
}

static int intervalo(u64 off, u64 len, u64 limite)
{
    return off <= limite && len <= limite-off;
}

__attribute__((section(".text.entrada64"), used))
int carregar_elf64(const byte *f, u64 n, byte *codigo, byte *dados, u64 *entrada)
{
    if (!f || !codigo || !dados || !entrada || n < 64 ||
        ler(f,4)!=0x464c457f || f[4]!=2 || f[5]!=1 || f[6]!=1 ||
        ler(f+16,2)!=2 || ler(f+18,2)!=62 || ler(f+20,4)!=1 ||
        ler(f+52,2)!=64 || ler(f+54,2)!=56) return -1;
    u64 entry=ler(f+24,8), phoff=ler(f+32,8), phnum=ler(f+56,2);
    if (!phnum || phnum>16 || phoff<64 || !intervalo(phoff,phnum*56,n)) return -2;

    unsigned vistos=0;
    int entry_ok=0;
    for (u64 i=0; i<phnum; ++i) {
        const byte *p=f+phoff+i*56;
        u32 tipo=(u32)ler(p,4), flags=(u32)ler(p+4,4);
        if (tipo==0) continue;
        /* PT_INTERP, PT_DYNAMIC e demais formatos não são suportados. */
        if (tipo!=1) return -3;
        u64 off=ler(p+8,8), va=ler(p+16,8), arq=ler(p+32,8);
        u64 mem=ler(p+40,8), alin=ler(p+48,8);
        if (!mem || arq>mem || !intervalo(off,arq,n) ||
            (alin>1 && ((alin&(alin-1)) || ((off^va)&(alin-1))))) return -4;
        unsigned bit;
        if (flags==5 && va==VA_CODIGO && mem<=PAGINA) {
            bit=1;
            if (entry>=va && entry-va<arq) entry_ok=1;
        } else if (flags==6 && va==VA_DADOS && mem<=PAGINA) bit=2;
        else return -5; /* endereço fora do perfil, W+X ou permissões inválidas */
        if (vistos&bit) return -6;
        vistos|=bit;
    }
    if (vistos!=3 || !entry_ok) return -7;
    for (u64 j=0; j<PAGINA; ++j) {codigo[j]=0; dados[j]=0;}
    for (u64 i=0; i<phnum; ++i) {
        const byte *p=f+phoff+i*56;
        if (ler(p,4)!=1) continue;
        byte *d=(ler(p+16,8)==VA_CODIGO)?codigo:dados;
        u64 off=ler(p+8,8), arq=ler(p+32,8);
        for (u64 j=0; j<arq; ++j) d[j]=f[off+j];
    }
    *entrada=entry;
    return 0;
}
