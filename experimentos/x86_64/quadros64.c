/* Alocador físico inicial: reserva 16 MiB de RAM tipo 1 do Multiboot.
 * Estado separado por chamada; sem libc e sem pressupor RAM física acima de 1 GiB. */
typedef __UINT64_TYPE__ u64;
typedef unsigned char byte;
#define BASE 0x1000000ULL
#define LIMITE 0x2000000ULL
#define NUM 4096ULL
struct quadros64 { u64 livres; u64 bits[64]; };

static u64 ler(const byte *p, unsigned n)
{
    u64 v=0;
    for(unsigned i=0;i<n;++i) v|=(u64)p[i]<<(8*i);
    return v;
}

static int mapa_valido(const byte *p,u64 n)
{
    int contem=0;
    if(!p || n<24 || n>4096) return 0;
    for(u64 i=0;i<n;) {
        if(n-i<4) return 0;
        u64 tam=ler(p+i,4);
        if(tam<20 || tam>n-i-4) return 0;
        u64 base=ler(p+i+4,8), len=ler(p+i+12,8), tipo=ler(p+i+20,4);
        if(len>(~(u64)0)-base) return 0;
        u64 fim=base+len;
        if(tipo==1 && base<=BASE && fim>=LIMITE) contem=1;
        if(tipo!=1 && len && base<LIMITE && fim>BASE) return 0;
        i+=4+tam;
    }
    return contem;
}

/* 0=init(mapa,tamanho); 1=alocar; 2=liberar(endereço); 3=livres.
 * Init inválido não modifica o estado. 0 indica falha da operação. */
__attribute__((section(".text.entrada64"),used))
u64 quadros64(unsigned op, struct quadros64 *s, u64 a, u64 b)
{
    if(!s) return 0;
    if(op==0) {
        if(!mapa_valido((const byte *)a,b)) return 0;
        for(unsigned i=0;i<64;++i)s->bits[i]=0;
        s->livres=NUM;
        return 1;
    }
    if(s->livres>NUM) return 0;
    if(op==3) return s->livres;
    if(op==1) {
        if(!s->livres) return 0;
        for(unsigned i=0;i<64;++i) {
            u64 disp=~s->bits[i];
            if(!disp) continue;
            unsigned j=(unsigned)__builtin_ctzll(disp);
            s->bits[i]|=1ULL<<j;
            --s->livres;
            return BASE+(i*64ULL+j)*4096;
        }
        return 0;
    }
    if(op==2) {
        if(a<BASE || a>=LIMITE || (a&4095)) return 0;
        u64 idx=(a-BASE)/4096, mask=1ULL<<(idx%64);
        if(!(s->bits[idx/64]&mask)) return 0;
        s->bits[idx/64]&=~mask;
        ++s->livres;
        return 1;
    }
    return 0;
}
