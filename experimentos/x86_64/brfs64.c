/* Leitura BRFS3 compacta, sem escritas. O leitor é injetado (ATA PIO guest
 * ou imagem virtual de testes host). Publica apenas plano inteiramente válido. */
#include "brfs64.h"
#define MARCA3 0x33465342U
#define BANCO3(i) (2048U+(i)*8320U)
static br_u32 le(const br_byte *p){
    return (br_u32)p[0]|(br_u32)p[1]<<8|(br_u32)p[2]<<16|(br_u32)p[3]<<24;
}
static br_u32 fnv(const br_byte *p,br_u32 n){
    br_u32 h=2166136261U;for(br_u32 i=0;i<n;++i){h^=p[i];h*=16777619U;}return h;
}
static unsigned len(const char *s){unsigned i=0;while(i<64&&s[i])++i;return i;}
static int comparar(const char *a,const char *b){
    for(unsigned i=0;i<64;++i){unsigned x=(unsigned char)a[i],y=(unsigned char)b[i];if(x!=y)return x<y?-1:1;if(!x)return 0;}return 0;
}
static int caminho(const char *p){
    unsigned n=len(p);
    if(n<2||n>=64||p[0]!='/'||p[63]||p[n-1]=='/')return 0;
    for(unsigned i=1;i<n;){
        unsigned ini=i;
        while(i<n&&p[i]!='/'){
            unsigned char c=(unsigned char)p[i++];
            if(c<33||c==127||c=='\\'||c==':')return 0;
        }
        unsigned k=i-ini;
        if(!k||(k==1&&p[ini]=='.')||(k==2&&p[ini]=='.'&&p[ini+1]=='.'))return 0;
        if(i<n)++i;
    }
    return 1;
}
static int pai_igual(const char *nome,unsigned n,const char *p){
    if(len(p)!=n)return 0;
    for(unsigned i=0;i<n;++i)if(p[i]!=nome[i])return 0;
    return 1;
}
static int banco(brfs64_ler ler,void *ctx,br_byte *buf,unsigned i,struct brfs64_plano *p){
    br_byte cab[512];
    if(!ler(ctx,BANCO3(i),cab)||le(cab)!=MARCA3)return 0;
    br_u32 g=le(cab+4),h=le(cab+8),bytes=le(cab+12),qtd=le(cab+16);
    if(!g||bytes>BRFS64_CAP||qtd>BRFS64_MAX||qtd*72U>bytes)return 0;
    for(br_u32 s=0;s<(bytes+511U)/512U;++s)
        if(!ler(ctx,BANCO3(i)+1+s,buf+s*512U))return 0;
    if(fnv(buf,bytes)!=h)return 0;
    for(unsigned j=0;j<sizeof *p;++j)((br_byte*)p)[j]=0;
    p->geracao=g;p->banco=i;p->bytes=bytes;p->quantidade=qtd;p->hash=h;
    br_u32 pos=0;
    for(br_u32 j=0;j<qtd;++j){
        if(bytes-pos<72U)return 0;
        struct brfs64_item *e=&p->itens[j];
        e->tipo=le(buf+pos);e->tamanho=le(buf+pos+4);
        for(unsigned k=0;k<64;k++)e->caminho[k]=(char)buf[pos+8+k];
        pos+=72;e->offset=pos;
        if((e->tipo!=1&&e->tipo!=2)||e->tamanho>=65536U||e->tamanho>bytes-pos||
           (e->tipo==2&&e->tamanho)||!caminho(e->caminho))return 0;
        pos+=e->tamanho;
    }
    if(pos!=bytes)return 0;
    /* Ordem canônica estável por caminho, mantendo o offset físico de cada
       registro. Pais vêm antes dos filhos; IDs virtuais não dependem da
       posição em disco durante esta montagem somente leitura. */
    for(br_u32 j=1;j<qtd;++j){
        struct brfs64_item x=p->itens[j];br_u32 k=j;
        while(k&&comparar(x.caminho,p->itens[k-1].caminho)<0){p->itens[k]=p->itens[k-1];--k;}
        p->itens[k]=x;
    }
    for(br_u32 j=0;j<qtd;++j){
        struct brfs64_item *e=&p->itens[j];
        if(j&&comparar(e->caminho,p->itens[j-1].caminho)==0)return 0;
        unsigned n=len(e->caminho);while(n&&e->caminho[n-1]!='/')--n;
        if(n==1){e->pai=BRFS64_RAIZ;continue;}
        int achou=0;
        for(br_u32 k=0;k<j;++k)if(pai_igual(e->caminho,n-1,p->itens[k].caminho)){
            if(p->itens[k].tipo!=2)return 0;
            e->pai=k;achou=1;break;
        }
        if(!achou)return 0;
    }
    return 1;
}
__attribute__((used,section(".text.entrada64")))
int brfs64_montar(brfs64_ler ler,void *ctx,br_byte *buf,br_u64 cap,struct brfs64_plano *saida){
    if(!ler||!buf||!saida||cap<BRFS64_CAP)return 0;
    br_byte marca[512];
    if(!ler(ctx,0,marca)||marca[0]!='B'||marca[1]!='R'||marca[2]!='F'||marca[3]!='S'||marca[4]!='1'||marca[5])return 0;
    struct brfs64_plano p;
    int valid=0;unsigned melhor=0;br_u32 g=0,h=0,b=0,n=0;
    for(unsigned i=0;i<2;++i)if(banco(ler,ctx,buf,i,&p)){
        br_u32 delta=p.geracao-g;
        if(!valid||(delta&&delta<0x80000000U)){
            valid=1;melhor=i;g=p.geracao;h=p.hash;b=p.bytes;n=p.quantidade;
        }
    }
    if(!valid||!banco(ler,ctx,buf,melhor,&p)||p.geracao!=g||p.hash!=h||p.bytes!=b||p.quantidade!=n)return 0;
    for(unsigned j=0;j<sizeof p;++j)((br_byte*)saida)[j]=((br_byte*)&p)[j];
    return 1;
}
