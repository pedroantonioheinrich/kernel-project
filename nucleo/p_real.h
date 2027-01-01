#ifndef P_REAL_H
#define P_REAL_H
#include "comum.h"
/* Decimal fixo assinado com 4 casas. O núcleo nunca executa FPU de usuário. */
#define P_REAL_ESCALA 10000
bool p_real_ler(const char *s,int32_t *valor);
bool p_real_de_inteiro(int32_t n,int32_t *valor);
bool p_real_calcular(char op,int32_t a,int32_t b,int32_t *valor);
bool p_real_raiz(int32_t n,int32_t *valor);
bool p_real_potencia(int32_t n,int32_t exp,int32_t *valor);
int32_t p_real_arredondar(int32_t n);
void p_real_texto(int32_t n,char saida[20]);
#endif
