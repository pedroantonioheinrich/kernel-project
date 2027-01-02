#ifndef P_MEMORIA_H
#define P_MEMORIA_H
/* Núcleo de memória da VM P, comum à ABI i386 e AMD64.
 * Retornos: 1 sucesso, 0 descritor/limite inválido, -1 índice inválido.
 * Nunca escreve destino/SP/PC se falhar. Os ponteiros devem indicar os
 * buffers válidos do processo P (ou NULL), não endereços fornecidos pelo P. */
#define PM_CELULAS 64
#define PM_PILHA 128
#define PM_COD 2048
/* IDs dos oito opcodes básicos: ABI da VM verificada em C. */
#define PM_OP_VALOR 0
#define PM_OP_LER 1
#define PM_OP_GUARDAR 2
#define PM_OP_ZERAR 3
#define PM_OP_SALTO 22
#define PM_OP_FALSO 23
#define PM_OP_VERDADE 24
#define PM_OP_DESCARTAR 26
#define PMB_NAO_TRATADO 0
#define PMB_OK 1
#define PMB_CHEIA -1
#define PMB_VAZIA -2
#define PMB_LOCAL -3
#define PMB_SALTO -4
#define PMB_VETOR -5
#define PMB_ESTADO -6
#define PM_CTX_LOCAIS 0
#define PM_CTX_PILHA (__SIZEOF_POINTER__)
#define PM_CTX_SP (2*__SIZEOF_POINTER__)
#define PM_CTX_PC (3*__SIZEOF_POINTER__)
#define PM_CTX_BASE (4*__SIZEOF_POINTER__)
#define PM_CTX_TOTAL (4*__SIZEOF_POINTER__+4)
#define PM_QUADROS 12
#define PM_QUADRO_BYTES 264
#define PM_QUADRO_RETORNO 256
#define PM_QUADRO_BASE 260
#define PMC_PILHA 0
#define PMC_QUADROS (__SIZEOF_POINTER__)
#define PMC_SP (2*__SIZEOF_POINTER__)
#define PMC_PROF (3*__SIZEOF_POINTER__)
#define PMC_PC (4*__SIZEOF_POINTER__)
#define PMC_TOTAL (5*__SIZEOF_POINTER__)
#define PMC_OK 1
#define PMC_ARGS -1
#define PMC_DEPTH -2
#define PMC_PC_ERRO -3
#define PMC_ESTADO -4
#define PMC_CHEIA -5
#ifndef __ASSEMBLER__
typedef __INT32_TYPE__ pm_i32;
typedef __UINT32_TYPE__ pm_u32;
typedef struct {pm_i32 *locais,*pilha;pm_u32 *sp,*pc;pm_u32 base,total;} pm_contexto;
int p_vm_basico(const pm_contexto *ctx,pm_i32 op,pm_i32 arg);
typedef struct {pm_i32 locais[PM_CELULAS];pm_u32 retorno,base;} pm_quadro;
typedef struct {pm_i32 *pilha;pm_quadro *quadros;pm_u32 *sp,*prof,*pc;pm_u32 total;} pm_chamadas;
int p_vm_chamada(const pm_chamadas *ctx,pm_u32 n,pm_u32 entrada);
int p_vm_retorno(const pm_chamadas *ctx,pm_i32 valor);
int p_vm_empilhar(pm_i32 *pilha,pm_u32 *sp,pm_i32 valor);
int p_vm_retirar(pm_i32 *pilha,pm_u32 *sp,pm_u32 base,pm_i32 *valor);
int p_vm_local(pm_i32 indice);
int p_vm_salto(pm_u32 *pc,pm_u32 total,pm_i32 destino);
int p_vm_referencia(const pm_i32 *locais,pm_u32 arg,pm_u32 *celula);
int p_vm_vetor(pm_u32 arg,pm_i32 indice,pm_u32 *celula);
int p_vm_matriz(pm_u32 arg,pm_i32 linha,pm_i32 coluna,pm_u32 *celula);
#endif
#endif
