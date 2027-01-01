/* Perfil PE32+ AMD64 restrito, segundo PE/COFF (Microsoft).
 * Produz plano e relocacoes DIR64 sem modificar arquivo ou publicar saida parcial.
 * Nao implementa DLL, TLS, unwind, imports reais nem carregamento de drivers. */
#include "elf_plano64.h"
#define MAX_RELOC 128U
struct alvo64 {u64 destino,valor;};
struct reloc64 {u64 quantidade,relro_inicio,relro_fim;struct alvo64 alvos[MAX_RELOC];};
_Static_assert(sizeof(struct reloc64)==2072,"ABI reloc64");
static u64 ler(const byte *p,unsigned n){
    u64 v=0;for(unsigned i=0;i<n;++i)v|=(u64)p[i]<<(8*i);return v;
}
static int faixa(u64 a,u64 b,u64 n){return a<=n&&b<=n-a;}
static int pot2(u64 n){return n&&!(n&(n-1));}
static int sobrepoe(u64 a,u64 b,u64 c,u64 d){return b&&d&&a<c+d&&c<a+b;}
static int segmento(struct plano64 *p,u64 va,u64 off,u64 arq,u64 mem,u64 flags){
    if(!mem||va<BASE||!faixa(va,mem,LIM)||p->nseg>=MAX_SEG)return 0;
    for(u64 i=(va-BASE)/PAG;i<=(va+mem-1-BASE)/PAG;++i){
        if(p->permissoes[i])return 0;
        p->permissoes[i]=(byte)flags;++p->npag;
    }
    p->seg[p->nseg++]=(struct segmento64){va,off,arq,mem,flags};
    return 1;
}
static const struct segmento64 *local(const struct plano64 *p,u64 va,u64 n,u64 flags,int arquivo){
    for(u64 i=0;i<p->nseg;++i){
        const struct segmento64 *s=&p->seg[i];
        if(va>=s->va&&faixa(va-s->va,n,arquivo?s->arq:s->mem)&&(s->flags&flags)==flags)return s;
    }
    return 0;
}
__attribute__((used,section(".text.entrada64")))
int pe_plano64(const byte *f,u64 n,u64 base,struct plano64 *saida,struct reloc64 *reloc)
{
    if(!f||!saida||!reloc||n<64||ler(f,2)!=0x5a4d||base<BASE||(base&0xffff)||base>=0xb00000)return -1;
    u64 pe=ler(f+60,4);
    if(pe<64||!faixa(pe,24,n)||ler(f+pe,4)!=0x4550||ler(f+pe+4,2)!=0x8664)return -2;
    u64 ns=ler(f+pe+6,2),opts=ler(f+pe+20,2),chars=ler(f+pe+22,2),opt=pe+24;
    if(!ns||ns>=MAX_SEG||opts<112||!faixa(opt,opts+ns*40,n)||!(chars&2)||(chars&0x3000)||ler(f+opt,2)!=0x20b)return -3;
    const byte *o=f+opt;
    u64 entry=ler(o+16,4),pref=ler(o+24,8),sa=ler(o+32,4),fa=ler(o+36,4),img=ler(o+56,4),hdr=ler(o+60,4);
    u64 dirs=ler(o+108,4);
    if(sa!=PAG||!pot2(fa)||fa<512||fa>sa||!img||(img&(PAG-1))||!pref||(pref&0xffff)||
       pref>0x7fffffffffffULL||!faixa(pref,img,0x800000000000ULL)||!faixa(base,img,0xb00000)||
       !hdr||(hdr&(fa-1))||hdr>img||!faixa(0,hdr,n)||opt+opts+ns*40>hdr||
       !entry||entry>=img||dirs>16||112+dirs*8>opts||ler(o+52,4)||ler(o+104,4)||
       (ler(o+68,2)!=2&&ler(o+68,2)!=3))return -4;
    struct plano64 p;
    struct reloc64 r;
    for(u64 i=0;i<sizeof p;++i)((byte*)&p)[i]=0;
    for(u64 i=0;i<sizeof r;++i)((byte*)&r)[i]=0;
    p.entrada=base+entry;p.bias=base;p.topo=base+img;
    if(!segmento(&p,base,0,hdr,hdr,4))return -5;
    u64 topo=(hdr+PAG-1)&~(PAG-1),raw_off[15],raw_len[15];
    for(u64 i=0;i<ns;++i){
        const byte *s=f+opt+opts+i*40;
        u64 mem=ler(s+8,4),va=ler(s+12,4),raw=ler(s+16,4),off=ler(s+20,4),ch=ler(s+36,4);
        u64 flags=(ch>>30&1)*4+(ch>>31&1)*2+(ch>>29&1);
        if(!mem||va<topo||(va&(PAG-1))||!faixa(va,mem,img)||!(flags&4)||(flags&3)==3||
           (ch&0x10000000)||ler(s+24,4)||ler(s+28,4)||ler(s+32,4)||
           (raw&&((off&(fa-1))||(raw&(fa-1))||off<hdr||!faixa(off,raw,n)))||(!raw&&off))return -5;
        for(u64 j=0;j<i;++j)if(sobrepoe(off,raw,raw_off[j],raw_len[j]))return -5;
        raw_off[i]=off;raw_len[i]=raw;
        if(!segmento(&p,base+va,off,raw<mem?raw:mem,mem,flags))return -5;
        topo=(va+mem+PAG-1)&~(PAG-1);
    }
    if(topo!=img||!local(&p,p.entrada,1,5,1))return -6;
    u64 rr=0,rs=0;
    for(u64 i=0;i<dirs;++i){
        u64 va=ler(o+112+i*8,4),len=ler(o+116+i*8,4);
        if(!va&&!len)continue;
        if(!va||!len||!faixa(va,len,img))return -7;
        const struct segmento64 *s=local(&p,base+va,len,4,1);
        if(!s||s==&p.seg[0])return -7;
        u64 off=s->off+base+va-s->va;
        if(i==1){ /* GNU ld emite descritor nulo e padding, sem DLL. */
            if(len<20||s->flags!=4)return -7;
            for(u64 j=0;j<len;++j)if(f[off+j])return -7;
        }else if(i==5){if(s->flags!=4||len<8||len>PAG)return -7;rr=off;rs=len;}
        else return -7; /* TLS, IAT, exception, certificate etc nao suportados */
    }
    if(base!=pref&&(!rs||(chars&1)))return -8;
    for(u64 pos=0;pos<rs;){
        if(rs-pos<8)return -8;
        const byte *b=f+rr+pos;
        u64 page=ler(b,4),block=ler(b+4,4);
        if((page&(PAG-1))||page>=img||block<8||(block&3)||block>rs-pos)return -8;
        for(u64 j=8;j<block;j+=2){
            u64 ent=ler(b+j,2),type=ent>>12,v=page+(ent&4095);
            if(!type)continue;
            if(type!=10||!faixa(v,8,img)||(v&7)||r.quantidade>=MAX_RELOC)return -9;
            u64 dest=base+v;
            const struct segmento64 *s=local(&p,dest,8,6,1);
            if(!s||s->flags!=6)return -9;
            u64 original=ler(f+s->off+dest-s->va,8);
            if(original<pref||original-pref>=img||!local(&p,base+original-pref,1,4,0))return -9;
            for(u64 k=0;k<r.quantidade;++k)if(r.alvos[k].destino==dest)return -9;
            r.alvos[r.quantidade++]=(struct alvo64){dest,base+original-pref};
        }
        pos+=block;
    }
    if(base!=pref&&!r.quantidade)return -8;
    for(u64 i=0;i<sizeof p;++i)((byte*)saida)[i]=((const byte*)&p)[i];
    for(u64 i=0;i<sizeof r;++i)((byte*)reloc)[i]=((const byte*)&r)[i];
    return 0;
}
