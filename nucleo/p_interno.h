#ifndef P_INTERNO_H
#define P_INTERNO_H
#include "programas.h"
#define P_COD_MAX 512
#define P_CELULAS 64
#define P_VARS 32
#define P_FUNCOES 8
#define P_PARAMS 8
#define P_QUADROS 12
#define P_PILHA 128
#define P_TEXTOS 2048
#define P_PASSOS_MAX 100000u
typedef enum {
    P_VALOR,P_LER,P_GUARDAR,P_ZERAR,P_LER_VETOR,P_GUARDAR_VETOR,
    P_SOMAR,P_SUBTRAIR,P_MULTIPLICAR,P_DIVIDIR,P_RESTO,P_NEGAR,P_NAO,P_BOOL,
    P_IGUAL,P_DIFERENTE,P_MENOR,P_MAIOR,P_MENOR_IGUAL,P_MAIOR_IGUAL,P_TEXTO_IGUAL,P_TEXTO_DIFERENTE,
    P_SALTO,P_SALTO_FALSO,P_SALTO_VERDADE,P_CHAMAR,P_DESCARTAR,
    P_EXIBIR,P_EXIBIR_TEXTO,P_RETORNAR
} p_operacao;
typedef struct {p_operacao op;int32_t arg;uint16_t linha,coluna;} p_instrucao;
typedef struct {char nome[24];uint16_t entrada,parametros;} p_funcao;
typedef struct {
    p_instrucao instrucoes[P_COD_MAX];unsigned tamanho,entrada;
    p_funcao funcoes[P_FUNCOES];unsigned total_funcoes;
    char textos[P_TEXTOS];unsigned texto_usado;
} p_codigo;
typedef struct {int32_t locais[P_CELULAS];unsigned retorno,base;} p_quadro;
typedef struct {
    info_programa info;p_codigo codigo;
    p_quadro quadros[P_QUADROS];unsigned profundidade,pc,sp;
    int32_t pilha[P_PILHA];
} p_processo;
bool p_compilar(p_codigo *codigo,const char *fonte);
void p_passo(p_processo *p);
void p_prefixo(const p_processo *p);
#endif
