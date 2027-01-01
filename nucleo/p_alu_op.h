#ifndef P_ALU_OP_H
#define P_ALU_OP_H
/* IDs do bytecode; verificados contra p_operacao na VM. */
#define PA_SOMA 6
#define PA_SUB 7
#define PA_MUL 8
#define PA_DIV 9
#define PA_MOD 10
#define PA_NEG 11
#define PA_NAO 12
#define PA_BOOL 13
#define PA_EQ 14
#define PA_NE 15
#define PA_LT 16
#define PA_GT 17
#define PA_LE 18
#define PA_GE 19
#define PA_ABS 33
#define PA_OK 0
#define PA_OVERFLOW 1
#define PA_ZERO 2
#define PA_INVALIDO 3
#ifndef __ASSEMBLER__
#include "comum.h"
int p_alu_exec(int op,int32_t a,int32_t b,int32_t *valor);
int p_alu_comparar_misto(int op,int32_t a,int32_t b,int flags,int32_t *valor);
#endif
#endif
