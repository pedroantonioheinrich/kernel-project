/* Perfil PE32+ AMD64 restrito, segundo PE/COFF (Microsoft).
 * Produz plano e relocacoes DIR64 sem modificar arquivo ou publicar saida parcial.
 * Imports mínimos por nome resolvidos para módulo RX próprio. Não carrega
 * DLLs externas, TLS, unwind ou drivers. */
#include "elf_plano64.h"
#define MAX_RELOC 128U
#define PE_SHIM64 0x4a0000ULL
#define SHIM_PID PE_SHIM64
#define SHIM_EXIT (PE_SHIM64+16)
#define SHIM_STD (PE_SHIM64+32)
#define SHIM_WRITE (PE_SHIM64+80)
#define SHIM_CREATE (PE_SHIM64+128)
#define SHIM_READ (PE_SHIM64+192)
#define SHIM_CLOSE (PE_SHIM64+256)
#define SHIM_SEEK (PE_SHIM64+320)
#define SHIM_SIZE (PE_SHIM64+384)
#define SHIM_VALLOC (PE_SHIM64+448)
#define SHIM_VFREE (PE_SHIM64+512)
#define SHIM_VPROTECT (PE_SHIM64+576)
#define SHIM_TICK (PE_SHIM64+640)
#define SHIM_QPC (PE_SHIM64+704)
#define SHIM_QPF (PE_SHIM64+768)
#define SHIM_GETERR (PE_SHIM64+832)
#define SHIM_SETERR (PE_SHIM64+896)
#define SHIM_FILETIME (PE_SHIM64+960)
#define SHIM_SLEEP (PE_SHIM64+1024)
#define SHIM_SYSINFO (PE_SHIM64+1088)
#define SHIM_NATIVEINFO (PE_SHIM64+1152)
#define SHIM_FILETYPE (PE_SHIM64+1216)
#define SHIM_TID (PE_SHIM64+1280)
#define SHIM_CONSOLEW (PE_SHIM64+1344)
#define SHIM_CREATEW (PE_SHIM64+1408)
#define SHIM_FILEINFO (PE_SHIM64+1472)
#define SHIM_VQUERY (PE_SHIM64+1536)
#define SHIM_ATTRW (PE_SHIM64+1600)
#define SHIM_ATTRA (PE_SHIM64+1664)
#define MAX_IMPORT 29U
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
/* Perfil import restrito: um descritor, 1..29 thunks por nome, terminadores
 * e IAT não vinculada. Todas as regiões ficam em .idata RO file-backed
 * (não depende do nome da seção). Nenhuma escrita antes da validação. */
