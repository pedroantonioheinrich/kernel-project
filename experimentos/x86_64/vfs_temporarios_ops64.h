#ifndef FURYA_VFS_TEMPORARIOS_OPS64_H
#define FURYA_VFS_TEMPORARIOS_OPS64_H
/* Operações de diretório/tamanho em temporários. Nenhum acesso a disco.
 * O inode permanece vivo enquanto um descritor o referencia. */
static inline void tmp64_limpar_item(struct tmp64_item *f){
    tmp64_zerar_dados(f);
    for(unsigned j=0;j<64;++j)f->nome[j]=0;
    for(unsigned j=0;j<6;++j)f->reservado[j]=0;
    f->refs=0;
    f->ativo=0;
}
static inline int tmp64_desvincular(struct tmp64_estado *e,tmp_u64 id){
    struct tmp64_item *f=tmp64_objeto(e,id);
    if(!f||f->ativo!=1)return -2;
    if(f->refs>TMP64_MAX)return -5;
    if(f->refs){
        for(unsigned j=0;j<64;++j)f->nome[j]=0;
        f->ativo=2; /* aberto, mas sem nome na árvore */
    }else tmp64_limpar_item(f);
    return 0;
}
static inline int tmp64_renomear(struct tmp64_estado *e,tmp_u64 id,const char *nome,tmp_u64 n,unsigned flags){
    if(flags>1)return -22; /* RENAME_NOREPLACE */
    if(n>63)return -36;
    if(!tmp64_nome_valido(nome,n))return -22;
    struct tmp64_item *f=tmp64_objeto(e,id);
    if(!f||f->ativo!=1)return -2;
    unsigned destino=tmp64_buscar(e,nome,n);
    if(destino){
        if(flags==1)return -17;
        if(destino==id)return 0;
        struct tmp64_item *d=tmp64_objeto(e,destino);
        if(!d||d->ativo!=1||d->refs>TMP64_MAX)return -5;
        /* Todos os parâmetros validados; não há syscall ou preempção
         * durante a troca. Descritores do alvo antigo seguem válidos. */
        int rc=tmp64_desvincular(e,destino);
        if(rc)return rc;
    }
    for(unsigned j=0;j<64;++j)f->nome[j]=j<n?nome[j]:0;
    return 0;
}
static inline int tmp64_truncar(struct tmp64_estado *e,tmp_u64 id,tmp_u64 tamanho){
    if(tamanho>>63)return -22;
    if(tamanho>TMP64_CAP)return -27;
    struct tmp64_item *f=tmp64_objeto(e,id);
    if(!f)return -2;
    if(tamanho<f->tamanho){
        for(tmp_u64 i=tamanho;i<TMP64_CAP;++i)f->dados[i]=0;
    }else{
        for(tmp_u64 i=f->tamanho;i<tamanho;++i)f->dados[i]=0;
    }
    f->tamanho=tamanho;
    return 0;
}
#endif
