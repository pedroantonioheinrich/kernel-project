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
static int payload_validar(const br_byte *buf,br_u32 g,br_u32 h,br_u32 bytes,br_u32 qtd,unsigned i,struct brfs64_plano *p){
    if(!g||bytes>BRFS64_CAP||qtd>BRFS64_MAX||qtd*72U>bytes||fnv(buf,bytes)!=h)return 0;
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
static int banco(brfs64_ler ler,void *ctx,br_byte *buf,unsigned i,struct brfs64_plano *p){
    br_byte cab[512];
    if(!ler(ctx,BANCO3(i),cab)||le(cab)!=MARCA3)return 0;
    br_u32 g=le(cab+4),h=le(cab+8),bytes=le(cab+12),qtd=le(cab+16);
    if(!g||bytes>BRFS64_CAP||qtd>BRFS64_MAX||qtd*72U>bytes)return 0;
    for(br_u32 s=0;s<(bytes+511U)/512U;++s)
        if(!ler(ctx,BANCO3(i)+1+s,buf+s*512U))return 0;
    return payload_validar(buf,g,h,bytes,qtd,i,p);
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

#ifdef BRFS64_TX
typedef __UINTPTR_TYPE__ br_ptr;
static int faixa_mem(const void *a,br_u64 n,const void *b,br_u64 m){
    br_ptr x=(br_ptr)a,y=(br_ptr)b;
    if((n&&(!a||n>(br_ptr)~(br_ptr)0-x))||(m&&(!b||m>(br_ptr)~(br_ptr)0-y)))return 0;
    return !n||!m||x+n<=y||y+m<=x;
}
static void le_gravar(br_byte *p,br_u32 v){
    for(unsigned i=0;i<4;++i)p[i]=(br_byte)(v>>(8*i));
}
static int tx_utf8(const char *p){
    unsigned n=len(p);
    for(unsigned i=0;i<n;){
        unsigned c=(unsigned char)p[i++];
        if(c<0x80)continue;
        unsigned k,cp,min;
        if(c>=0xc2&&c<=0xdf){k=1;cp=c&31;min=0x80;}
        else if(c>=0xe0&&c<=0xef){k=2;cp=c&15;min=0x800;}
        else if(c>=0xf0&&c<=0xf4){k=3;cp=c&7;min=0x10000;}
        else return 0;
        if(k>n-i)return 0;
        while(k--){unsigned b=(unsigned char)p[i++];if((b&0xc0)!=0x80)return 0;cp=(cp<<6)|(b&63);}
        if(cp<min||cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff))return 0;
    }
    return 1;
}
static int tx_indice(const struct brfs64_plano *p,const char *nome){
    for(br_u32 i=0;i<p->quantidade;++i)if(!comparar(p->itens[i].caminho,nome))return (int)i;
    return -1;
}
static int tx_pai(const struct brfs64_plano *p,const char *nome){
    unsigned n=len(nome);while(n&&nome[n-1]!='/')--n;
    if(n==1)return 1;
    for(br_u32 i=0;i<p->quantidade;++i)
        if(pai_igual(nome,n-1,p->itens[i].caminho))return p->itens[i].tipo==2;
    return 0;
}
static int tx_sub(const char *nome,const char *raiz){
    unsigned n=len(raiz);
    if(n>=len(nome)||nome[n]!='/')return 0;
    for(unsigned i=0;i<n;++i)if(nome[i]!=raiz[i])return 0;
    return 1;
}
static int tx_emitir(br_byte *novo,br_u32 *pos,br_u32 tipo,const char *nome,const br_byte *dados,br_u32 n){
    unsigned t=len(nome);
    if(!tx_utf8(nome)||n>=65536U||t>=64||*pos>BRFS64_CAP||72U+n>BRFS64_CAP-*pos)return 0;
    br_byte *r=novo+*pos;
    le_gravar(r,tipo);le_gravar(r+4,n);
    for(unsigned i=0;i<64;++i)r[8+i]=i<t?(br_byte)nome[i]:0;
    for(br_u32 i=0;i<n;++i)r[72+i]=dados[i];
    *pos+=72+n;
    return 1;
}
static int tx_igual(const br_byte *a,const br_byte *b,br_u32 n){
    for(br_u32 i=0;i<n;++i)if(a[i]!=b[i])return 0;
    return 1;
}
/* O leitor e o escritor são injetados. Não há hardware ATA de escrita no
 * perfil read-only: o código abaixo é compilado só por BRFS64_TX.
 * Resultado inteiramente preservado em rejeição/falha, inclusive commit incerto. */
__attribute__((used,section(".text.entrada_tx64")))
int brfs64_transacao(brfs64_ler ler,brfs64_gravar gravar,brfs64_sync sync,void *ctx,
                     const struct brfs64_tx_pedido *q,struct brfs64_tx_resultado *saida){
    if(!ler||!gravar||!sync||!q||!saida||q->cap!=BRFS64_CAP||
       !q->atual||!q->novo||q->banco_esperado>1||!q->geracao_esperada||
       !faixa_mem(q->atual,q->cap,q->novo,q->cap)||
       !faixa_mem(q->atual,q->cap,q,sizeof *q)||!faixa_mem(q->novo,q->cap,q,sizeof *q)||
       !faixa_mem(q->atual,q->cap,saida,sizeof *saida)||!faixa_mem(q->novo,q->cap,saida,sizeof *saida)||
       !faixa_mem(q,sizeof *q,saida,sizeof *saida)||!caminho(q->caminho)||!tx_utf8(q->caminho))return BRFS64_TX_REJEITADO;
    if(q->operacao<BRFS64_PUT||q->operacao>BRFS64_RENAME||
       (q->operacao==BRFS64_PUT&&(q->tamanho>=65536U||
        !faixa_mem(q->dados,q->tamanho,q->atual,q->cap)||
        !faixa_mem(q->dados,q->tamanho,q->novo,q->cap)||
        !faixa_mem(q->dados,q->tamanho,q,sizeof *q)||
        !faixa_mem(q->dados,q->tamanho,saida,sizeof *saida)))||
       (q->operacao!=BRFS64_PUT&&q->tamanho))return BRFS64_TX_REJEITADO;
    struct brfs64_plano p;
    if(!brfs64_montar(ler,ctx,q->atual,q->cap,&p)||
       p.geracao!=q->geracao_esperada||p.banco!=q->banco_esperado)return BRFS64_TX_REJEITADO;
    br_u32 antigo=p.geracao,banco_antigo=p.banco,hash_antigo=p.hash,bytes_antigos=p.bytes,count_antigo=p.quantidade;
    int alvo=tx_indice(&p,q->caminho);
    if(q->operacao==BRFS64_MKDIR&&(alvo>=0||!tx_pai(&p,q->caminho)))return BRFS64_TX_REJEITADO;
    if(q->operacao==BRFS64_PUT&&((alvo>=0&&p.itens[alvo].tipo!=1)||
       (alvo<0&&!tx_pai(&p,q->caminho))))return BRFS64_TX_REJEITADO;
    if(q->operacao==BRFS64_DELETE){
        if(alvo<0)return BRFS64_TX_REJEITADO;
        for(br_u32 i=0;i<p.quantidade;++i)if(tx_sub(p.itens[i].caminho,q->caminho))return BRFS64_TX_REJEITADO;
    }
    if(q->operacao==BRFS64_RENAME&&(alvo<0||!caminho(q->destino)||!tx_utf8(q->destino)||
       tx_indice(&p,q->destino)>=0||tx_sub(q->destino,q->caminho)||!tx_pai(&p,q->destino)))return BRFS64_TX_REJEITADO;
    br_u32 pos=0,count=0;
    for(br_u32 i=0;i<p.quantidade;++i){
        const struct brfs64_item *e=&p.itens[i];
        if(q->operacao==BRFS64_DELETE&&(int)i==alvo)continue;
        const br_byte *dados=q->atual+e->offset;
        br_u32 n=e->tamanho;
        const char *nome=e->caminho;
        char novo_nome[64];
        if(q->operacao==BRFS64_PUT&&(int)i==alvo){
            dados=q->dados;n=q->tamanho;
        }
        if(q->operacao==BRFS64_RENAME&&((int)i==alvo||tx_sub(nome,q->caminho))){
            unsigned de=len(q->caminho),para=len(q->destino),sufixo=len(nome)-de;
            if(para+sufixo>=64)return BRFS64_TX_REJEITADO;
            for(unsigned k=0;k<64;++k)novo_nome[k]=0;
            for(unsigned k=0;k<para;++k)novo_nome[k]=q->destino[k];
            for(unsigned k=0;k<sufixo;++k)novo_nome[para+k]=nome[de+k];
            nome=novo_nome;
        }
        if(!tx_emitir(q->novo,&pos,e->tipo,nome,dados,n))return BRFS64_TX_REJEITADO;
        ++count;
    }
    if((q->operacao==BRFS64_PUT&&alvo<0)||q->operacao==BRFS64_MKDIR){
        if(count>=BRFS64_MAX||!tx_emitir(q->novo,&pos,q->operacao==BRFS64_PUT?1:2,q->caminho,q->dados,q->tamanho))return BRFS64_TX_REJEITADO;
        ++count;
    }
    br_u32 g=antigo+1U;if(!g)g=1;
    unsigned b=banco_antigo^1U;
    br_u32 h=fnv(q->novo,pos);
    /* A mesma validação do leitor confere a imagem nova antes de escrever. */
    if(!payload_validar(q->novo,g,h,pos,count,b,&p))return BRFS64_TX_REJEITADO;
    if(!brfs64_montar(ler,ctx,q->atual,q->cap,&p)||p.geracao!=antigo||p.banco!=banco_antigo||
       p.hash!=hash_antigo||p.bytes!=bytes_antigos||p.quantidade!=count_antigo)return BRFS64_TX_REJEITADO;
    br_byte setor[512];
    for(unsigned i=0;i<512;++i)setor[i]=0;
    /* Nunca escreve no banco ativo. Invalida o inativo antes de substituir
       payload; flush, payload, flush, cabeçalho definitivo, flush. */
    br_u32 base=BANCO3(b);
    if(!gravar(ctx,base,setor)||!sync(ctx))return BRFS64_TX_IO;
    for(br_u32 i=0;i<(pos+511U)/512U;++i){
        br_u32 resto=pos-i*512U;
        if(resto>512U)resto=512U;
        for(unsigned k=0;k<512;++k)setor[k]=k<resto?q->novo[i*512U+k]:0;
        if(!gravar(ctx,base+1U+i,setor))return BRFS64_TX_IO;
    }
    if(!sync(ctx))return BRFS64_TX_IO;
    for(unsigned i=0;i<512;++i)setor[i]=0;
    le_gravar(setor,MARCA3);le_gravar(setor+4,g);le_gravar(setor+8,h);le_gravar(setor+12,pos);le_gravar(setor+16,count);
    if(!gravar(ctx,base,setor)||!sync(ctx))return BRFS64_TX_INCERTO;
    if(!brfs64_montar(ler,ctx,q->atual,q->cap,&p)||p.geracao!=g||p.banco!=b||p.hash!=h||
       p.bytes!=pos||p.quantidade!=count||!tx_igual(q->atual,q->novo,pos))return BRFS64_TX_INCERTO;
    *saida=(struct brfs64_tx_resultado){antigo,g,b,pos,count,h};
    return BRFS64_TX_OK;
}
#endif
