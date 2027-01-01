#ifndef FURYA_VFS_TEMPORARIOS64_H
#define FURYA_VFS_TEMPORARIOS64_H
/* /temporarios é RAM privada da VM/processo, nunca um volume persistente.
 * IDs 96..103 são disjuntos dos objetos BRFS (32..95). */
#define TMP64_ID 96U
#define TMP64_MAX 8U
#define TMP64_CAP 4096U
#define TMP64_DIR 25U
#define TMP64_ACCMODE 3U
#define TMP64_CREATE 0x40U
#define TMP64_EXCL 0x80U
#define TMP64_TRUNC 0x200U
#define TMP64_APPEND 0x400U
#define TMP64_DIRECTORY 0x10000U
#define TMP64_VALID_FLAGS 0xb8ec3U
typedef __UINT64_TYPE__ tmp_u64;
struct tmp64_item {
    tmp_u64 tamanho;
    unsigned char ativo,refs,reservado[6];
    char nome[64];
    unsigned char dados[TMP64_CAP];
};
struct tmp64_estado {struct tmp64_item itens[TMP64_MAX];};
_Static_assert(sizeof(struct tmp64_item)==4176,"ABI tmp item");
_Static_assert(__builtin_offsetof(struct tmp64_item,dados)==80,"ABI tmp dados");
_Static_assert(sizeof(struct tmp64_estado)==33408,"ABI tmp estado");
static inline int tmp64_nome_valido(const char *p,tmp_u64 n){
    if(!p||!n||n>63||(n==1&&p[0]=='.')||(n==2&&p[0]=='.'&&p[1]=='.'))return 0;
    for(tmp_u64 i=0;i<n;){
        unsigned char a=(unsigned char)p[i++];
        if(a<32||a==127||a=='/'||a=='\\'||a==':')return 0;
        if(a<128)continue;
        unsigned resto;
        if(a>=0xc2&&a<=0xdf)resto=1;
        else if(a>=0xe0&&a<=0xef)resto=2;
        else if(a>=0xf0&&a<=0xf4)resto=3;
        else return 0;
        if(resto>n-i)return 0;
        unsigned char b=(unsigned char)p[i];
        if((a==0xe0&&b<0xa0)||(a==0xed&&b>=0xa0)||(a==0xf0&&b<0x90)||(a==0xf4&&b>=0x90))return 0;
        while(resto--){b=(unsigned char)p[i++];if((b&0xc0)!=0x80)return 0;}
    }
    return 1;
}
static inline int tmp64_igual(const char *a,tmp_u64 n,const char *b){
    tmp_u64 i=0;
    while(i<n&&a[i]==b[i]&&b[i])++i;
    return i==n&&!b[i];
}
static inline unsigned tmp64_buscar(const struct tmp64_estado *e,const char *nome,tmp_u64 n){
    if(!e||!tmp64_nome_valido(nome,n))return 0;
    for(unsigned i=0;i<TMP64_MAX;++i)
        if(e->itens[i].ativo==1&&tmp64_igual(nome,n,e->itens[i].nome))return TMP64_ID+i;
    return 0;
}
static inline struct tmp64_item *tmp64_objeto(struct tmp64_estado *e,tmp_u64 id){
    if(!e||id<TMP64_ID||id-TMP64_ID>=TMP64_MAX)return 0;
    struct tmp64_item *f=&e->itens[id-TMP64_ID];
    return (f->ativo==1||f->ativo==2)&&f->tamanho<=TMP64_CAP?f:0;
}
static inline void tmp64_zerar_dados(struct tmp64_item *f){
    for(unsigned i=0;i<TMP64_CAP;++i)f->dados[i]=0;
    f->tamanho=0;
}
static inline int tmp64_abrir(struct tmp64_estado *e,const char *nome,tmp_u64 n,unsigned flags){
    if(!e)return -30;
    if(n>63)return -36;
    if(!tmp64_nome_valido(nome,n))return -22;
    unsigned modo=flags&TMP64_ACCMODE;
    if((flags&~TMP64_VALID_FLAGS)||modo==3||
       ((flags&TMP64_EXCL)&&!(flags&TMP64_CREATE))||
       ((flags&TMP64_TRUNC)&&modo==0))return -22;
    unsigned id=tmp64_buscar(e,nome,n);
    if(id){
        if(flags&TMP64_DIRECTORY)return -20;
        if((flags&(TMP64_CREATE|TMP64_EXCL))==(TMP64_CREATE|TMP64_EXCL))return -17;
        struct tmp64_item *f=tmp64_objeto(e,id);
        if(!f)return -5;
        if(flags&TMP64_TRUNC)tmp64_zerar_dados(f);
        return (int)id;
    }
    if(!(flags&TMP64_CREATE))return -2;
    if(flags&TMP64_DIRECTORY)return -22;
    for(unsigned i=0;i<TMP64_MAX;++i){
        struct tmp64_item *f=&e->itens[i];
        if(f->ativo)continue;
        tmp64_zerar_dados(f);
        for(unsigned j=0;j<64;++j)f->nome[j]=j<n?nome[j]:0;
        for(unsigned j=0;j<6;++j)f->reservado[j]=0;
        f->refs=0;
        f->ativo=1;
        return (int)(TMP64_ID+i);
    }
    return -28;
}
#endif
