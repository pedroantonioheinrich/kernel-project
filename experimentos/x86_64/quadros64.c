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

static int intervalo_valido(const byte *p,u64 n,u64 inicio,u64 limite)
{
    int contem=0;
    if(!p || n<24 || n>4096 || inicio>=limite) return 0;
    for(u64 i=0;i<n;) {
        if(n-i<4) return 0;
        u64 tam=ler(p+i,4);
        if(tam<20 || tam>n-i-4) return 0;
        u64 base=ler(p+i+4,8), len=ler(p+i+12,8), tipo=ler(p+i+20,4);
        if(len>(~(u64)0)-base) return 0;
        u64 fim=base+len;
        if(tipo==1 && base<=inicio && fim>=limite) contem=1;
        if(tipo!=1 && len && base<limite && fim>inicio) return 0;
        i+=4+tam;
    }
    return contem;
}

/* Estrutura interna, preenchida pela camada que valida ponteiros Multiboot.
 * A fonte nunca coincide com kernel, tabelas, pool de quadros ou destino. */
struct modulo64 {u64 mapa,tamanho,inicio,fim,kernel_fim,descritor,mbi,mapa_phys;};
static int modulo_valido(const struct modulo64 *m)
{
    if(!m || m->kernel_fim<0x100000 || m->kernel_fim>=0x200000 ||
       m->inicio<m->kernel_fim || (m->inicio&4095) || m->fim<=m->inicio ||
       m->fim>BASE || m->fim-m->inicio<64 || m->fim-m->inicio>0x800000 ||
       m->descritor<0x1000 || m->descritor>0x9eff0 ||
       m->mbi<0x1000 || m->mbi>0x9ef00 ||
       !m->mapa || m->mapa_phys<0x1000 || m->mapa_phys>0x9f000 || m->tamanho>0x9f000-m->mapa_phys ||
       m->tamanho<24 || m->tamanho>4096) return 0;
    /* MBI, descritor e mapa não podem se sobrepor entre si. */
    if((m->descritor<m->mbi+116 && m->mbi<m->descritor+16) ||
       (m->mapa_phys<m->mbi+116 && m->mbi<m->mapa_phys+m->tamanho) ||
       (m->mapa_phys<m->descritor+16 && m->descritor<m->mapa_phys+m->tamanho))return 0;
    const byte *p=(const byte *)m->mapa;
    return intervalo_valido(p,m->tamanho,m->mbi,m->mbi+116) &&
           intervalo_valido(p,m->tamanho,m->descritor,m->descritor+16) &&
           intervalo_valido(p,m->tamanho,m->mapa_phys,m->mapa_phys+m->tamanho) &&
           intervalo_valido(p,m->tamanho,m->inicio,m->fim) &&
           intervalo_valido(p,m->tamanho,0x2000000,0x2800000);
}

/* 0=init(mapa,tamanho); 1=alocar; 2=liberar(endereço); 3=livres.
 * Init inválido não modifica o estado. 0 indica falha da operação. */
__attribute__((section(".text.entrada64"),used))
u64 quadros64(unsigned op, struct quadros64 *s, u64 a, u64 b)
{
    if(!s) return 0;
    if(op==0) {
        if(!intervalo_valido((const byte *)a,b,BASE,LIMITE)) return 0;
        for(unsigned i=0;i<64;++i)s->bits[i]=0;
        s->livres=NUM;
        return 1;
    }
    if(op==4) return modulo_valido((const struct modulo64 *)a);
    if(op==5) return intervalo_valido((const byte *)a,b,0x2000000,0x2800000);
    if(op==6) return intervalo_valido((const byte *)a,b,0x2800000,0x3000000);
    if(op==7) return intervalo_valido((const byte *)a,b,0x3000000,0x3c00000);
    if(op==8) return intervalo_valido((const byte *)a,b,0x200000,0x213000);
    if(op==9) return intervalo_valido((const byte *)a,b,0x213000,0x217000);
    if(op==10) return intervalo_valido((const byte *)a,b,0x217000,0x21d000);
    if(op==11) return intervalo_valido((const byte *)a,b,0x21d000,0x225000);
    if(op==12) return intervalo_valido((const byte *)a,b,0x225000,0x227000);
    if(op==13) return intervalo_valido((const byte *)a,b,0x227000,0x234000);
    if(op==14) return intervalo_valido((const byte *)a,b,0x234000,0x23c000);
    if(op==15) return intervalo_valido((const byte *)a,b,0x23c000,0x240000);
    if(op==16) return intervalo_valido((const byte *)a,b,0x240000,0x243000);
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
