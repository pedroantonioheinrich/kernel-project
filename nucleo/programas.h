#ifndef PROGRAMAS_H
#define PROGRAMAS_H
#include "comum.h"
#include "ambiente.h"
#define PROG_MAX 4
#define P_ARGS_MAX 9u
#define P_ARG_BYTES 96u
typedef struct {unsigned n;char itens[P_ARGS_MAX][P_ARG_BYTES];} p_argumentos;
bool programa_argumentos_linha(const char *linha,p_argumentos *args);
bool programa_argumentos_vetor(unsigned n,char *const *v,p_argumentos *args);
typedef enum {PROG_LIVRE,PROG_EXECUTANDO,PROG_FINALIZADO,PROG_FALHOU,PROG_PARADO} estado_programa;
typedef struct {uint32_t pid,passos;estado_programa estado;bool depuracao_pausada;int32_t retorno;char nome[64];} info_programa;
typedef struct {bool verificado,erro;uint16_t linha,coluna;uint32_t pos;char arquivo[64],mensagem[128];} p_diagnostico;
bool programa_verificar(const char *fonte,p_diagnostico *d);
bool programa_verificar_arquivo(const char *caminho,const char *fonte,p_diagnostico *d);
bool programa_resolver_modulo(const char *pasta,const char *raiz,const char *relativo,char *saida);
bool programa_iniciar_detalhado(const char *caminho,const char *fonte,p_diagnostico *d);
bool programa_iniciar_detalhado_ambiente(const char *caminho,const char *fonte,p_diagnostico *d,const ambiente_processo *ambiente);
bool programa_iniciar_detalhado_args(const char *caminho,const char *fonte,p_diagnostico *d,const ambiente_processo *ambiente,const p_argumentos *args);
const char *programa_exemplo(const char *nome,const char **caminho);
const char *programa_exemplo_nome(unsigned indice);
bool programa_iniciar(const char *caminho,const char *fonte);
void programas_atualizar(void);
const info_programa *programa_info(unsigned i);
bool programa_parar(uint32_t pid);
bool programa_debug_estado(uint32_t pid);
bool programa_debug_pausar(uint32_t pid);
bool programa_debug_passo(uint32_t pid,bool linha);
bool programa_debug_continuar(uint32_t pid);
bool programa_debug_local(uint32_t pid,unsigned celula);
bool programa_debug_ponto(uint32_t pid,unsigned linha,const char *unidade,bool remover);
bool programa_debug_pontos(uint32_t pid);
bool programa_debug_variaveis(uint32_t pid,const char *nome);
bool programa_debug_elemento(uint32_t pid,const char *nome,uint32_t linha,bool duas,uint32_t coluna);
unsigned programas_ipc_status(void);
uint32_t programas_ativos(void);
uint32_t programa_ultimo_pid(void);
#endif
