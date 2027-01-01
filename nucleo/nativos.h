#ifndef NATIVOS_H
#define NATIVOS_H
#include "comum.h"
#include "paginacao.h"
#include "ambiente.h"
typedef struct{
    uint32_t edi,esi,ebp,esp_ignorado,ebx,edx,ecx,eax;
    uint32_t eip,cs,eflags,esp,ss;
} contexto_usuario;
_Static_assert(sizeof(contexto_usuario)==52,"Quadro de interrupção incompatível");
_Static_assert(offsetof(contexto_usuario,cs)==36,"Posição de CS incompatível");
typedef enum{NAT_LIVRE,NAT_PRONTO,NAT_EXECUTANDO,NAT_FINALIZADO,NAT_FALHOU,NAT_PARADO,NAT_DORMINDO} estado_nativo;
typedef struct{
    uint32_t pid,fatias,chamadas,vetor,erro,referencia,ipc_pendentes,pai;
    int32_t retorno;estado_nativo estado;const char *nome;
} info_nativo;
bool nativo_iniciar(const char *nome);
bool nativo_iniciar_ambiente(const char *nome,const ambiente_processo *ambiente);
bool nativo_instalar(const char *nome);
bool nativo_iniciar_arquivo(const char *caminho);
bool nativo_iniciar_arquivo_args(const char *caminho,const char *argumentos);
bool nativo_iniciar_arquivo_args_ambiente(const char *caminho,const char *argumentos,const ambiente_processo *ambiente);
void nativos_executar(void);
void nativos_ipc_status(void);
uint32_t nativos_ativos(void);
uint32_t nativo_ultimo_pid(void);
const info_nativo *nativo_info(unsigned i);
bool nativo_encerrar(uint32_t pid);
void nativo_relogio(contexto_usuario *ctx);
uint32_t nativo_chamada(contexto_usuario *ctx);
void nativo_excecao(uint32_t vetor,uint32_t erro,uint32_t eip);
/* Entrada explícita de uma linha no terminal; nenhuma tecla de outras janelas. */
bool nativo_console_tecla(uint16_t tecla);
const char *nativo_console_edicao(void);
void nativo_console_cancelar(void);
#endif
