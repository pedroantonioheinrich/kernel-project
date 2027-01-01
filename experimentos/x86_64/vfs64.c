/* Namespace de RAM somente leitura: uma árvore real de diretórios virtuais,
 * objetos canônicos e aliases de compatibilidade. Sem acesso a disco/host.
 * A ABI recebe apenas caminho copiado/validado pelo kernel. */
#include "vfs64.h"
#define N(a) (sizeof(a)/sizeof((a)[0]))
enum {
    SISTEMA=17, BIBLIOTECAS=18, PROGRAMAS=19, USUARIOS=20, SESSAO=21,
    DOCUMENTOS=22, DADOS=23, CONFIG=24, TEMPORARIOS=25, VOLUMES=26,
    COMPAT=27, COMPAT_LINUX=28, COMPAT_WINDOWS=29, USR=30
};
struct entrada {
    unsigned char pai,id,tipo,visivel,recursos;
    char nome[32];
};
/* Não guardar ponteiros absolutos num binário freestanding relocável.
 * Cada nome canônico aparece uma única vez no seu diretório. */
static const struct entrada entradas[]={
    {VFS_ROOT,SISTEMA,VFS_DIR,1,0,"sistema"},
    {VFS_ROOT,PROGRAMAS,VFS_DIR,1,0,"programas"},
    {VFS_ROOT,USUARIOS,VFS_DIR,1,0,"usuarios"},
    {VFS_ROOT,DADOS,VFS_DIR,1,0,"dados"},
    {VFS_ROOT,CONFIG,VFS_DIR,1,0,"config"},
    {VFS_ROOT,TEMPORARIOS,VFS_DIR,1,0,"temporarios"},
    {VFS_ROOT,VOLUMES,VFS_DIR,1,0,"volumes"},
    {VFS_ROOT,COMPAT,VFS_DIR,1,0,"compat"},
    {SISTEMA,BIBLIOTECAS,VFS_DIR,1,0,"bibliotecas"},
    {USUARIOS,SESSAO,VFS_DIR,1,0,"sessao"},
    {SESSAO,DOCUMENTOS,VFS_DIR,1,0,"documentos"},
    {DOCUMENTOS,1,VFS_REG,1,0,"furya-fixture.txt"},
    {BIBLIOTECAS,2,VFS_REG,1,0,"libfurya-demo.so"},
    {BIBLIOTECAS,3,VFS_REG,1,VFS_MODULO,"libc.so.6"},
    {COMPAT,COMPAT_LINUX,VFS_DIR,1,0,"linux"},
    {COMPAT,COMPAT_WINDOWS,VFS_DIR,1,0,"windows"},
    /* Aliases ocultos na raiz nativa, sem duplicação de objeto ou inode. */
    {VFS_ROOT,BIBLIOTECAS,VFS_DIR,0,0,"lib64"},
    {VFS_ROOT,USR,VFS_DIR,0,0,"usr"},
    {USR,BIBLIOTECAS,VFS_DIR,1,0,"lib64"},
    {COMPAT_LINUX,BIBLIOTECAS,VFS_DIR,1,0,"lib64"},
    {VFS_ROOT,1,VFS_REG,0,0,"furya-fixture.txt"},
    {VFS_ROOT,2,VFS_REG,0,0,"libfurya-demo.so"},
    {VFS_ROOT,3,VFS_REG,0,VFS_MODULO,"libc.so.6"}
};
static int disponivel(const struct entrada *e,vfs_u64 r){return (r&e->recursos)==e->recursos;}
static int tipo(vfs_u64 id,vfs_u64 r){
    if(id==VFS_ROOT)return VFS_DIR;
    for(unsigned i=0;i<N(entradas);++i)
        if(entradas[i].id==id&&disponivel(&entradas[i],r))return entradas[i].tipo;
    return 0;
}
static unsigned pai(vfs_u64 id,vfs_u64 r){
    if(id==VFS_ROOT)return VFS_ROOT;
    for(unsigned i=0;i<N(entradas);++i)
        if(entradas[i].id==id&&disponivel(&entradas[i],r))return entradas[i].pai;
    return 0;
}
static int igual(const char *a,vfs_u64 n,const char *b){
    vfs_u64 i=0;
    while(i<n&&b[i]&&a[i]==b[i])++i;
    return i==n&&!b[i];
}
static unsigned filho(vfs_u64 id,const char *nome,vfs_u64 n,vfs_u64 r){
    for(unsigned i=0;i<N(entradas);++i)
        if(entradas[i].pai==id&&disponivel(&entradas[i],r)&&igual(nome,n,entradas[i].nome))
            return entradas[i].id;
    return 0;
}
static vfs_i64 resolver(vfs_u64 id,const char *p,vfs_u64 n,vfs_u64 r){
    if(!p)return -14;
    if(!n)return -2;
    if(n>4095)return -36;
    /* Valida toda a entrada antes de resolver qualquer alias. */
    for(vfs_u64 i=0;i<n;++i){
        unsigned char c=(unsigned char)p[i];
        if(c<32||c==127||c=='\\'||c==':')return -22;
    }
    if(p[0]=='/')id=VFS_ROOT;
    if(tipo(id,r)!=VFS_DIR)return -20;
    for(vfs_u64 i=0;i<n;){
        if(p[i]=='/'){if(tipo(id,r)!=VFS_DIR)return -20;++i;continue;}
        if(tipo(id,r)!=VFS_DIR)return -20;
        vfs_u64 inicio=i;
        while(i<n&&p[i]!='/')++i;
        vfs_u64 len=i-inicio;
        if(len>255)return -36;
        if(igual(p+inicio,len,"."))continue;
        if(igual(p+inicio,len,"..")){
            if(id==VFS_ROOT)return -13;
            id=pai(id,r);
            if(!id)return -2;
            continue;
        }
        id=filho(id,p+inicio,len,r);
        if(!id)return -2; /* não atravessa componente inexistente */
    }
    return (vfs_i64)id;
}
static void registro(struct vfs_registro *s,vfs_u64 id,vfs_u64 prox,int t,const char *nome){
    s->inode=id;s->proximo=prox;s->tipo=(unsigned char)(t==VFS_REG?8:4);
    unsigned i=0;
    for(;i<31&&nome[i];++i)s->nome[i]=nome[i];
    s->tamanho=(unsigned char)i;
    for(;i<32;++i)s->nome[i]=0;
}
static vfs_i64 listar(vfs_u64 id,vfs_u64 pos,vfs_u64 r,struct vfs_registro *s){
    if(!s)return -14;
    if(tipo(id,r)!=VFS_DIR)return -20;
    if(pos==0){registro(s,id,1,VFS_DIR,".");return 1;}
    if(pos==1){registro(s,pai(id,r),2,VFS_DIR,"..");return 1;}
    if(pos>2+N(entradas))return -22;
    for(unsigned i=(unsigned)(pos-2);i<N(entradas);++i){
        const struct entrada *e=&entradas[i];
        if(e->pai!=id||!e->visivel||!disponivel(e,r))continue;
        registro(s,e->id,3+i,e->tipo,e->nome);
        return 1;
    }
    return 0;
}
__attribute__((section(".text.entrada64"),used))
vfs_i64 vfs64(unsigned op,vfs_u64 id,const char *caminho,vfs_u64 n,
              vfs_u64 recursos,struct vfs_registro *saida){
    if(recursos&~(vfs_u64)VFS_MODULO)return -22;
    if(op==VFS_RESOLVER)return resolver(id,caminho,n,recursos);
    if(op==VFS_LISTAR)return listar(id,n,recursos,saida);
    if(op==VFS_TIPO)return tipo(id,recursos);
    return -22;
}
