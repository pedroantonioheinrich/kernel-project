/* Imagem i386 relocável por posição, copiada para código RX do BRX.
 * Reutiliza a fonte Assembly da ALU; mesmo o teste host AMD64 monta i386.
 * Nomes distintos, nunca chamadas do kernel a partir deste bloco. */
#define P_NUM_MODELO 1
#undef __x86_64__
#define p_alu_exec modelo_alu_exec
#define p_alu_comparar_misto modelo_alu_comparar_misto
#define p_real_de_inteiro modelo_real_de_inteiro
#define p_real_calcular modelo_real_calcular
#define p_real_ler modelo_real_ler
#define p_real_texto modelo_real_texto
#define p_real_raiz modelo_real_raiz
#define p_real_potencia modelo_real_potencia
#define p_real_arredondar modelo_real_arredondar
.code32
#include "p_numerico.S"
