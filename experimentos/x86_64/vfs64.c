/* Namespace de RAM: uma árvore real de diretórios e temporários privados,
 * objetos canônicos, aliases e montagem BRFS3 validada pelo kernel.
 * O resolvedor nunca faz E/S diretamente.
 * A ABI recebe apenas caminho copiado/validado pelo kernel. */
#include "vfs64.h"
#include "vfs_temporarios_ops64.h"
#define N(a) (sizeof(a)/sizeof((a)[0]))
enum {
    LIB_COMPAT=4,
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
    {VOLUMES,VFS_BRFS_RAIZ,VFS_DIR,1,VFS_BRFS,"brfs"},
    /* Aliases ocultos na raiz nativa, sem duplicação de objeto ou inode. */
    {VFS_ROOT,BIBLIOTECAS,VFS_DIR,0,0,"lib64"},
    {VFS_ROOT,TEMPORARIOS,VFS_DIR,0,0,"tmp"},
    {VFS_ROOT,USR,VFS_DIR,0,0,"usr"},
    {USR,BIBLIOTECAS,VFS_DIR,1,0,"lib64"},
    /* Debian multiarch: diretório pai oculto na raiz, biblioteca canônica.
     * Sem cópia de módulos nem alteração de propriedade/permissão. */
    {VFS_ROOT,LIB_COMPAT,VFS_DIR,0,0,"lib"},
    {USR,LIB_COMPAT,VFS_DIR,1,0,"lib"},
    {LIB_COMPAT,BIBLIOTECAS,VFS_DIR,1,0,"x86_64-linux-gnu"},
    {COMPAT_LINUX,BIBLIOTECAS,VFS_DIR,1,0,"lib64"},
    {VFS_ROOT,1,VFS_REG,0,0,"furya-fixture.txt"},
    {VFS_ROOT,1,VFS_REG,0,0,"ação-😀.txt"}, /* alias sintético UTF-8, mesmo inode */
    {VFS_ROOT,2,VFS_REG,0,0,"libfurya-demo.so"},
    {VFS_ROOT,3,VFS_REG,0,VFS_MODULO,"libc.so.6"}
};
static int disponivel(const struct entrada *e,vfs_u64 r){return (r&e->recursos)==e->recursos;}
static const struct brfs64_item *item(vfs_u64 id,const struct brfs64_plano *v){
    if(!v||id<VFS_BRFS_INICIO||id-VFS_BRFS_INICIO>=v->quantidade)return 0;
    return &v->itens[id-VFS_BRFS_INICIO];
}
static unsigned pai_item(const struct brfs64_item *e){
    return e->pai==BRFS64_RAIZ?VFS_BRFS_RAIZ:VFS_BRFS_INICIO+e->pai;
}
static const char *nome_item(const struct brfs64_item *e){
    const char *nome=e->caminho;
    for(unsigned i=0;i<63&&e->caminho[i];++i)if(e->caminho[i]=='/')nome=e->caminho+i+1;
    return nome;
}
static int tipo(vfs_u64 id,vfs_u64 r,const struct brfs64_plano *v,struct tmp64_estado *t){
    if(tmp64_objeto(t,id))return VFS_REG;
    const struct brfs64_item *e=item(id,v);
    if(e)return e->tipo==1?VFS_REG:e->tipo==2?VFS_DIR:0;
    if(id==VFS_ROOT)return VFS_DIR;
    for(unsigned i=0;i<N(entradas);++i)
        if(entradas[i].id==id&&disponivel(&entradas[i],r))return entradas[i].tipo;
    return 0;
}
static unsigned pai(vfs_u64 id,vfs_u64 r,const struct brfs64_plano *v,struct tmp64_estado *t){
    if(tmp64_objeto(t,id))return TEMPORARIOS;
    const struct brfs64_item *e=item(id,v);if(e)return pai_item(e);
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
static unsigned filho(vfs_u64 id,const char *nome,vfs_u64 n,vfs_u64 r,const struct brfs64_plano *v,struct tmp64_estado *t){
    if(id==TEMPORARIOS)return tmp64_buscar(t,nome,n);
    if(v&&id>=VFS_BRFS_RAIZ)for(unsigned i=0;i<v->quantidade;++i)
        if(pai_item(&v->itens[i])==id&&igual(nome,n,nome_item(&v->itens[i])))return VFS_BRFS_INICIO+i;
    for(unsigned i=0;i<N(entradas);++i)
        if(entradas[i].pai==id&&disponivel(&entradas[i],r)&&igual(nome,n,entradas[i].nome))
            return entradas[i].id;
    return 0;
}
static vfs_i64 resolver(vfs_u64 id,const char *p,vfs_u64 n,vfs_u64 r,const struct brfs64_plano *v,struct tmp64_estado *t){
    if(!p)return -14;
    if(!n)return -2;
    if(n>4095)return -36;
    /* Valida toda a entrada antes de resolver qualquer alias. */
    for(vfs_u64 i=0;i<n;++i){
        unsigned char c=(unsigned char)p[i];
        if(c<32||c==127||c=='\\'||c==':')return -22;
    }
    if(p[0]=='/')id=VFS_ROOT;
    if(tipo(id,r,v,t)!=VFS_DIR)return -20;
    for(vfs_u64 i=0;i<n;){
        if(p[i]=='/'){if(tipo(id,r,v,t)!=VFS_DIR)return -20;++i;continue;}
        if(tipo(id,r,v,t)!=VFS_DIR)return -20;
        vfs_u64 inicio=i;
        while(i<n&&p[i]!='/')++i;
        vfs_u64 len=i-inicio;
        if(len>255)return -36;
        if(igual(p+inicio,len,"."))continue;
        if(igual(p+inicio,len,"..")){
            if(id==VFS_ROOT)return -13;
            id=pai(id,r,v,t);
            if(!id)return -2;
            continue;
        }
        id=filho(id,p+inicio,len,r,v,t);
        if(!id)return -2; /* não atravessa componente inexistente */
    }
    return (vfs_i64)id;
}
static void registro(struct vfs_registro *s,vfs_u64 id,vfs_u64 prox,int t,const char *nome){
    s->inode=id;s->proximo=prox;s->tipo=(unsigned char)(t==VFS_REG?8:4);
    unsigned i=0;
    for(;i<63&&nome[i];++i)s->nome[i]=nome[i];
    s->tamanho=(unsigned char)i;
    for(;i<64;++i)s->nome[i]=0;
}
static vfs_i64 listar(vfs_u64 id,vfs_u64 pos,vfs_u64 r,struct vfs_registro *s,const struct brfs64_plano *v,struct tmp64_estado *t){
    if(!s)return -14;
    if(tipo(id,r,v,t)!=VFS_DIR)return -20;
    if(pos==0){registro(s,id,1,VFS_DIR,".");return 1;}
    if(pos==1){registro(s,pai(id,r,v,t),2,VFS_DIR,"..");return 1;}
    if(id==TEMPORARIOS){
        if(pos>2+TMP64_MAX)return -22;
        if(!t)return 0;
        for(unsigned i=(unsigned)(pos-2);i<TMP64_MAX;++i){
            struct tmp64_item *f=tmp64_objeto(t,TMP64_ID+i);
            if(f&&f->ativo==1){registro(s,TMP64_ID+i,3+i,VFS_REG,f->nome);return 1;}
        }
        return 0;
    }
    if(v&&id>=VFS_BRFS_RAIZ){
        if(pos>2+v->quantidade)return -22;
        for(unsigned i=(unsigned)(pos-2);i<v->quantidade;++i){
            const struct brfs64_item *e=&v->itens[i];
            if(pai_item(e)!=id)continue;
            registro(s,VFS_BRFS_INICIO+i,3+i,e->tipo==1?VFS_REG:VFS_DIR,nome_item(e));return 1;
        }
        return 0;
    }
    if(pos>2+N(entradas))return -22;
    for(unsigned i=(unsigned)(pos-2);i<N(entradas);++i){
        const struct entrada *e=&entradas[i];
        if(e->pai!=id||!e->visivel||!disponivel(e,r))continue;
        registro(s,e->id,3+i,e->tipo,e->nome);
        return 1;
    }
    return 0;
}
/* Só permite mutação do último componente em /temporarios (ou /tmp).
 * Resolve o pai pela mesma árvore e valida nomes/flags no motor tmp64. */
static vfs_i64 abrir_temporario(vfs_u64 id,const char *p,vfs_u64 n,vfs_u64 r,
                               struct vfs_registro *s,const struct brfs64_plano *v,
                               struct tmp64_estado *t){
    if(!s||!p)return -14;
    if(!n)return -2;
    if(n>4095)return -36;
    if(s->inode>0xffffffffULL)return -22;
    if(p[n-1]=='/')return -20;
    vfs_i64 atual=resolver(id,p,n,r,v,t);
    if(atual==TEMPORARIOS)return -21;
    if(atual>=0&&(atual<TMP64_ID||atual>=TMP64_ID+TMP64_MAX))return -30;
    if(atual<0&&atual!=-2)return atual;
    vfs_u64 inicio=n;
    while(inicio&&p[inicio-1]!='/')--inicio;
    vfs_i64 base=(vfs_i64)id;
    if(inicio)base=resolver(id,p,inicio,r,v,t);
    if(base<0)return base;
    if(base!=TEMPORARIOS)return -30;
    return tmp64_abrir(t,p+inicio,n-inicio,(unsigned)s->inode);
}
static vfs_i64 temporario_por_caminho(vfs_u64 id,const char *p,vfs_u64 n,vfs_u64 r,
                                     const struct brfs64_plano *v,struct tmp64_estado *t){
    vfs_i64 objeto=resolver(id,p,n,r,v,t);
    if(objeto<0)return objeto;
    if(objeto==TEMPORARIOS)return -21;
    if(objeto<TMP64_ID||objeto>=TMP64_ID+TMP64_MAX)return -30;
    return objeto;
}
static vfs_i64 renomear_temporario(vfs_u64 id,const char *p,vfs_u64 n,vfs_u64 r,
                                  const struct vfs_rename_req *q,const struct brfs64_plano *v,
                                  struct tmp64_estado *t){
    if(!q||!q->caminho)return -14;
    if(q->flags>1)return -22;
    vfs_i64 origem=temporario_por_caminho(id,p,n,r,v,t);
    if(origem<0)return origem;
    if(!q->n)return -2;
    if(q->n>4095)return -36;
    if(q->caminho[q->n-1]=='/')return -20;
    vfs_i64 destino=resolver(q->base,q->caminho,q->n,r,v,t);
    if(destino==TEMPORARIOS)return -21;
    if(destino>=0&&(destino<TMP64_ID||destino>=TMP64_ID+TMP64_MAX))return -30;
    if(destino<0&&destino!=-2)return destino;
    vfs_u64 inicio=q->n;
    while(inicio&&q->caminho[inicio-1]!='/')--inicio;
    vfs_i64 base=(vfs_i64)q->base;
    if(inicio)base=resolver(q->base,q->caminho,inicio,r,v,t);
    if(base<0)return base;
    if(base!=TEMPORARIOS)return -30;
    return tmp64_renomear(t,(vfs_u64)origem,q->caminho+inicio,q->n-inicio,(unsigned)q->flags);
}
/* Caminho canônico: aliases apontam ao mesmo objeto e não duplicam cwd.
 * Primeiro mede e valida toda a cadeia de pais; só então publica no buffer
 * supervisor. O diretório raiz tem representação "/" e NUL. */
static vfs_i64 caminho_canonico(vfs_u64 id,vfs_u64 cap,vfs_u64 r,char *out,
                                const struct brfs64_plano *v,struct tmp64_estado *t){
    if(!out)return -14;
    if(tipo(id,r,v,t)!=VFS_DIR)return -20;
    const char *nomes[BRFS64_MAX+8];
    unsigned tamanhos[BRFS64_MAX+8],total=0;
    vfs_u64 bytes=1;
    while(id!=VFS_ROOT){
        if(total>=N(nomes))return -36;
        const struct brfs64_item *e=item(id,v);
        const char *nome=0;
        if(e)nome=nome_item(e);
        else for(unsigned i=0;i<N(entradas);++i)
            if(entradas[i].id==id&&disponivel(&entradas[i],r)){nome=entradas[i].nome;break;}
        if(!nome)return -2;
        unsigned len=0;while(len<64&&nome[len])++len;
        if(!len||len==64||bytes+len+1>4096)return -36;
        nomes[total]=nome;tamanhos[total++]=len;
        bytes+=len+1;
        unsigned anterior=pai(id,r,v,t);
        if(!anterior||anterior==id||tipo(anterior,r,v,t)!=VFS_DIR)return -2;
        id=anterior;
    }
    if(!total)bytes=2;
    if(cap<bytes)return -34;
    unsigned pos=0;
    if(!total)out[pos++]='/';
    while(total){--total;out[pos++]='/';for(unsigned j=0;j<tamanhos[total];++j)out[pos++]=nomes[total][j];}
    out[pos]=0;return (vfs_i64)bytes;
}
/* Estatística de cada namespace privado: RAM temporária, snapshot BRFS
 * somente leitura e catálogo fixo (sem pool alocável de blocos). */
static vfs_i64 pesquisar_fs(vfs_u64 id,vfs_u64 r,struct vfs_statfs *out,const struct brfs64_plano *v,struct tmp64_estado *t){
    if(!out)return -14;
    if(!tipo(id,r,v,t))return -2;
    struct vfs_statfs novo={0};
    novo.bloco=4096;novo.fragmento=4096;novo.flags=2u|4u; /* NOSUID/NODEV */
    if(id==TEMPORARIOS||tmp64_objeto(t,id)){
        if(!t)return -5;
        novo.tipo=VFS_MAGIC_TMP;novo.fsid=VFS_MAGIC_TMP;novo.nome_max=63;
        novo.blocos=TMP64_MAX;novo.arquivos=TMP64_MAX;
        for(unsigned i=0;i<TMP64_MAX;++i){
            if(!t->itens[i].ativo){novo.livres++;novo.arquivos_livres++;}
            else if(!tmp64_objeto(t,TMP64_ID+i))return -5;
        }
        novo.disponiveis=novo.livres;
    }else if(v&&(id==VFS_BRFS_RAIZ||item(id,v))){
        if(v->bytes>BRFS64_CAP)return -5;
        novo.tipo=VFS_MAGIC_BRFS;novo.fsid=VFS_MAGIC_BRFS;novo.nome_max=63;
        novo.blocos=((vfs_u64)v->bytes+4095)/4096;novo.arquivos=(vfs_u64)v->quantidade+1;
        novo.flags|=1; /* ST_RDONLY: snapshot, não capacidade de escrita */
    }else{
        novo.tipo=VFS_MAGIC_RAIZ;novo.fsid=VFS_MAGIC_RAIZ;novo.nome_max=31;
        novo.flags|=1;novo.arquivos=1;
        unsigned int vistos=1u<<VFS_ROOT;
        for(unsigned i=0;i<N(entradas);++i){
            const struct entrada *e=&entradas[i];
            if(!disponivel(e,r))continue;
            unsigned int b=1u<<e->id;
            if(!(vistos&b)){vistos|=b;novo.arquivos++;}
        }
    }
    *out=novo;return 0;
}
__attribute__((section(".text.entrada64"),used))
vfs_i64 vfs64(unsigned op,vfs_u64 id,const char *caminho,vfs_u64 n,
              vfs_u64 recursos,struct vfs_registro *saida,const struct brfs64_plano *v,struct tmp64_estado *t){
    if(recursos&~(vfs_u64)(VFS_MODULO|VFS_BRFS))return -22;
    if(recursos&VFS_BRFS){if(!v||!v->geracao||v->quantidade>BRFS64_MAX)return -22;}
    else v=0;
    if(op==VFS_RESOLVER)return resolver(id,caminho,n,recursos,v,t);
    if(op==VFS_CWD_PATH)return caminho_canonico(id,n,recursos,(char*)saida,v,t);
    if(op==VFS_LISTAR)return listar(id,n,recursos,saida,v,t);
    if(op==VFS_TIPO)return tipo(id,recursos,v,t);
    if(op==VFS_STATFS)return pesquisar_fs(id,recursos,(struct vfs_statfs*)saida,v,t);
    if(op==VFS_TMP_OPEN)return abrir_temporario(id,caminho,n,recursos,saida,v,t);
    if(op==VFS_TMP_FTRUNCATE)return tmp64_truncar(t,id,n);
    if(op==VFS_TMP_RENAME)return renomear_temporario(id,caminho,n,recursos,(const struct vfs_rename_req*)saida,v,t);
    if(op==VFS_TMP_UNLINK||op==VFS_TMP_TRUNCATE){
        vfs_i64 objeto=temporario_por_caminho(id,caminho,n,recursos,v,t);
        if(objeto<0)return objeto;
        if(op==VFS_TMP_UNLINK)return tmp64_desvincular(t,(vfs_u64)objeto);
        if(!saida)return -14;
        return tmp64_truncar(t,(vfs_u64)objeto,saida->inode);
    }
    return -22;
}