static int igual_ascii(const byte *s,const char *nome,unsigned n,int sem_caixa){
    for(unsigned i=0;i<n;++i){
        unsigned a=s[i],b=(unsigned char)nome[i];
        if(sem_caixa){if(a>='A'&&a<='Z')a+=32;if(b>='A'&&b<='Z')b+=32;}
        if(a!=b)return 0;
    }
    return 1;
}
static const byte *imp_ptr(const byte *f,u64 dir_off,u64 dir,u64 len,u64 v,u64 n){
    if(v<dir||!faixa(v-dir,n,len))return 0;
    return f+dir_off+v-dir;
}
static int imports(const byte *f,struct plano64 *p,struct reloc64 *r,
                   u64 dir,u64 len,u64 off,u64 iat_dir,u64 iat_len){
    if(!dir)return !iat_dir&&!iat_len;
    const byte *h=f+off;
    int vazio=1;
    for(u64 i=0;i<len;++i)if(h[i]){vazio=0;break;}
    if(vazio)return !iat_dir&&!iat_len; /* descritor nulo GNU ld */
    if(len<40||len>PAG||(iat_len<16||iat_len>(MAX_IMPORT+1)*8||(iat_len&7))||!iat_dir||p->topo+32768ULL>PE_SHIM64||
       PE_SHIM64+PAG>LIM||p->permissoes[(PE_SHIM64-BASE)/PAG])return 0;
    u64 ilt=ler(h,4),dll=ler(h+12,4),iat=ler(h+16,4);
    if(ler(h+4,4)||ler(h+8,4)||iat!=iat_dir||(ilt&7)||(iat&7))return 0;
    for(unsigned i=20;i<40;++i)if(h[i])return 0;
    unsigned quantidade=(unsigned)(iat_len/8-1);
    const byte *lt=imp_ptr(f,off,dir,len,ilt,iat_len);
    const byte *at=imp_ptr(f,off,dir,len,iat,iat_len);
    const byte *nm=imp_ptr(f,off,dir,len,dll,13);
    if(!lt||!at||!nm||!igual_ascii(nm,"KERNEL32.dll",13,1)||
       ler(lt+quantidade*8,8)||ler(at+quantidade*8,8))return 0;
    /* Apenas o prefixo validado é usado: quatro regiões fixas e uma
       por import. Inicializar a cauda inteira pode emitir memset no
       ambiente freestanding em outras versões do GCC. */
    u64 region[4+MAX_IMPORT],tam[4+MAX_IMPORT],alvos[MAX_IMPORT];
    region[0]=dir;region[1]=ilt;region[2]=iat;region[3]=dll;
    tam[0]=40;tam[1]=iat_len;tam[2]=iat_len;tam[3]=13;
    unsigned vistos=0;
    for(unsigned i=0;i<quantidade;++i){
        u64 v=ler(lt+i*8,8);
        if(!v||v>0xffffffffULL||v!=ler(at+i*8,8)||(v&1))return 0;
        const byte *ref=imp_ptr(f,off,dir,len,v,2);
        if(!ref)return 0;
        const byte *pid=imp_ptr(f,off,dir,len,v,2+20);
        const byte *saida=imp_ptr(f,off,dir,len,v,2+12);
        const byte *std=imp_ptr(f,off,dir,len,v,2+13);
        const byte *write=imp_ptr(f,off,dir,len,v,2+10);
        const byte *create=imp_ptr(f,off,dir,len,v,2+12);
        const byte *read=imp_ptr(f,off,dir,len,v,2+9);
        const byte *close=imp_ptr(f,off,dir,len,v,2+12);
        const byte *seek=imp_ptr(f,off,dir,len,v,2+17);
        const byte *size=imp_ptr(f,off,dir,len,v,2+14);
        const byte *va=imp_ptr(f,off,dir,len,v,2+13);
        const byte *vf=imp_ptr(f,off,dir,len,v,2+12);
        const byte *vp=imp_ptr(f,off,dir,len,v,2+15);
        const byte *tick=imp_ptr(f,off,dir,len,v,2+sizeof("GetTickCount64"));
        const byte *qpc=imp_ptr(f,off,dir,len,v,2+sizeof("QueryPerformanceCounter"));
        const byte *qpf=imp_ptr(f,off,dir,len,v,2+sizeof("QueryPerformanceFrequency"));
        const byte *ge=imp_ptr(f,off,dir,len,v,2+sizeof("GetLastError"));
        const byte *se=imp_ptr(f,off,dir,len,v,2+sizeof("SetLastError"));
        const byte *ft=imp_ptr(f,off,dir,len,v,2+sizeof("GetSystemTimeAsFileTime"));
        const byte *sl=imp_ptr(f,off,dir,len,v,2+sizeof("Sleep"));
        const byte *si=imp_ptr(f,off,dir,len,v,2+sizeof("GetSystemInfo"));
        const byte *ni=imp_ptr(f,off,dir,len,v,2+sizeof("GetNativeSystemInfo"));
        const byte *ty=imp_ptr(f,off,dir,len,v,2+sizeof("GetFileType"));
        const byte *ti=imp_ptr(f,off,dir,len,v,2+sizeof("GetCurrentThreadId"));
        const byte *wc=imp_ptr(f,off,dir,len,v,2+sizeof("WriteConsoleW"));
        const byte *cw=imp_ptr(f,off,dir,len,v,2+sizeof("CreateFileW"));
        const byte *fi=imp_ptr(f,off,dir,len,v,2+sizeof("GetFileInformationByHandle"));
        const byte *vq=imp_ptr(f,off,dir,len,v,2+sizeof("VirtualQuery"));
        const byte *aw=imp_ptr(f,off,dir,len,v,2+sizeof("GetFileAttributesW"));
        const byte *aa=imp_ptr(f,off,dir,len,v,2+sizeof("GetFileAttributesA"));
        unsigned bit;
        if(pid&&igual_ascii(pid+2,"GetCurrentProcessId",20,0)){alvos[i]=SHIM_PID;tam[4+i]=22;bit=1;}
        else if(saida&&igual_ascii(saida+2,"ExitProcess",12,0)){alvos[i]=SHIM_EXIT;tam[4+i]=14;bit=2;}
        else if(std&&igual_ascii(std+2,"GetStdHandle",13,0)){alvos[i]=SHIM_STD;tam[4+i]=15;bit=4;}
        else if(write&&igual_ascii(write+2,"WriteFile",10,0)){alvos[i]=SHIM_WRITE;tam[4+i]=12;bit=8;}
        else if(create&&igual_ascii(create+2,"CreateFileA",12,0)){alvos[i]=SHIM_CREATE;tam[4+i]=14;bit=16;}
        else if(read&&igual_ascii(read+2,"ReadFile",9,0)){alvos[i]=SHIM_READ;tam[4+i]=11;bit=32;}
        else if(close&&igual_ascii(close+2,"CloseHandle",12,0)){alvos[i]=SHIM_CLOSE;tam[4+i]=14;bit=64;}
        else if(seek&&igual_ascii(seek+2,"SetFilePointerEx",17,0)){alvos[i]=SHIM_SEEK;tam[4+i]=19;bit=128;}
        else if(size&&igual_ascii(size+2,"GetFileSizeEx",14,0)){alvos[i]=SHIM_SIZE;tam[4+i]=16;bit=256;}
        else if(va&&igual_ascii(va+2,"VirtualAlloc",13,0)){alvos[i]=SHIM_VALLOC;tam[4+i]=15;bit=512;}
        else if(vf&&igual_ascii(vf+2,"VirtualFree",12,0)){alvos[i]=SHIM_VFREE;tam[4+i]=14;bit=1024;}
        else if(vp&&igual_ascii(vp+2,"VirtualProtect",15,0)){alvos[i]=SHIM_VPROTECT;tam[4+i]=17;bit=2048;}
        else if(tick&&igual_ascii(tick+2,"GetTickCount64",sizeof("GetTickCount64"),0)){alvos[i]=SHIM_TICK;tam[4+i]=2+sizeof("GetTickCount64");bit=4096;}
        else if(qpc&&igual_ascii(qpc+2,"QueryPerformanceCounter",sizeof("QueryPerformanceCounter"),0)){alvos[i]=SHIM_QPC;tam[4+i]=2+sizeof("QueryPerformanceCounter");bit=8192;}
        else if(qpf&&igual_ascii(qpf+2,"QueryPerformanceFrequency",sizeof("QueryPerformanceFrequency"),0)){alvos[i]=SHIM_QPF;tam[4+i]=2+sizeof("QueryPerformanceFrequency");bit=16384;}
        else if(ge&&igual_ascii(ge+2,"GetLastError",sizeof("GetLastError"),0)){alvos[i]=SHIM_GETERR;tam[4+i]=2+sizeof("GetLastError");bit=32768;}
        else if(se&&igual_ascii(se+2,"SetLastError",sizeof("SetLastError"),0)){alvos[i]=SHIM_SETERR;tam[4+i]=2+sizeof("SetLastError");bit=65536;}
        else if(ft&&igual_ascii(ft+2,"GetSystemTimeAsFileTime",sizeof("GetSystemTimeAsFileTime"),0)){alvos[i]=SHIM_FILETIME;tam[4+i]=2+sizeof("GetSystemTimeAsFileTime");bit=131072;}
        else if(sl&&igual_ascii(sl+2,"Sleep",sizeof("Sleep"),0)){alvos[i]=SHIM_SLEEP;tam[4+i]=2+sizeof("Sleep");bit=262144;}
        else if(si&&igual_ascii(si+2,"GetSystemInfo",sizeof("GetSystemInfo"),0)){alvos[i]=SHIM_SYSINFO;tam[4+i]=2+sizeof("GetSystemInfo");bit=524288;}
        else if(ni&&igual_ascii(ni+2,"GetNativeSystemInfo",sizeof("GetNativeSystemInfo"),0)){alvos[i]=SHIM_NATIVEINFO;tam[4+i]=2+sizeof("GetNativeSystemInfo");bit=1048576;}
        else if(ty&&igual_ascii(ty+2,"GetFileType",sizeof("GetFileType"),0)){alvos[i]=SHIM_FILETYPE;tam[4+i]=2+sizeof("GetFileType");bit=2097152;}
        else if(ti&&igual_ascii(ti+2,"GetCurrentThreadId",sizeof("GetCurrentThreadId"),0)){alvos[i]=SHIM_TID;tam[4+i]=2+sizeof("GetCurrentThreadId");bit=4194304;}
        else if(wc&&igual_ascii(wc+2,"WriteConsoleW",sizeof("WriteConsoleW"),0)){alvos[i]=SHIM_CONSOLEW;tam[4+i]=2+sizeof("WriteConsoleW");bit=8388608;}
        else if(cw&&igual_ascii(cw+2,"CreateFileW",sizeof("CreateFileW"),0)){alvos[i]=SHIM_CREATEW;tam[4+i]=2+sizeof("CreateFileW");bit=16777216;}
        else if(fi&&igual_ascii(fi+2,"GetFileInformationByHandle",sizeof("GetFileInformationByHandle"),0)){alvos[i]=SHIM_FILEINFO;tam[4+i]=2+sizeof("GetFileInformationByHandle");bit=33554432;}
        else if(vq&&igual_ascii(vq+2,"VirtualQuery",sizeof("VirtualQuery"),0)){alvos[i]=SHIM_VQUERY;tam[4+i]=2+sizeof("VirtualQuery");bit=67108864;}
        else if(aw&&igual_ascii(aw+2,"GetFileAttributesW",sizeof("GetFileAttributesW"),0)){alvos[i]=SHIM_ATTRW;tam[4+i]=2+sizeof("GetFileAttributesW");bit=134217728;}
        else if(aa&&igual_ascii(aa+2,"GetFileAttributesA",sizeof("GetFileAttributesA"),0)){alvos[i]=SHIM_ATTRA;tam[4+i]=2+sizeof("GetFileAttributesA");bit=268435456;}
        else return 0;
        if(vistos&bit)return 0;
        vistos|=bit;
        region[4+i]=v;
    }
    for(unsigned i=0;i<4+quantidade;++i)for(unsigned j=0;j<i;++j)
        if(sobrepoe(region[i],tam[i],region[j],tam[j]))return 0;
    if(r->quantidade>MAX_RELOC-quantidade)return 0;
    for(unsigned i=0;i<quantidade;++i){
        u64 dest=p->bias+iat+i*8;
        for(u64 k=0;k<r->quantidade;++k)if(r->alvos[k].destino==dest)return 0;
        r->alvos[r->quantidade++]=(struct alvo64){dest,alvos[i]};
    }
    /* Página exclusiva de código próprio, preenchida pelo kernel antes do
     * ring3; não adiciona bytes de arquivo nem altera o topo do heap PE. */
    p->permissoes[(PE_SHIM64-BASE)/PAG]=5;
    ++p->npag;
    return 1;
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
    u64 rr=0,rs=0,im=0,ims=0,imo=0,ia=0,ias=0;
    for(u64 i=0;i<dirs;++i){
        u64 va=ler(o+112+i*8,4),len=ler(o+116+i*8,4);
        if(!va&&!len)continue;
        if(!va||!len||!faixa(va,len,img))return -7;
        const struct segmento64 *s=local(&p,base+va,len,4,1);
        if(!s||s==&p.seg[0])return -7;
        u64 off=s->off+base+va-s->va;
        if(i==1){
            if(len<20||len>PAG||s->flags!=4)return -7;
            im=va;ims=len;imo=off;
        }else if(i==5){if(s->flags!=4||len<8||len>PAG)return -7;rr=off;rs=len;}
        else if(i==12){if(s->flags!=4||(len<16||len>(MAX_IMPORT+1)*8||(len&7)))return -7;ia=va;ias=len;}
        else return -7; /* TLS, exception, certificate etc nao suportados */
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
    if(!imports(f,&p,&r,im,ims,imo,ia,ias))return -10;
    for(u64 i=0;i<sizeof p;++i)((byte*)saida)[i]=((const byte*)&p)[i];
    for(u64 i=0;i<sizeof r;++i)((byte*)reloc)[i]=((const byte*)&r)[i];
    return 0;
}
