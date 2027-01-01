#ifndef P_INTERNO_H
#define P_INTERNO_H
#include "programas.h"
#include "console_usuario.h"
#include "p_real.h"
#define P_COD_MAX 2048
#define P_UNIDADES_MAX 8u
typedef struct {const char *nome,*fonte;} p_unidade;
#define P_CELULAS 64
#define P_VARS 32
#define P_FUNCOES 8
#define P_REFINAMENTOS 32u
#define P_TESTES_MAX 8u
#define P_MODELOS_MAX 8u
#define P_PARAMS 8
#define P_QUADROS 12
#define P_PONTOS_MAX 8u
#define P_DEBUG_VARS_MAX 256u
#define P_GLOBAIS_MAX 32u
#define P_PILHA 128
#define P_TEXTOS 2048
#define P_PASSOS_MAX 100000u
#define P_CADEIAS 64u
#define P_CADEIA_BYTES 512u
#define P_CADEIA_BASE INT32_MIN
typedef enum {
    P_VALOR,P_LER,P_GUARDAR,P_ZERAR,P_LER_VETOR,P_GUARDAR_VETOR,
    P_SOMAR,P_SUBTRAIR,P_MULTIPLICAR,P_DIVIDIR,P_RESTO,P_NEGAR,P_NAO,P_BOOL,
    P_IGUAL,P_DIFERENTE,P_MENOR,P_MAIOR,P_MENOR_IGUAL,P_MAIOR_IGUAL,P_TEXTO_IGUAL,P_TEXTO_DIFERENTE,
    P_SALTO,P_SALTO_FALSO,P_SALTO_VERDADE,P_CHAMAR,P_DESCARTAR,
    P_EXIBIR,P_EXIBIR_TEXTO,P_RETORNAR,
    P_JUNTAR,P_TAMANHO_TEXTO,P_INTEIRO_TEXTO,P_ABSOLUTO,P_AMBIENTE,P_LER_CONSOLE,P_LER_MATRIZ,P_GUARDAR_MATRIZ,P_LER_CONSOLE_VETOR,P_LER_CONSOLE_MATRIZ, P_FS_LER, P_FS_ESCREVER, P_FS_EXISTE, P_REAL_CONVERTER, P_REAL_TEXTO, P_EXIBIR_REAL, P_REAL_RAIZ, P_REAL_POTENCIA, P_REAL_ARREDONDAR, P_AGORA, P_ESPERAR, P_ALEATORIO, P_HTTP_GET, P_HTTP_TRECHO, P_GUARDA_REFINAMENTO, P_TESTE_INICIO, P_TESTE_FIM, P_TESTE_RESUMO, P_PROVER, P_AFIRMAR, P_MODELO_RELATORIO,P_ARG_CONTAR,P_ARG_OBTER,P_INDICE_LIMITE,P_COPIAR_REGISTRO,P_EMPILHAR_REGISTRO,P_GUARDAR_REGISTRO,P_RETORNAR_REGISTRO,P_FALHA_RETORNO,P_TEXTO_INT,P_TEXTO_REAL,P_TEXTO_CONTEM,P_TEXTO_CARACTERES,P_TEXTO_TRECHO,P_TEXTO_MAIUSC,P_TEXTO_MINUSC,P_TEXTO_TROCAR,P_FALHA_RETORNO_REFINADO,P_LER_REF,P_GUARDAR_REF,P_LER_GLOBAL,P_GUARDAR_GLOBAL,P_DATA_HORA,P_IPC_PUBLICAR,P_IPC_LOCALIZAR,P_IPC_ENVIAR,P_IPC_ENVIAR_HEX,P_IPC_RECEBER,P_IPC_RECEBER_HEX,P_IPC_STATUS,P_IPC_ORIGEM,P_IPC_FECHAR,P_JSON_VALIDAR,P_JSON_CONTAR,P_JSON_EXISTE,P_JSON_OBTER,P_JSON_INDICE,P_FS_LISTAR,P_FS_REMOVER,P_FS_RENOMEAR,P_FS_ANEXAR,P_FS_TAMANHO,P_FS_TRECHO,P_ZERAR_GLOBAL,P_LER_GLOBAL_INDICE,P_GUARDAR_GLOBAL_INDICE,P_EMPILHAR_GLOBAL_REGISTRO,P_GUARDAR_GLOBAL_REGISTRO,P_TEXTO_APARAR,P_TEXTO_COMECA,P_TEXTO_TERMINA,P_TEXTO_REPETIR,P_TEXTO_PARTES,P_TEXTO_PARTE,P_GRAF_ABRIR,P_GRAF_LIMPAR,P_GRAF_RET,P_GRAF_TEXTO,P_GRAF_APRES,P_GRAF_TECLA,P_GRAF_FECHAR,P_COR_RGB,P_GRAF_LINHA,P_GRAF_CIRCULO,P_GRAF_CLIQUE,P_GRAF_PONTEIRO
} p_operacao;
#define P_REAL_ESQ 1
#define P_REAL_DIR 2
typedef struct {p_operacao op;int32_t arg;uint16_t linha,coluna;uint8_t unidade;} p_instrucao;
typedef enum {P_TIPO_INTEIRO,P_TIPO_TEXTO,P_TIPO_VAZIO,P_TIPO_REAL} p_tipo;
enum {P_EFX_IO=1,P_EFX_FS=2,P_EFX_REDE=4,P_EFX_RELOGIO=8,P_EFX_HARDWARE=16,P_EFX_ALEATORIO=32,P_EFX_ESTADO=64,P_EFX_IPC=128};
typedef struct {
    char nome[24];uint16_t entrada,parametros;
    uint8_t retorno,tipos[P_PARAMS],logicos,efeitos_declarados,efeitos_reais;
    uint8_t registro_retorno,registro_param[P_PARAMS],argumentos_celulas;
    uint8_t refinamento_retorno,refinamento_param[P_PARAMS];bool retorno_logico,efeitos_explicitos;
} p_funcao;
enum {P_DEP_LOGICO=1,P_DEP_REGISTRO=2,P_DEP_VETOR=4,P_DEP_CONST=8,P_DEP_ALIAS=16};
typedef struct {char nome[24];uint16_t inicio,fim,movido;uint8_t base,tipo,n,flags,ref,colunas;} p_debug_var;
typedef struct {
    p_instrucao instrucoes[P_COD_MAX];unsigned tamanho,entrada;
    p_funcao funcoes[P_FUNCOES];unsigned total_funcoes;
    char textos[P_TEXTOS];unsigned texto_usado;
    char unidades[P_UNIDADES_MAX][64];unsigned total_unidades;
    struct {int32_t min,max;} refinamentos[P_REFINAMENTOS];unsigned total_refinamentos;
    struct {char nome[24];unsigned fim;} testes[P_TESTES_MAX];unsigned total_testes;
    struct {char nome[24];uint8_t alcancaveis,total;} modelos[P_MODELOS_MAX];unsigned total_modelos;
    p_debug_var debug_vars[P_DEBUG_VARS_MAX];unsigned total_debug_vars;bool debug_incompleto;
    p_debug_var globais[P_GLOBAIS_MAX];uint8_t global_colunas[P_GLOBAIS_MAX];unsigned total_globais;
} p_codigo;
typedef struct {int32_t locais[P_CELULAS];unsigned retorno,base;} p_quadro;
typedef struct {
    info_programa info;p_codigo codigo;ambiente_processo ambiente;p_argumentos argumentos;
    p_quadro quadros[P_QUADROS];unsigned profundidade,pc,sp;
    int32_t pilha[P_PILHA];
    struct {bool usada;char texto[P_CADEIA_BYTES];} cadeias[P_CADEIAS];
    unsigned coletas;
    int32_t globais[P_GLOBAIS_MAX],globais_teste[P_GLOBAIS_MAX];uint32_t globais_definidas;
    int32_t globais_ag[P_GLOBAIS_MAX][P_CELULAS],globais_ag_teste[P_GLOBAIS_MAX][P_CELULAS];
    unsigned ipc_slot;bool ipc_valido;int32_t ipc_status;uint32_t ipc_origem;
    struct {uint16_t linha;uint8_t unidade;} pontos[P_PONTOS_MAX];
    uint16_t dep_ignorar_linha;uint8_t dep_ignorar_unidade;
    bool entrada_pendente,entrada_aberta,dormindo,rede_pendente,rede_trecho;unsigned entrada_base,entrada_tipo;uint32_t acordar,aleatorio;
    bool em_teste;unsigned teste_atual,teste_falhas,testes_ok,testes_falhos,provedores;
    int32_t prov_fs,prov_rede,prov_relogio,prov_aleatorio;
} p_processo;
bool p_compilar(p_codigo *codigo,const char *fonte);
bool p_compilar_unidades(p_codigo *codigo,const p_unidade *unidades,unsigned total,p_diagnostico *d,bool mostrar,bool permitir_usar);
bool p_compilar_arquivo(p_codigo *codigo,const char *caminho,const char *fonte,p_diagnostico *d,bool mostrar);
bool p_compilar_detalhado(p_codigo *codigo,const char *fonte,p_diagnostico *d,bool mostrar);
/* Arquivos de texto privados do fonte principal, sem acesso ao hospedeiro.
 * Retorno negativo indica erro; leitura/escrita retorna tamanho em bytes. */
