#ifndef P_MEMORIA_H
#define P_MEMORIA_H
/* Núcleo de memória da VM P, comum à ABI i386 e AMD64.
 * Retornos: 1 sucesso, 0 descritor/limite inválido, -1 índice inválido.
 * Nunca escreve destino/SP/PC se falhar. Os ponteiros devem indicar os
 * buffers válidos do processo P (ou NULL), não endereços fornecidos pelo P. */
#define PM_CELULAS 64
#define PM_PILHA 128
#define PM_COD 2048
#ifndef __ASSEMBLER__
typedef __INT32_TYPE__ pm_i32;
typedef __UINT32_TYPE__ pm_u32;
int p_vm_empilhar(pm_i32 *pilha,pm_u32 *sp,pm_i32 valor);
int p_vm_retirar(pm_i32 *pilha,pm_u32 *sp,pm_u32 base,pm_i32 *valor);
int p_vm_local(pm_i32 indice);
int p_vm_salto(pm_u32 *pc,pm_u32 total,pm_i32 destino);
int p_vm_referencia(const pm_i32 *locais,pm_u32 arg,pm_u32 *celula);
int p_vm_vetor(pm_u32 arg,pm_i32 indice,pm_u32 *celula);
int p_vm_matriz(pm_u32 arg,pm_i32 linha,pm_i32 coluna,pm_u32 *celula);
#endif
#endif
