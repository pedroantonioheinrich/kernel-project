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
#ifdef BRFS64_TX
/* Motor de transação separado do leitor estável. Chamador exclusivo;
 * callbacks de escrita/sync devem garantir o tamanho e a durabilidade do setor. */
typedef int (*brfs64_gravar)(void *ctx,br_u32 setor,const br_byte *dados);
typedef int (*brfs64_sync)(void *ctx);
enum brfs64_operacao {BRFS64_PUT=1,BRFS64_MKDIR=2,BRFS64_DELETE=3,BRFS64_RENAME=4};
enum brfs64_tx_status {BRFS64_TX_INCERTO=-2,BRFS64_TX_IO=-1,BRFS64_TX_REJEITADO=0,BRFS64_TX_OK=1};
struct brfs64_tx_pedido {
    br_u32 operacao,geracao_esperada,banco_esperado,tamanho;
    char caminho[64],destino[64];
    const br_byte *dados;
    br_byte *atual,*novo;
    br_u64 cap;
};
struct brfs64_tx_resultado {
    br_u32 anterior,geracao,banco,bytes,quantidade,hash;
};
int brfs64_transacao(brfs64_ler ler,brfs64_gravar gravar,brfs64_sync sync,void *ctx,
                     const struct brfs64_tx_pedido *pedido,struct brfs64_tx_resultado *resultado);
#endif
#endif
