#ifndef FURYA_ELF_PLANO64_H
#define FURYA_ELF_PLANO64_H
typedef __UINT64_TYPE__ u64;
typedef __UINT32_TYPE__ u32;
typedef unsigned char byte;
#define BASE 0x400000ULL
#define PAG 4096ULL
#define NP 2560U
#define MAX_SEG 16U
#define LIM (BASE+PAG*NP)
struct segmento64 {u64 va,off,arq,mem,flags;};
struct plano64 {
    u64 entrada,phdr,phnum,phent,topo,bias,interp_off,interp_len,dinamico,tls_va,tls_arq,tls_mem,tls_alin,relro_va,relro_mem,nseg,npag;
    struct segmento64 seg[MAX_SEG];
    byte permissoes[NP];
    u64 dinamico_arq,dinamico_mem;
};
_Static_assert(sizeof(struct plano64)==3352,"ABI plano64");
_Static_assert(__builtin_offsetof(struct plano64,permissoes)==776,"ABI permissoes");
_Static_assert(__builtin_offsetof(struct plano64,seg)==136,"ABI segmentos");
#endif
