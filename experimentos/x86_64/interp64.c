/* Interpretador ELF64 freestanding, de perfil explícito e fechado.
 * Uma dependência própria; SysV hash, RELA RELATIVE/GLOB_DAT/JUMP_SLOT.
 * Executa em ring 3, não usa glibc, não desativa W^X. */
typedef __UINT64_TYPE__ u64;
typedef unsigned char byte;
typedef __UINT32_TYPE__ u32;
#define PAG 4096ULL
#define MAX_PAG 16U
#define MAX_SEG 16U
#define MAX_SYM 128U
#define MAX_RELOC 32U
#define LIM (PAG*MAX_PAG)
static const char lib_nome[]="libfurya-demo.so";
static const char sucesso[]="FURYA64: INTERPRETADOR RING3 RESOLVEU RELATIVE GLOB_DAT JUMP_SLOT OK\n";
struct seg{u64 va,off,arq,mem,flags;};
struct img{u64 base,top,entry,dyn,dynlen,relro,relrolen,nseg;struct seg seg[MAX_SEG];byte perms[MAX_PAG];};
struct tabela{u64 hash,str,strsz,sym,syment,rela,relasz,relaent,jmp,jmpsz,pltrel,needed,soname,relacount,nchain;};
struct alvo {u64 destino,valor;};
struct transacao {u64 n;struct alvo a[MAX_RELOC];};