int32_t p_fs_ler(const char *fonte,const char *nome,char *saida,unsigned cap);
int32_t p_fs_escrever(const char *fonte,const char *nome,const char *dados,unsigned n);
int32_t p_fs_existe(const char *fonte,const char *nome);
int32_t p_fs_listar(const char *fonte,char *saida,unsigned cap);
int32_t p_fs_remover(const char *fonte,const char *nome);
int32_t p_fs_renomear(const char *fonte,const char *origem,const char *destino);
int32_t p_fs_anexar(const char *fonte,const char *nome,const char *dados,unsigned n);
int32_t p_fs_tamanho(const char *fonte,const char *nome);
int32_t p_fs_ler_trecho(const char *fonte,const char *nome,unsigned off,unsigned max,char *saida,unsigned cap);
int32_t p_fs_texto_trecho(const char *dados,unsigned n,unsigned off,unsigned max,char *saida,unsigned cap);
uint32_t p_tempo_pulsos(void);
bool p_data_hora(char saida[20]);
/* O único transporte TCP é compartilhado; a posse é vinculada ao PID P.
 * Atualizar retorna -11 enquanto pendente e tamanho ou erro ao concluir. */
int32_t p_http_iniciar(uint32_t pid,const char *url);
int32_t p_http_atualizar(uint32_t pid,char *saida,unsigned cap,bool permitir_trecho,bool *parcial);
void p_http_cancelar(uint32_t pid);
void p_ipc_preparar(p_processo *p,unsigned indice);
void p_ipc_cancelar(p_processo *p);
int32_t p_ipc_publicar(p_processo *p,const char *nome,unsigned n);
int32_t p_ipc_localizar(p_processo *p,const char *nome,unsigned n);
int32_t p_ipc_enviar(p_processo *p,uint32_t destino,const void *dados,unsigned n);
int32_t p_ipc_receber(p_processo *p,void *dados,unsigned cap,uint32_t *origem);
int32_t p_ipc_fechar(p_processo *p);
int32_t p_grafico_abrir(uint32_t pid);
int32_t p_grafico_retangulo(uint32_t pid,int32_t x,int32_t y,int32_t l,int32_t a,int32_t cor);
int32_t p_grafico_texto(uint32_t pid,int32_t x,int32_t y,int32_t cor,const char *texto);
int32_t p_grafico_apresentar(uint32_t pid);
int32_t p_grafico_tecla(uint32_t pid);
int32_t p_grafico_fechar(uint32_t pid);
int32_t p_grafico_linha(uint32_t pid,int32_t x,int32_t y,int32_t fx,int32_t fy,int32_t cor);
int32_t p_grafico_circulo(uint32_t pid,int32_t x,int32_t y,int32_t r,int32_t cor);
int32_t p_grafico_clique(uint32_t pid);
int32_t p_grafico_ponteiro(uint32_t pid);
bool p_grafico_ativo(uint32_t pid);

void p_passo(p_processo *p);
void p_prefixo(const p_processo *p);
#endif
