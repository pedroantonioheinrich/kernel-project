/* Planeja relocação de ET_DYN sem dependências. Nenhuma escrita na imagem:
 * valida toda a tabela antes de publicar destinos/valores e páginas RELRO. */
#include "elf_plano64.h"
#define MAX_RELOC 128U
struct alvo64 {u64 destino,valor;};
struct reloc64 {u64 quantidade,relro_inicio,relro_fim;struct alvo64 alvos[MAX_RELOC];};
_Static_assert(sizeof(struct reloc64)==2072,"ABI reloc64");

static u64 ler(const byte *p,unsigned n){
    u64 v=0;for(unsigned i=0;i<n;++i)v|=(u64)p[i]<<(8*i);return v;
}
static int faixa(u64 off,u64 len,u64 lim){return off<=lim && len<=lim-off;}
static int va_ok(u64 va,u64 n){return va>=BASE && va<LIM && n && n<=LIM-va;}
static int rebias(const struct plano64 *p,u64 v,u64 *out){
    if(v>~(u64)0-p->bias)return 0;
    *out=p->bias+v;
    return va_ok(*out,1);
}
/* Traduz apenas bytes realmente presentes no arquivo, nunca BSS. */
static int para_arquivo(const struct plano64 *p,u64 va,u64 len,u64 n,u64 *off){
    if(!va_ok(va,len))return 0;
    for(u64 i=0;i<p->nseg;++i){
        const struct segmento64 *s=&p->seg[i];
        if(va>=s->va && faixa(va-s->va,len,s->arq) && faixa(s->off,s->arq,n)){
            *off=s->off+va-s->va;return 1;
        }
    }
    return 0;
}
static int mem(const struct plano64 *p,u64 va,u64 n,unsigned flags){
    if(!va_ok(va,n))return 0;
    for(u64 i=0;i<p->nseg;++i){
        const struct segmento64 *s=&p->seg[i];
        if(va>=s->va && faixa(va-s->va,n,s->mem) && (s->flags&flags)==flags)return 1;
    }
    return 0;
}
__attribute__((used,section(".text.entrada64")))
int elf_reloc64(const byte *f,u64 n,const struct plano64 *p,struct reloc64 *saida)
{
    if(!f||!p||!saida||n<64||ler(f,4)!=0x464c457f||ler(f+16,2)!=3||
        !p->bias||p->interp_len||p->tls_mem||!p->nseg||p->nseg>MAX_SEG||
        !p->dinamico||!p->dinamico_arq||p->dinamico_arq!=p->dinamico_mem||
        p->dinamico_arq>4096||p->dinamico_arq%16)return -1;
    u64 dyn;
    if(!para_arquivo(p,p->dinamico,p->dinamico_arq,n,&dyn))return -2;
    u64 rela=0,relasz=0,relaent=0,relacount=0;
    unsigned vistos=0;int terminou=0;
    for(u64 i=0;i<p->dinamico_arq;i+=16){
        u64 t=ler(f+dyn+i,8),v=ler(f+dyn+i+8,8);
        if(terminou){if(t||v)return -3;continue;}
        if(!t){if(v)return -3;terminou=1;continue;}
        switch(t){
        case 7: if(vistos&1)return -3;vistos|=1;rela=v;break;
        case 8: if(vistos&2)return -3;vistos|=2;relasz=v;break;
        case 9: if(vistos&4)return -3;vistos|=4;relaent=v;break;
        case 0x6ffffff9: if(vistos&8)return -3;vistos|=8;relacount=v;break;
        case 4: case 5: case 6: case 0x6ffffef5: { /* metadados, não resolvemos símbolos */
            u64 ptr,off;if(!rebias(p,v,&ptr)||!para_arquivo(p,ptr,1,n,&off))return -4;break;
        }
        case 10: if(v>n)return -4;break;
        case 11: if(v!=24)return -4;break;
        case 16: case 21: case 24: if(v)return -4;break; /* SYMBOLIC / DEBUG / BIND_NOW */
        case 30: if(v&~10ULL)return -4;break; /* somente SYMBOLIC/BIND_NOW */
        case 0x6ffffffb: if(v&~0x08000001ULL)return -4;break; /* NOW / PIE */
        default:return -5; /* NEEDED, REL, RELR, JMPREL, TEXTREL, INIT etc. */
        }
    }
    if(!terminou||(vistos&7)!=7||relaent!=24||!relasz||relasz%24||
       relasz/24>MAX_RELOC||((vistos&8)&&relacount!=relasz/24))return -6;
    u64 rela_va,off;
    if(!rebias(p,rela,&rela_va)||!para_arquivo(p,rela_va,relasz,n,&off))return -6;
    struct reloc64 r;
    for(u64 i=0;i<sizeof r;++i)((byte*)&r)[i]=0;
    for(u64 i=0;i<relasz/24;++i){
        u64 dest,valor,info=ler(f+off+i*24+8,8);
        if(info!=8 || !rebias(p,ler(f+off+i*24,8),&dest) || (dest&7) ||
           !mem(p,dest,8,6) || p->permissoes[(dest-BASE)/PAG]!=6 ||
           !rebias(p,ler(f+off+i*24+16,8),&valor)||!mem(p,valor,1,4))return -7;
        for(u64 j=0;j<r.quantidade;++j)if(r.alvos[j].destino==dest)return -8;
        r.alvos[r.quantidade++]=(struct alvo64){dest,valor};
    }
    if(p->relro_mem){
        u64 v=p->relro_va;
        if(!va_ok(v,p->relro_mem)||!mem(p,v,p->relro_mem,6))return -9;
        u64 ini=v&~(PAG-1),fim=v+p->relro_mem;
        /* O perfil exige final alinhado e nenhum dado RW alheio no prefixo. */
        if((fim&(PAG-1))||fim<=ini)return -9;
        for(u64 i=0;i<p->nseg;++i){
            const struct segmento64 *s=&p->seg[i];
            if((s->flags&2)&&s->va<v&&s->va+s->mem>ini)return -9;
        }
        for(u64 a=ini;a<fim;a+=PAG)if(p->permissoes[(a-BASE)/PAG]!=6)return -9;
        r.relro_inicio=ini;r.relro_fim=fim;
    }else if(p->relro_va)return -9;
    for(u64 i=0;i<sizeof r;++i)((byte*)saida)[i]=((const byte*)&r)[i];
    return 0;
}