static inline long sc6(u64 n,u64 a,u64 b,u64 d,u64 e,u64 f,u64 g){
    register u64 rax __asm__("rax")=n;
    register u64 r10 __asm__("r10")=e;
    register u64 r8 __asm__("r8")=f;
    register u64 r9 __asm__("r9")=g;
    __asm__ volatile("syscall":"+a"(rax):"D"(a),"S"(b),"d"(d),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory","cc");
    return (long)rax;
}
static inline long sc(u64 n,u64 a,u64 b,u64 d){return sc6(n,a,b,d,0,0,0);}
static u64 ler(const byte*p,unsigned n){u64 v=0;for(unsigned i=0;i<n;++i)v|=(u64)p[i]<<(i*8);return v;}
static void limpar(void*p,u64 n){byte*b=p;for(u64 i=0;i<n;++i)b[i]=0;}
static int faixa(u64 o,u64 n,u64 l){return o<=l&&n<=l-o;}
static int pot2(u64 a){return a&&!(a&(a-1));}
static int contem(const struct img*i,u64 o,u64 n,u64 f,int arquivo){
    if(!n||!faixa(o,n,i->top))return 0;
    for(u64 j=0;j<i->nseg;++j){const struct seg*s=&i->seg[j];
        if(o>=s->va && faixa(o-s->va,n,arquivo?s->arq:s->mem) && (s->flags&f)==f)return 1;}
    return 0;
}
static const byte*ptr(const struct img*i,u64 o,u64 n,u64 f,int arquivo){
    if(!contem(i,o,n,f,arquivo)||o>~(u64)0-i->base)return 0;
    return (const byte*)(i->base+o);
}
static int igual(const char*a,const char*b,u64 max){
    for(u64 j=0;j<max;++j){if(a[j]!=b[j])return 0;if(!a[j])return 1;}return 0;
}
/* Para lib, file_size limita os offsets reais; para main a tabela de
 * cabeçalhos está mapeada e o kernel já validou os segmentos. */
static int imagem(const byte*f,u64 file_size,int main,struct img*i){
    limpar(i,sizeof *i);
    if(file_size && file_size<64)return 0;
    if(ler(f,4)!=0x464c457f||f[4]!=2||f[5]!=1||f[6]!=1||
       ler(f+16,2)!=3||ler(f+18,2)!=62||ler(f+20,4)!=1||ler(f+52,2)!=64||ler(f+54,2)!=56)return 0;
    u64 phoff=ler(f+32,8),phnum=ler(f+56,2);i->entry=ler(f+24,8);
    if(phoff!=64||!phnum||phnum>16||(file_size&&!faixa(phoff,phnum*56,file_size)))return 0;
    unsigned interp=0;
    for(u64 j=0;j<phnum;++j){
        const byte*h=f+phoff+j*56;u64 t=ler(h,4),flags=ler(h+4,4),o=ler(h+8,8),v=ler(h+16,8),a=ler(h+32,8),m=ler(h+40,8),al=ler(h+48,8);
        if(t==0)continue;
        if(t==0x6474e551){if(flags&1)return 0;continue;}
        if(a>m||(file_size&&!faixa(o,a,file_size)))return 0;
        if(t==3){if(!main||interp++||a<2||a>256)return 0;continue;}
        if(t==2){if(i->dynlen||!m||m!=a||m>4096||m%16||!faixa(v,m,LIM))return 0;i->dyn=v;i->dynlen=m;continue;}
        if(t==0x6474e552){if(i->relrolen||!m||!faixa(v,m,LIM))return 0;i->relro=v;i->relrolen=m;continue;}
        if(t==4||t==6||t==0x6474e550||t==0x6474e553)continue;
        if(t!=1||!faixa(v,m,LIM)||i->nseg>=MAX_SEG||!(flags&4)||(flags&~7ULL)||(flags&3)==3||
           (al>1&&(!pot2(al)||al>PAG||((v^o)&(al-1)))))return 0;
        /* GNU ld pode emitir LOAD vazio (ex.: .eh_frame sem bytes).
         * filesz=memsz=0, extensão/alinhamento/flags já verificados;
         * não conta segmento, não reserva página e não confere permissão. */
        if(!m)continue;
        for(u64 k=0;k<i->nseg;++k){const struct seg*s=&i->seg[k];if(v<s->va+s->mem&&v+m>s->va)return 0;}
        for(u64 k=v/PAG;k<=(v+m-1)/PAG;++k){if(i->perms[k]&&i->perms[k]!=flags)return 0;i->perms[k]=(byte)flags;}
        i->seg[i->nseg++]=(struct seg){v,o,a,m,flags};
        if(v+m>i->top)i->top=v+m;
    }
    if(!i->dynlen||!i->relrolen||!i->nseg||interp!=(unsigned)main||
       !contem(i,0,64+phnum*56,4,1)||!contem(i,i->dyn,i->dynlen,6,1)||
       !contem(i,i->relro,i->relrolen,6,0))return 0;
    if(main&&!contem(i,i->entry,1,5,1))return 0;
    u64 ri=i->relro&~(PAG-1),rf=i->relro+i->relrolen;
    if(rf%PAG)return 0;
    for(u64 k=ri/PAG;k<rf/PAG;++k)if(i->perms[k]!=6)return 0;
    for(u64 k=0;k<i->nseg;++k)if((i->seg[k].flags&2)&&i->seg[k].va<i->relro&&i->seg[k].va+i->seg[k].mem>ri)return 0;
    i->top=(i->top+PAG-1)&~(PAG-1);
    return 1;
}
static const char*nome(const struct img*i,const struct tabela*t,u64 off){
    if(off>=t->strsz)return 0;
    const byte*p=ptr(i,t->str+off,t->strsz-off,4,1);if(!p)return 0;
    for(u64 j=0;j<t->strsz-off;++j)if(!p[j])return (const char*)p;
    return 0;
}
static int dinamica(const struct img*i,int main,struct tabela*t){
    limpar(t,sizeof *t);const byte*d=ptr(i,i->dyn,i->dynlen,6,1);if(!d)return 0;
    u64 vistos=0;int fim=0;
    for(u64 j=0;j<i->dynlen;j+=16){
        u64 tag=ler(d+j,8),v=ler(d+j+8,8),*dest=0,bit=0;
        if(fim){if(tag||v)return 0;continue;}
        if(!tag){if(v)return 0;fim=1;continue;}
        switch(tag){
        case 1:dest=&t->needed;bit=1;break;
        case 2:dest=&t->jmpsz;bit=2;break;
        case 3:if(!ptr(i,v,8,6,1))return 0;break;
        case 4:dest=&t->hash;bit=4;break;
        case 5:dest=&t->str;bit=8;break;
        case 6:dest=&t->sym;bit=16;break;
        case 7:dest=&t->rela;bit=32;break;
        case 8:dest=&t->relasz;bit=64;break;
        case 9:dest=&t->relaent;bit=128;break;
        case 10:dest=&t->strsz;bit=256;break;
        case 11:dest=&t->syment;bit=512;break;
        case 14:dest=&t->soname;bit=1024;break;
        case 16:case 21:case 24:if(v)return 0;break;
        case 20:dest=&t->pltrel;bit=2048;break;
        case 23:dest=&t->jmp;bit=4096;break;
        case 30:if(v&~10ULL)return 0;break;
        case 0x6ffffff9:dest=&t->relacount;bit=8192;break;
        case 0x6ffffffb:if(v&~0x08000001ULL)return 0;break;
        default:return 0;
        }
        if(dest){if(vistos&bit)return 0;vistos|=bit;*dest=v;}
    }
    if(!fim||(vistos&1020)!=1020||!t->hash||!t->str||!t->sym||t->syment!=24||!t->strsz||t->strsz>4096||
       !t->rela||!t->relasz||t->relaent!=24||t->relasz%24||t->relasz/24>MAX_RELOC||
       ((vistos&8192)&&t->relacount>t->relasz/24))return 0;
    if(main){if(!(vistos&1)||(vistos&1024)||!t->jmp||!t->jmpsz||t->pltrel!=7||t->jmpsz%24||t->jmpsz/24>MAX_RELOC)return 0;}
    else if((vistos&1)||!(vistos&1024)||t->jmp||t->jmpsz||t->pltrel)return 0;
    if(!ptr(i,t->str,t->strsz,4,1)||!ptr(i,t->rela,t->relasz,4,1)||
       (main&&!ptr(i,t->jmp,t->jmpsz,4,1)))return 0;
    const byte*h=ptr(i,t->hash,8,4,1);if(!h)return 0;
    u64 nb=ler(h,4),nc=ler(h+4,4);
    if(!nb||nb>128||!nc||nc>MAX_SYM||!ptr(i,t->hash,(2+nb+nc)*4,4,1)||!ptr(i,t->sym,nc*24,4,1))return 0;
    t->nchain=nc;
    const char*n=nome(i,t,main?t->needed:t->soname);
    return n&&igual(n,lib_nome,sizeof lib_nome);
}
static int resolver(const struct img*im,const struct tabela*tm,u64 idx,
                    const struct img*lib,const struct tabela*tl,u64 *val,u64 tipo){
    if(!idx||idx>=tm->nchain)return 0;
    const byte*s=ptr(im,tm->sym+idx*24,24,4,1);if(!s)return 0;
    unsigned st=s[4]&15;
    if((s[4]>>4)!=1||(s[5]&3)||ler(s+6,2)!=0||(tipo==7&&st!=2)||(tipo==6&&st!=1))return 0;
    const char*n=nome(im,tm,ler(s,4));if(!n)return 0;
    int encontrou=0;
    for(u64 j=1;j<tl->nchain;++j){
        const byte*t=ptr(lib,tl->sym+j*24,24,4,1);if(!t)return 0;
        const char*m=nome(lib,tl,ler(t,4));if(!m)return 0;
        /* Nome exportado validado individualmente antes de comparar. */
        u64 an=tm->strsz-ler(s,4),bn=tl->strsz-ler(t,4);
        if(!igual(n,m,an<bn?an:bn))continue;
        u64 sz=ler(t+16,8),v=ler(t+8,8);
        if(encontrou||(t[4]>>4)!=1||(t[4]&15)!=st||(t[5]&3)||!ler(t+6,2)||ler(t+6,2)>=0xff00||
           !ptr(lib,v,sz?sz:1,st==2?5:4,0))return 0;
        *val=lib->base+v;encontrou=1;
    }
    return encontrou;
}
static int planejar(const struct img*i,const struct tabela*t,const struct img*lib,const struct tabela*tl,
                    u64 off,u64 len,int plt,struct transacao*x){
    const byte*p=ptr(i,off,len,4,1);if(!p)return 0;
    for(u64 k=0;k<len;k+=24){
        u64 d=ler(p+k,8),info=ler(p+k+8,8),a=ler(p+k+16,8),v=0,typ=info&0xffffffffULL;
        if(x->n>=MAX_RELOC||(d&7)||!ptr(i,d,8,6,0)||i->perms[d/PAG]!=6)return 0;
        if(!plt&&t->relacount&&((k/24<t->relacount)!=(typ==8)))return 0;
        if(!plt&&typ==8&&!(info>>32)){if(!ptr(i,a,1,4,0))return 0;v=i->base+a;}
        else if(lib&&a==0&&((plt&&typ==7)||(!plt&&typ==6))){
            if(!resolver(i,t,info>>32,lib,tl,&v,typ))return 0;
        }else return 0;
        u64 destino=i->base+d;
        for(u64 j=0;j<x->n;++j)if(x->a[j].destino==destino)return 0;
        x->a[x->n++]=(struct alvo){destino,v};
    }
    return 1;
}
static const byte*ler_lib(u64 *n){
    long fd=sc(257,(u64)-100,(u64)lib_nome,0);
    if(fd<0)return 0;
    u64 st[18];if(sc(5,fd,(u64)st,0)||st[6]<64||st[6]>16384){sc(3,fd,0,0);return 0;}
    *n=st[6];
    long b=sc6(9,0,16384,3,0x22,(u64)-1,0);
    if(b<0){sc(3,fd,0,0);return 0;}
    for(u64 j=0;j<*n;){
        long r=sc(0,fd,(u64)b+j,*n-j);
        if(r<=0||(u64)r>*n-j){sc(3,fd,0,0);return 0;}j+=(u64)r;
    }
    if(sc(3,fd,0,0))return 0;
    return (const byte*)b;
}
static int mapear(const byte*f,struct img*i){
    long m=sc6(9,0,i->top,3,0x22,(u64)-1,0);if(m<0)return 0;
    i->base=(u64)m;
    for(u64 j=0;j<i->nseg;++j){const struct seg*s=&i->seg[j];
        byte*d=(byte*)(i->base+s->va);for(u64 k=0;k<s->arq;++k)d[k]=f[s->off+k];
    }
    return 1;
}
static int proteger(const struct img*i,int lib){
    u64 ri=i->relro&~(PAG-1),rf=i->relro+i->relrolen;
    if(!lib)return sc(10,i->base+ri,rf-ri,1)==0;
    for(u64 o=0;o<i->top;o+=PAG){unsigned p=i->perms[o/PAG],prot=((p&4)?1:0)|((p&2)?2:0)|((p&1)?4:0);
        if(o>=ri&&o<rf)prot=1;
        if(sc(10,i->base+o,PAG,prot))return 0;
    }
    return 1;
}

static u64 falha(unsigned etapa){
    char msg[]="FURYA64: INTERP FALHA 00\n";
    msg[22]=(char)('0'+etapa/10);msg[23]=(char)('0'+etapa%10);
    sc(1,2,(u64)msg,sizeof msg-1);
    sc(60,etapa,0,0);
    return 0;
}
__attribute__((used,visibility("hidden")))
u64 furya_ld_main(const u64 *pilha){
    u64 argc=*pilha,ph=0,phnum=0,phent=0,entry=0,base_ld=0;
    if(!argc||argc>16||pilha[argc+1])return falha(11);
    const u64*a=pilha+argc+2;unsigned j=0;
    while(*a&&j++<1024)++a;
    if(*a)return falha(12);
    ++a;
    for(j=0;j<64&&a[0];++j,a+=2){
        if(a[0]==3)ph=a[1];
        if(a[0]==4)phent=a[1];
        if(a[0]==5)phnum=a[1];
        if(a[0]==7)base_ld=a[1];
        if(a[0]==9)entry=a[1];
    }
    if(!ph||!phnum||phnum>16||phent!=56||!entry||!base_ld)return falha(13);
    u64 base=0;
    for(u64 k=0;k<phnum;++k){const byte*p=(const byte*)(ph+k*56);if(ler(p,4)==6){
        u64 v=ler(p+16,8);if(base||v>ph)return falha(14);base=ph-v;}}
    if(!base||base_ld==base||ph!=base+64||*(const u32*)base!=0x464c457f||
       (u64)&furya_ld_main<base_ld||(u64)&furya_ld_main-base_ld>=LIM||*(const u32*)base_ld!=0x464c457f)return falha(14);
    struct img app,lib;
    if(!imagem((const byte*)base,0,1,&app)||entry!=base+app.entry)return falha(15);
    app.base=base;
    struct tabela ta,tl;
    if(!dinamica(&app,1,&ta))return falha(16);
    u64 n=0;const byte*f=ler_lib(&n);if(!f)return falha(17);
    if(!imagem(f,n,0,&lib)||!mapear(f,&lib))return falha(18);
    if(!dinamica(&lib,0,&tl))return falha(19);
    struct transacao x;limpar(&x,sizeof x);
    if(!planejar(&lib,&tl,0,0,tl.rela,tl.relasz,0,&x)||
       !planejar(&app,&ta,&lib,&tl,ta.rela,ta.relasz,0,&x)||
       !planejar(&app,&ta,&lib,&tl,ta.jmp,ta.jmpsz,1,&x)||x.n!=4)return falha(20);
    for(u64 k=0;k<x.n;++k)*(u64*)x.a[k].destino=x.a[k].valor;
    if(!proteger(&lib,1)||!proteger(&app,0)||sc(11,(u64)f,16384,0))return falha(21);
    if(sc(1,1,(u64)sucesso,sizeof sucesso-1)!=(long)sizeof sucesso-1)return falha(22);
    return entry;
}
