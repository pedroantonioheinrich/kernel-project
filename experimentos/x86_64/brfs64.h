#ifndef FURYA_BRFS64_H
#define FURYA_BRFS64_H
typedef __UINT32_TYPE__ br_u32;
typedef __UINT64_TYPE__ br_u64;
typedef unsigned char br_byte;
#define BRFS64_MAX 64U
#define BRFS64_CAP (8319U*512U)
#define BRFS64_RAIZ 0xffffffffU
struct brfs64_item {
    br_u32 tipo,tamanho,offset,pai;
    char caminho[64];
};
struct brfs64_plano {
    br_u32 geracao,banco,bytes,quantidade,hash,reservado;
    struct brfs64_item itens[BRFS64_MAX];
};
_Static_assert(sizeof(struct brfs64_item)==80,"ABI BRFS item");
_Static_assert(__builtin_offsetof(struct brfs64_plano,itens)==24,"ABI BRFS plano");
_Static_assert(sizeof(struct brfs64_plano)==5144,"ABI BRFS plano tamanho");
typedef int (*brfs64_ler)(void *ctx,br_u32 setor,br_byte *destino);
int brfs64_montar(brfs64_ler ler,void *ctx,br_byte *buffer,br_u64 cap,struct brfs64_plano *saida);
#endif
