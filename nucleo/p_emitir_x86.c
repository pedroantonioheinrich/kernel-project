/* Backend inicial P -> instruções x86 reais de um BRX, sem compilador
 * externo. O frontend P já valida sintaxe/tipos; o backend independente
 * verifica o recorte, limites de código/pilha e todos os destinos. */
#include "p_emitir_x86.h"
#include "p_lexer.h"
#include "brx.h"
#include "paginacao.h"

enum {DEST_FUNCAO=0xff00,DEST_OVER=0xffa0,DEST_ZERO,DEST_TEXTO,DEST_PILHA,DEST_IMPRIMIR,DEST_LITERAL,
      DEST_BASE_TEXTO,DEST_ADDR_ERRO_TEXTO,DEST_MSG_OVER,DEST_MSG_ZERO,DEST_MSG_TEXTO,DEST_MSG_PILHA,
      DEST_INDICE,DEST_MSG_INDICE,DEST_REGISTRO,DEST_MSG_REGISTRO,DEST_REAL_ERRO,DEST_MSG_REAL,DEST_REAL_INT,DEST_REAL_CALC,DEST_REAL_TEXTO,DEST_REAL_RAIZ,DEST_REAL_POT,DEST_REAL_ARRED,DEST_MISTO,DEST_REAL_LER,DEST_SEM_RETORNO,DEST_MSG_SEM_RETORNO,DEST_REF,DEST_MSG_REF,DEST_GLOBAL,DEST_MSG_GLOBAL,DEST_REFINADO,DEST_MSG_REFINADO,DEST_SEM_REFINADO,DEST_MSG_SEM_REFINADO,DEST_TEXTO_OP,DEST_CADEIA,DEST_MSG_CADEIA,DEST_CONVERTER,DEST_MSG_CONVERTER,DEST_UNICODE,DEST_RESOLVER,DEST_ALOCAR,DEST_UNICODE_ERRO,DEST_MSG_UNICODE,DEST_SERVICO,DEST_MSG_SERVICO,DEST_FS,DEST_FS_ERRO,DEST_MSG_FS,DEST_IPC,DEST_UTF8_CONTAR,DEST_ARGS,DEST_ARGS_ERRO,DEST_MSG_ARGS,DEST_JSON,DEST_JSON_ERRO,DEST_MSG_JSON,DEST_JSON_TIPO,DEST_MSG_JSON_TIPO,DEST_JSON_AUSENTE,DEST_MSG_JSON_AUSENTE,DEST_JSON_DUP,DEST_MSG_JSON_DUP,DEST_JSON_TEXTO,DEST_MSG_JSON_TEXTO,DEST_GRAF,DEST_GRAF_ERRO,DEST_MSG_GRAF,DEST_CONSOLE,DEST_CONSOLE_ERRO,DEST_MSG_CONSOLE,DEST_MSG_CONSOLE_RETRY,DEST_HTTP,DEST_TEST_NOMES,DEST_MODELO_NOMES,DEST_TEST_OK,DEST_TEST_FALHA,DEST_TEST_ASSERT,DEST_TEST_FALSO,DEST_TEST_RESUMO,DEST_TEST_PASSARAM,DEST_TEST_FALHARAM,DEST_TEST_BLOQUEIO,DEST_MODELO_PREFIXO,DEST_MODELO_BARRA,DEST_MODELO_SEP,DEST_MODELO_ESTADOS,DEST_NOVA_LINHA,DEST_FIM};
_Static_assert(DEST_FIM<=0xffff, "Destinos especiais cabem na relocalização");
#define MAX_PATCH 4096
typedef pl_relocacao patch;
_Static_assert(sizeof(patch)==6 && __builtin_offsetof(patch,alvo)==2 &&
               __builtin_offsetof(patch,absoluto)==4 && __builtin_offsetof(patch,reservado)==5,
               "layout ASM relocalização");
_Static_assert(BRX_COD_MAX_P<=32768 && MAX_PATCH<=4096,"limites ASM relocalização");
typedef struct {
    uint8_t bytes[BRX_COD_MAX_P];unsigned n,cap,patches;
    uint16_t offsets[P_COD_MAX],fila[P_COD_MAX],especiais[DEST_FIM-DEST_OVER];
    int16_t alturas[P_COD_MAX];
    uint8_t donos[P_COD_MAX],teste_dono[P_COD_MAX];
    uint16_t funcoes[P_FUNCOES+1],entradas[P_FUNCOES+1],picos[P_FUNCOES+1],retornos[P_FUNCOES+1];
    uint32_t globais[P_GLOBAIS_MAX];
    patch rel[MAX_PATCH];
    bool falhou,usa_real,usa_indice,usa_registro,usa_ref,usa_global,usa_refinado,usa_texto_op,usa_cadeia,usa_conversao,usa_unicode,usa_servico,usa_aleatorio,usa_fs,usa_ipc,usa_args,usa_json,usa_graf,usa_console,usa_http,usa_testes,usa_modelos;
} gerador;
static gerador g;
enum {TEST_PROVIDERS=4008,TEST_FS=4012,TEST_REDE=4016,TEST_RELOGIO=4020,TEST_ALEATORIO=4024,TEST_SNAPSHOT=4036,TEST_FIM=4040,TEST_ESP=4044,TEST_EBP=4048,TEST_ERROS=4052,TEST_OK=4056,TEST_FALHAS=4060};
static const char st_ok[]="BLOOD TEST [PASSOU]: ",st_falha[]="BLOOD TEST [FALHOU]: ",st_assert[]="BLOOD ASSERT: ",st_falso[]="Condição falsa\n";
static const char st_resumo[]="Blood tests: ",st_passaram[]=" passaram, ",st_falharam[]=" falharam.\n",st_bloqueio[]="Inicio bloqueado por testes; Retorno: 1\n";
static const char sm_prefixo[]="MODELO [VERIFICADO NA COMPILACAO]: ",sm_barra[]="/",sm_sep[]=" | ",sm_estados[]=" estados\n",sn_linha[]="\n";
extern const uint8_t p_modelo_inteiro_inicio[],p_modelo_inteiro_fim[];
extern const uint8_t p_modelo_texto_inicio[],p_modelo_texto_fim[];
extern const uint8_t p_modelo_texto_op_inicio[],p_modelo_texto_op_fim[],p_modelo_texto_resolver[],p_modelo_texto_alocar[];
extern const uint8_t p_modelo_unicode_inicio[],p_modelo_unicode_fim[],p_modelo_fs_inicio[],p_modelo_fs_fim[],p_modelo_ipc_inicio[],p_modelo_ipc_fim[],p_modelo_unicode_contar[],p_modelo_args_inicio[],p_modelo_args_fim[],p_modelo_json_inicio[],p_modelo_json_fim[],p_modelo_graf_inicio[],p_modelo_graf_fim[],p_modelo_console_inicio[],p_modelo_console_fim[],p_modelo_http_inicio[],p_modelo_http_fim[];
extern const uint8_t p_modelo_real_inicio[],p_modelo_real_fim[];
extern const uint8_t modelo_real_de_inteiro[],modelo_real_calcular[],modelo_real_texto[];
extern const uint8_t modelo_real_raiz[],modelo_real_potencia[],modelo_real_arredondar[],modelo_alu_comparar_misto[],modelo_real_ler[];

extern const uint8_t p_modelo_alu_soma_inicio[],p_modelo_alu_soma_fim[],p_modelo_alu_soma_over[];
extern const uint8_t p_modelo_alu_sub_inicio[],p_modelo_alu_sub_fim[],p_modelo_alu_sub_over[];
extern const uint8_t p_modelo_alu_mul_inicio[],p_modelo_alu_mul_fim[],p_modelo_alu_mul_over[];
extern const uint8_t p_modelo_alu_div_inicio[],p_modelo_alu_div_fim[],p_modelo_alu_div_zero[],p_modelo_alu_div_over[];
extern const uint8_t p_modelo_alu_resto_inicio[],p_modelo_alu_resto_fim[],p_modelo_alu_resto_zero[];
extern const uint8_t p_modelo_alu_neg_inicio[],p_modelo_alu_neg_fim[],p_modelo_alu_neg_over[];
extern const uint8_t p_modelo_alu_abs_inicio[],p_modelo_alu_abs_fim[],p_modelo_alu_abs_over[];
extern const uint8_t p_modelo_alu_nao_inicio[],p_modelo_alu_nao_fim[];
extern const uint8_t p_modelo_alu_bool_inicio[],p_modelo_alu_bool_fim[];
extern const uint8_t p_modelo_alu_igual_inicio[],p_modelo_alu_igual_fim[];
extern const uint8_t p_modelo_alu_dif_inicio[],p_modelo_alu_dif_fim[];
extern const uint8_t p_modelo_alu_menor_inicio[],p_modelo_alu_menor_fim[];
extern const uint8_t p_modelo_alu_maior_inicio[],p_modelo_alu_maior_fim[];
extern const uint8_t p_modelo_alu_menorig_inicio[],p_modelo_alu_menorig_fim[];
extern const uint8_t p_modelo_alu_maiorig_inicio[],p_modelo_alu_maiorig_fim[];

static bool erro_em(p_erro_nativo *e,const p_instrucao *i,const char *s){
    if(e){e->mensagem=s;e->linha=i?i->linha:0;e->coluna=i?i->coluna:0;e->unidade=i?i->unidade:UINT32_MAX;}
    return false;
}
static bool descritor_vetor(uint32_t a){
    unsigned b=a>>8,n=a&255u;return n&&b<P_CELULAS&&n<=P_CELULAS-b;
}
static bool descritor_matriz(uint32_t a){
    unsigned b=(a>>16)&255u,l=(a>>8)&255u,c=a&255u;
    return !(a>>24)&&l&&c&&b<P_CELULAS&&l*c<=P_CELULAS-b;
}
static bool global_efx(const p_codigo *p,const p_instrucao *i,int *pop,int *push){
    const bool reg=i->op==P_EMPILHAR_GLOBAL_REGISTRO||i->op==P_GUARDAR_GLOBAL_REGISTRO;
    unsigned a=(uint32_t)i->arg,gidx=reg?a>>8:a,n=a&255u;
    if(gidx>=p->total_globais)return false;
    const p_debug_var *v=&p->globais[gidx];
    bool agregado=(v->flags&(P_DEP_VETOR|P_DEP_REGISTRO))!=0;
    g.usa_global=true;
    if(reg){
        if(!(v->flags&P_DEP_REGISTRO)||!n||n>v->n)return false;
        if(i->op==P_EMPILHAR_GLOBAL_REGISTRO){*pop=1;*push=n;}else *pop=n+1;
    }else if(i->op==P_ZERAR_GLOBAL){if(!agregado)return false;}
    else if(i->op==P_LER_GLOBAL_INDICE||i->op==P_GUARDAR_GLOBAL_INDICE){
        if(!agregado)return false;
        *pop=(p->global_colunas[gidx]?2:1)+(i->op==P_GUARDAR_GLOBAL_INDICE);*push=i->op==P_LER_GLOBAL_INDICE;
        g.usa_indice=true;
    }else{
        if(agregado)return false;
        *pop=i->op==P_GUARDAR_GLOBAL;*push=i->op==P_LER_GLOBAL;
    }
    return true;
}
static bool efeito(const p_codigo *p,const p_instrucao *i,int *pop,int *push){
    *pop=*push=0;
    switch(i->op){
        case P_LER_GLOBAL:case P_GUARDAR_GLOBAL:case P_ZERAR_GLOBAL:
        case P_LER_GLOBAL_INDICE:case P_GUARDAR_GLOBAL_INDICE:
        case P_EMPILHAR_GLOBAL_REGISTRO:case P_GUARDAR_GLOBAL_REGISTRO:
            return global_efx(p,i,pop,push);
        case P_TESTE_INICIO:case P_TESTE_FIM:g.usa_testes=true;return i->arg>=0&&(unsigned)i->arg<p->total_testes;
        case P_TESTE_RESUMO:g.usa_testes=true;return i->arg==0&&p->total_testes;
        case P_AFIRMAR:g.usa_testes=true;if(i->arg<0||i->arg>1)return false;*pop=i->arg+1;if(i->arg)g.usa_texto_op=true;return true;
        case P_MODELO_RELATORIO:g.usa_modelos=true;return i->arg>=0&&(unsigned)i->arg<p->total_modelos;
        case P_PROVER:*pop=1;return i->arg==P_EFX_FS||i->arg==P_EFX_REDE||i->arg==P_EFX_RELOGIO||i->arg==P_EFX_ALEATORIO;
        case P_HTTP_GET:case P_HTTP_TRECHO:g.usa_http=g.usa_cadeia=g.usa_texto_op=true;*pop=*push=1;return i->arg==0;
        case P_LER_CONSOLE:case P_LER_CONSOLE_VETOR:case P_LER_CONSOLE_MATRIZ:{
            uint32_t a=(uint32_t)i->arg;unsigned tipo=i->op==P_LER_CONSOLE?a>>8:i->op==P_LER_CONSOLE_VETOR?a>>16:a>>24;
            if(tipo>3)return false;
            g.usa_console=true;if(tipo==1)g.usa_cadeia=g.usa_texto_op=true;else if(tipo==3)g.usa_real=true;
            if(i->op==P_LER_CONSOLE)return (a&255u)<P_CELULAS;
            g.usa_indice=true;
            if(i->op==P_LER_CONSOLE_VETOR){*pop=1;return descritor_vetor(a&0xffffu);}
            *pop=2;return descritor_matriz(a&0xffffffu);
        }
        case P_GRAF_ABRIR:case P_GRAF_APRES:case P_GRAF_TECLA:case P_GRAF_FECHAR:case P_GRAF_CLIQUE:case P_GRAF_PONTEIRO:*push=1;return i->arg==0;
        case P_COR_RGB:g.usa_graf=g.usa_texto_op=true;*pop=3;*push=1;return i->arg==0;
        case P_GRAF_LIMPAR:g.usa_graf=g.usa_texto_op=true;*pop=*push=1;return i->arg==0;
        case P_GRAF_RET:case P_GRAF_LINHA:g.usa_graf=g.usa_texto_op=true;*pop=5;*push=1;return i->arg==0;
        case P_GRAF_CIRCULO:case P_GRAF_TEXTO:g.usa_graf=g.usa_texto_op=true;*pop=4;*push=1;return i->arg==0;
        case P_JSON_VALIDAR:case P_JSON_CONTAR:g.usa_json=g.usa_unicode=g.usa_texto_op=true;*pop=*push=1;return i->arg==0;
        case P_JSON_EXISTE:g.usa_json=g.usa_unicode=g.usa_texto_op=true;*pop=2;*push=1;return i->arg==0;
        case P_JSON_OBTER:case P_JSON_INDICE:g.usa_json=g.usa_unicode=g.usa_texto_op=g.usa_cadeia=true;*pop=2;*push=1;return i->arg==0;
        case P_ARG_CONTAR:g.usa_args=g.usa_texto_op=true;*push=1;return i->arg==0;
        case P_ARG_OBTER:case P_AMBIENTE:g.usa_args=g.usa_texto_op=g.usa_cadeia=true;*pop=*push=1;return i->arg==0;
        case P_IPC_PUBLICAR:case P_IPC_LOCALIZAR:g.usa_ipc=g.usa_texto_op=g.usa_unicode=true;*pop=*push=1;return i->arg==0;
        case P_IPC_ENVIAR:case P_IPC_ENVIAR_HEX:g.usa_ipc=g.usa_texto_op=g.usa_unicode=true;*pop=2;*push=1;return i->arg==0;
        case P_IPC_RECEBER:case P_IPC_RECEBER_HEX:g.usa_ipc=g.usa_texto_op=g.usa_unicode=g.usa_cadeia=true;*push=1;return i->arg==0;
        case P_IPC_STATUS:case P_IPC_ORIGEM:case P_IPC_FECHAR:g.usa_ipc=g.usa_texto_op=g.usa_unicode=true;*push=1;return i->arg==0;
        case P_FS_EXISTE:case P_FS_TAMANHO:case P_FS_REMOVER:g.usa_fs=g.usa_texto_op=true;*pop=*push=1;return i->arg==0;
        case P_FS_ESCREVER:case P_FS_RENOMEAR:case P_FS_ANEXAR:g.usa_fs=g.usa_texto_op=true;*pop=2;*push=1;return i->arg==0;
        case P_FS_LER:g.usa_fs=g.usa_texto_op=g.usa_cadeia=true;*pop=*push=1;return i->arg==0;
        case P_FS_LISTAR:g.usa_fs=g.usa_texto_op=g.usa_cadeia=true;*push=1;return i->arg==0;
        case P_FS_TRECHO:g.usa_fs=g.usa_texto_op=g.usa_cadeia=true;*pop=3;*push=1;return i->arg==0;
        case P_AGORA:*push=1;return i->arg==0;
        case P_ALEATORIO:g.usa_aleatorio=true;*push=1;return i->arg==0;
        case P_ESPERAR:g.usa_servico=true;*pop=*push=1;return i->arg==0;
        case P_DATA_HORA:g.usa_servico=g.usa_cadeia=g.usa_texto_op=true;*push=1;return i->arg==0;
        case P_TEXTO_CARACTERES:g.usa_unicode=g.usa_texto_op=true;*pop=*push=1;return i->arg==0;
        case P_TEXTO_COMECA:case P_TEXTO_TERMINA:g.usa_unicode=g.usa_texto_op=true;*pop=2;*push=1;return i->arg==0;
        case P_TEXTO_TRECHO:g.usa_unicode=g.usa_texto_op=g.usa_cadeia=true;*pop=3;*push=1;return i->arg==0;
        case P_TEXTO_MAIUSC:case P_TEXTO_MINUSC:case P_TEXTO_APARAR:g.usa_unicode=g.usa_texto_op=g.usa_cadeia=true;*pop=*push=1;return i->arg==0;
        case P_TEXTO_TROCAR:case P_TEXTO_PARTE:g.usa_unicode=g.usa_texto_op=g.usa_cadeia=true;*pop=3;*push=1;return i->arg==0;
        case P_TEXTO_PARTES:g.usa_unicode=g.usa_texto_op=true;*pop=2;*push=1;return i->arg==0;
        case P_TEXTO_REPETIR:g.usa_unicode=g.usa_texto_op=g.usa_cadeia=true;*pop=2;*push=1;return i->arg==0;
        case P_REAL_TEXTO:g.usa_cadeia=g.usa_texto_op=g.usa_real=true;*pop=*push=1;return i->arg==0;
        case P_TEXTO_INT:case P_TEXTO_REAL:g.usa_conversao=g.usa_texto_op=true;if(i->op==P_TEXTO_REAL)g.usa_real=true;*pop=*push=1;return i->arg==0;
        case P_JUNTAR:g.usa_cadeia=g.usa_texto_op=true;*pop=2;*push=1;return i->arg==0;
        case P_INTEIRO_TEXTO:g.usa_cadeia=g.usa_texto_op=true;*pop=*push=1;return i->arg==0;
        case P_TAMANHO_TEXTO:g.usa_texto_op=true;*pop=*push=1;return i->arg==0;
        case P_TEXTO_IGUAL:case P_TEXTO_DIFERENTE:case P_TEXTO_CONTEM:
            g.usa_texto_op=true;*pop=2;*push=1;return i->arg==0;
        case P_VALOR:*push=1;return true;
        case P_LER_REF:case P_GUARDAR_REF:
            g.usa_ref=true;*pop=i->op==P_GUARDAR_REF;*push=i->op==P_LER_REF;
            return ((uint32_t)i->arg>>8)<P_CELULAS&&((i->arg&255)==1||(i->arg&255)==2);
        case P_LER:*push=1;return i->arg>=0&&i->arg<P_CELULAS;
        case P_GUARDAR:*pop=1;return i->arg>=0&&i->arg<P_CELULAS;
        case P_ZERAR:return descritor_vetor((uint32_t)i->arg);
        case P_LER_VETOR:g.usa_indice=true;*pop=*push=1;return descritor_vetor((uint32_t)i->arg);
        case P_GUARDAR_VETOR:g.usa_indice=true;*pop=2;return descritor_vetor((uint32_t)i->arg);
        case P_LER_MATRIZ:g.usa_indice=true;*pop=2;*push=1;return descritor_matriz((uint32_t)i->arg);
        case P_GUARDAR_MATRIZ:g.usa_indice=true;*pop=3;return descritor_matriz((uint32_t)i->arg);
        case P_INDICE_LIMITE:g.usa_indice=true;*pop=*push=1;return i->arg>0&&i->arg<=P_CELULAS;
        case P_EMPILHAR_REGISTRO:g.usa_registro=true;*pop=1;*push=i->arg;return i->arg>0&&i->arg<=P_CELULAS;
        case P_GUARDAR_REGISTRO:g.usa_registro=true;if(i->arg<=0||i->arg>P_CELULAS)return false;*pop=i->arg+1;return true;
        case P_COPIAR_REGISTRO:g.usa_registro=true;*pop=2;return i->arg>0&&i->arg<=P_CELULAS;
        case P_SOMAR:case P_SUBTRAIR:case P_MULTIPLICAR:case P_DIVIDIR:
        case P_IGUAL:case P_DIFERENTE:case P_MENOR:case P_MAIOR:case P_MENOR_IGUAL:case P_MAIOR_IGUAL:
            *pop=2;*push=1;if(i->arg)g.usa_real=true;return i->arg>=0&&i->arg<=3;
        case P_RESTO:*pop=2;*push=1;return i->arg==0;
        case P_NEGAR:*pop=*push=1;if(i->arg)g.usa_real=true;return i->arg==0||i->arg==P_REAL_ESQ;
        case P_NAO:case P_BOOL:case P_ABSOLUTO:*pop=*push=1;return i->arg==0;
        case P_REAL_CONVERTER:case P_REAL_RAIZ:case P_REAL_ARREDONDAR:
            g.usa_real=true;*pop=*push=1;return i->arg==0;
        case P_REAL_POTENCIA:g.usa_real=true;*pop=2;*push=1;return i->arg==0;
        case P_EXIBIR_REAL:g.usa_real=true;*pop=1;return i->arg==0;
        case P_CHAMAR:
            if(i->arg<0||(unsigned)i->arg>=p->total_funcoes)return false;
            *pop=p->funcoes[i->arg].argumentos_celulas;*push=g.retornos[i->arg]?g.retornos[i->arg]:1;return true;
        case P_GUARDA_REFINAMENTO:g.usa_refinado=true;*pop=*push=1;return i->arg>=0&&(unsigned)i->arg<p->total_refinamentos;
        case P_FALHA_RETORNO_REFINADO:g.usa_refinado=true;return i->arg==0;
        case P_RETORNAR_REGISTRO:g.usa_registro=true;*pop=i->arg;return i->arg>0&&i->arg<=P_CELULAS;
        case P_FALHA_RETORNO:return i->arg==0;
        case P_SALTO:return true;
        case P_SALTO_FALSO:case P_SALTO_VERDADE:
        case P_EXIBIR:case P_EXIBIR_TEXTO:case P_DESCARTAR:case P_RETORNAR:*pop=1;return true;
        default:return false;
    }
}
/* Mock é um desvio obrigatório para funções chamadas em testes.
 * Nenhuma destas instruções chama o serviço real enquanto TEST_FIM está ativo. */
static bool mock_suportado(p_operacao op){
    switch(op){
        case P_FS_LER:case P_FS_EXISTE:case P_FS_ESCREVER:case P_FS_LISTAR:
        case P_FS_REMOVER:case P_FS_RENOMEAR:case P_FS_ANEXAR:case P_FS_TAMANHO:case P_FS_TRECHO:
        case P_HTTP_GET:case P_HTTP_TRECHO:case P_AGORA:case P_ALEATORIO:case P_ESPERAR:case P_DATA_HORA:
        case P_ARG_CONTAR:case P_ARG_OBTER:case P_AMBIENTE:
        case P_IPC_PUBLICAR:case P_IPC_LOCALIZAR:case P_IPC_ENVIAR:case P_IPC_ENVIAR_HEX:
        case P_IPC_RECEBER:case P_IPC_RECEBER_HEX:case P_IPC_FECHAR:
        case P_GRAF_ABRIR:case P_GRAF_APRES:case P_GRAF_TECLA:case P_GRAF_FECHAR:case P_GRAF_CLIQUE:case P_GRAF_PONTEIRO:
        case P_GRAF_LIMPAR:case P_GRAF_RET:case P_GRAF_LINHA:case P_GRAF_CIRCULO:case P_GRAF_TEXTO:return true;
        default:return false;
    }
}
/* Blood test nativo: operações puras e serviços simulados explicitamente.
 * A análise inclui funções transitivamente chamadas; a política não
 * depende de declarações de efeitos, nem do caminho tomado em runtime. */
static bool puro_teste(p_operacao op){
    switch(op){
        case P_VALOR:case P_LER:case P_GUARDAR:case P_ZERAR:case P_LER_VETOR:case P_GUARDAR_VETOR:
        case P_LER_MATRIZ:case P_GUARDAR_MATRIZ:case P_LER_REF:case P_GUARDAR_REF:
        case P_LER_GLOBAL:case P_GUARDAR_GLOBAL:case P_ZERAR_GLOBAL:case P_LER_GLOBAL_INDICE:case P_GUARDAR_GLOBAL_INDICE:
        case P_EMPILHAR_GLOBAL_REGISTRO:case P_GUARDAR_GLOBAL_REGISTRO:case P_COPIAR_REGISTRO:case P_EMPILHAR_REGISTRO:case P_GUARDAR_REGISTRO:
        case P_RETORNAR:case P_RETORNAR_REGISTRO:case P_FALHA_RETORNO:case P_FALHA_RETORNO_REFINADO:case P_CHAMAR:case P_DESCARTAR:
        case P_SOMAR:case P_SUBTRAIR:case P_MULTIPLICAR:case P_DIVIDIR:case P_RESTO:case P_NEGAR:case P_NAO:case P_BOOL:case P_ABSOLUTO:
        case P_IGUAL:case P_DIFERENTE:case P_MENOR:case P_MAIOR:case P_MENOR_IGUAL:case P_MAIOR_IGUAL:
        case P_SALTO:case P_SALTO_FALSO:case P_SALTO_VERDADE:case P_INDICE_LIMITE:case P_GUARDA_REFINAMENTO:
        case P_REAL_CONVERTER:case P_REAL_TEXTO:case P_REAL_RAIZ:case P_REAL_POTENCIA:case P_REAL_ARREDONDAR:
        case P_TEXTO_IGUAL:case P_TEXTO_DIFERENTE:case P_JUNTAR:case P_TAMANHO_TEXTO:case P_INTEIRO_TEXTO:case P_TEXTO_INT:case P_TEXTO_REAL:
        case P_TEXTO_CONTEM:case P_TEXTO_CARACTERES:case P_TEXTO_TRECHO:case P_TEXTO_MAIUSC:case P_TEXTO_MINUSC:case P_TEXTO_TROCAR:
        case P_TEXTO_APARAR:case P_TEXTO_COMECA:case P_TEXTO_TERMINA:case P_TEXTO_REPETIR:case P_TEXTO_PARTES:case P_TEXTO_PARTE:
        case P_JSON_VALIDAR:case P_JSON_CONTAR:case P_JSON_EXISTE:case P_JSON_OBTER:case P_JSON_INDICE:case P_COR_RGB:case P_IPC_STATUS:case P_IPC_ORIGEM:return true;
        default:return false;
    }
}
static bool nome_curto(const char *s){for(unsigned n=0;n<24;n++)if(!s[n])return n>0;return false;}
static bool testes_validar(const p_codigo *p,p_erro_nativo *e){
    unsigned t=0,modelos=0,resumos=0,primeiro=p->tamanho,ultimo=0,resumo=p->tamanho;uint32_t chamadas=0;
    for(unsigned j=0;j<p->total_modelos;j++)if(!nome_curto(p->modelos[j].nome)||!p->modelos[j].total||p->modelos[j].alcancaveis>p->modelos[j].total)
        return erro_em(e,0,"P nativo: metadado de modelo inválido");
    for(unsigned pc=0;pc<p->tamanho;pc++){
        const p_instrucao *i=&p->instrucoes[pc];
        if(i->op==P_MODELO_RELATORIO){
            if(g.donos[pc]!=p->total_funcoes||g.teste_dono[pc]||i->arg!=(int32_t)modelos++||modelos>p->total_modelos)return erro_em(e,i,"P nativo: relatório de modelo inválido");
        }
        if(i->op==P_TESTE_INICIO){
            if(g.donos[pc]!=p->total_funcoes||g.teste_dono[pc]||t>=p->total_testes||i->arg!=(int32_t)t||!nome_curto(p->testes[t].nome))return erro_em(e,i,"P nativo: metadado de teste inválido");
            if(t&&pc!=ultimo+1)return erro_em(e,i,"P nativo: sequência de testes descontínua");
            if(!t)primeiro=pc;
            unsigned fim=p->testes[t].fim;
            if(fim<=pc||fim>=p->tamanho||p->instrucoes[fim].op!=P_TESTE_FIM||p->instrucoes[fim].arg!=(int32_t)t)return erro_em(e,i,"P nativo: limite de teste inválido");
            for(unsigned k=pc;k<=fim;k++){if(g.teste_dono[k])return erro_em(e,i,"P nativo: testes sobrepostos");g.teste_dono[k]=(uint8_t)(t+1);}
            ultimo=fim;t++;
        }else if(i->op==P_TESTE_FIM){if(!g.teste_dono[pc]||i->arg!=(int32_t)(g.teste_dono[pc]-1)||p->testes[i->arg].fim!=pc)return erro_em(e,i,"P nativo: fim de teste inválido");}
        else if(i->op==P_TESTE_RESUMO){if(g.donos[pc]!=p->total_funcoes||t!=p->total_testes||g.teste_dono[pc]||pc!=ultimo+1||resumos++)return erro_em(e,i,"P nativo: resumo de teste inválido");resumo=pc;}
        else if(i->op==P_AFIRMAR){if(!g.teste_dono[pc])return erro_em(e,i,"P nativo: afirmar fora de teste");}
        else if(g.teste_dono[pc]){
            if((!puro_teste(i->op)&&!mock_suportado(i->op)&&i->op!=P_PROVER)||i->op==P_RETORNAR||i->op==P_RETORNAR_REGISTRO)return erro_em(e,i,"P nativo: efeito de Blood test ainda não simulado");
            if(i->op==P_CHAMAR)chamadas|=1u<<(unsigned)i->arg;
        }else if(i->op==P_PROVER)return erro_em(e,i,"P nativo: provedor de teste fora do recorte");
    }
    if(t!=p->total_testes||modelos!=p->total_modelos||resumos!=(p->total_testes?1u:0u))return erro_em(e,0,"P nativo: metadados de testes/modelos incompletos");
    for(unsigned pc=0;pc<p->tamanho;pc++){
        const p_instrucao *i=&p->instrucoes[pc];
        if(i->op==P_SALTO||i->op==P_SALTO_FALSO||i->op==P_SALTO_VERDADE){
            if(g.teste_dono[pc]!=g.teste_dono[i->arg]||p->instrucoes[i->arg].op==P_TESTE_INICIO||
               (t&&g.donos[pc]==p->total_funcoes&&((pc<primeiro&&(unsigned)i->arg>=primeiro)||(pc>resumo&&(unsigned)i->arg<=resumo))))return erro_em(e,i,"P nativo: salto atravessa fronteira de teste");
        }
    }
    uint32_t vistos=0;
    while(chamadas&~vistos){
        for(unsigned f=0;f<p->total_funcoes;f++)if((chamadas&~vistos)&(1u<<f)){
            vistos|=1u<<f;
            for(unsigned k=g.entradas[f];k<g.entradas[f+1];k++){
                const p_instrucao *i=&p->instrucoes[k];
                if(!puro_teste(i->op)&&!mock_suportado(i->op))return erro_em(e,i,"P nativo: função chamada por Blood test tem efeitos não suportados");
                if(i->op==P_CHAMAR)chamadas|=1u<<(unsigned)i->arg;
            }
        }
    }
    return true;
}
/* Cada domínio tem sua entrada e pilha de operandos próprias; chamadas
 * são a única maneira de cruzar domínios. Alvos de laço não repetem o prólogo. */
static bool validar(const p_codigo *p,p_erro_nativo *e){
    if(!p||!p->tamanho||p->tamanho>P_COD_MAX||p->entrada>=p->tamanho||p->total_funcoes>P_FUNCOES||
       p->total_globais>P_GLOBAIS_MAX||p->total_refinamentos>P_REFINAMENTOS||p->total_testes>P_TESTES_MAX||p->total_modelos>P_MODELOS_MAX||!p->total_unidades||p->total_unidades>P_UNIDADES_MAX||
       p->texto_usado>P_TEXTOS||p->debug_incompleto||p->total_debug_vars>P_DEBUG_VARS_MAX)
        return erro_em(e,0,"P nativo: metadados inválidos ou capacidade excedida");
    for(unsigned j=0;j<p->total_refinamentos;j++)if(p->refinamentos[j].min>p->refinamentos[j].max)return erro_em(e,0,"P nativo: intervalo refinado invertido");
    unsigned alocado=8;
    for(unsigned j=0;j<p->total_globais;j++){
        const p_debug_var *v=&p->globais[j];unsigned col=p->global_colunas[j];
        bool agregado=(v->flags&(P_DEP_VETOR|P_DEP_REGISTRO))!=0;
        if(v->base!=j||!v->n||v->n>P_CELULAS||(!agregado&&v->n!=1)||v->ref||
           (v->flags&P_DEP_ALIAS)||(col&&(!agregado||col>v->n||v->n%col))||
           (agregado&&(v->flags&P_DEP_CONST))||alocado+4*v->n>4096)
            return erro_em(e,0,"P nativo: descritor ou capacidade global inválida");
        g.globais[j]=USUARIO_DADOS+alocado;alocado+=4*v->n;
    }
    for(unsigned j=0;j<p->total_debug_vars;j++){
        const p_debug_var *v=&p->debug_vars[j];
        if(v->flags&P_DEP_ALIAS||v->ref>2||(v->ref&&(v->base>=P_CELULAS||v->n!=1))||
           ((v->flags&(P_DEP_VETOR|P_DEP_REGISTRO))&&(!v->n||v->base>=P_CELULAS||v->n>P_CELULAS-v->base||
                                    (v->colunas&&(v->colunas>v->n||v->n%v->colunas)))))
            return erro_em(e,0,"P nativo: referências ou agregado inválido");
    }
    if(p->texto_usado&&p->textos[p->texto_usado-1])
        return erro_em(e,0,"P nativo: tabela de textos inválida");
    unsigned total=p->total_funcoes;
    for(unsigned j=0;j<total;j++){
        const p_funcao *f=&p->funcoes[j];
        if(f->entrada>=p->entrada||(j&&f->entrada<=g.entradas[j-1])||
           f->parametros>P_PARAMS||f->argumentos_celulas<f->parametros||f->argumentos_celulas>P_CELULAS||
           (f->refinamento_retorno&&(f->refinamento_retorno>p->total_refinamentos||f->registro_retorno||f->retorno_logico||
            (f->retorno!=P_TIPO_INTEIRO&&f->retorno!=P_TIPO_REAL)))||
           (f->registro_retorno&&f->retorno!=P_TIPO_VAZIO)||
           (f->retorno!=P_TIPO_INTEIRO&&f->retorno!=P_TIPO_VAZIO&&f->retorno!=P_TIPO_REAL&&f->retorno!=P_TIPO_TEXTO))
            return erro_em(e,0,"P nativo: assinatura de função fora do recorte escalar");
        bool agregado=false;
        for(unsigned k=0;k<f->parametros;k++){
            if(f->refinamento_param[k]&&(f->refinamento_param[k]>p->total_refinamentos||f->registro_param[k]||(f->logicos&(1u<<k))||
               (f->tipos[k]!=P_TIPO_INTEIRO&&f->tipos[k]!=P_TIPO_REAL)))
                return erro_em(e,0,"P nativo: parâmetro refinado inválido");
            if(f->registro_param[k]){if(f->tipos[k]!=P_TIPO_VAZIO)return erro_em(e,0,"P nativo: tipo de registro inválido");agregado=true;}
            else if(f->tipos[k]!=P_TIPO_INTEIRO&&f->tipos[k]!=P_TIPO_REAL&&f->tipos[k]!=P_TIPO_TEXTO)
                return erro_em(e,0,"P nativo: parâmetro fora do recorte");
        }
        if(!agregado&&f->argumentos_celulas!=f->parametros)return erro_em(e,0,"P nativo: células de argumentos incoerentes");
        g.entradas[j]=f->entrada;
    }
    g.entradas[total]=(uint16_t)p->entrada;
    if(g.entradas[0]!=0||(total&&g.entradas[total]<=g.entradas[total-1]))
        return erro_em(e,0,"P nativo: posições de entrada inválidas");
    for(unsigned d=0;d<=total;d++){
        unsigned fim=d==total?p->tamanho:g.entradas[d+1];
        for(unsigned pc=g.entradas[d];pc<fim;pc++)g.donos[pc]=(uint8_t)d;
    }
    // Fixar a largura de retorno antes de analisar chamadas, inclusive recursivas.
    for(unsigned d=0;d<=total;d++){
        bool agregado=d<total&&p->funcoes[d].registro_retorno;
        bool refinado=d<total&&p->funcoes[d].refinamento_retorno;
        if(refinado)g.usa_refinado=true;
        unsigned fim=d==total?p->tamanho:g.entradas[d+1];
        for(unsigned pc=g.entradas[d];pc<fim;pc++){
            const p_instrucao *i=&p->instrucoes[pc];
            if(i->op==P_RETORNAR_REGISTRO){
                if(!agregado||i->arg<=0||i->arg>P_CELULAS||
                   (g.retornos[d]&&g.retornos[d]!=(unsigned)i->arg))
                    return erro_em(e,i,"P nativo: largura de retorno de registro incoerente");
                g.retornos[d]=(uint16_t)i->arg;
            }else if((i->op==P_RETORNAR&&agregado)||(i->op==P_FALHA_RETORNO&&!agregado)||(i->op==P_FALHA_RETORNO_REFINADO&&!refinado))
                return erro_em(e,i,"P nativo: retorno de função incompatível");
        }
        if(agregado&&!g.retornos[d])return erro_em(e,0,"P nativo: registro sem largura de retorno");
    }
    for(unsigned pc=0;pc<p->tamanho;pc++){
        int a,b;const p_instrucao *i=&p->instrucoes[pc];
        if(i->unidade>=p->total_unidades)return erro_em(e,i,"P nativo: unidade de origem inválida");
        if(!efeito(p,i,&a,&b))return erro_em(e,i,"P nativo: instrução fora do recorte x86");
        if((i->op==P_SALTO||i->op==P_SALTO_FALSO||i->op==P_SALTO_VERDADE)&&
           (i->arg<0||(unsigned)i->arg>=p->tamanho||g.donos[i->arg]!=g.donos[pc]))
            return erro_em(e,i,"P nativo: salto fora do domínio de função");
        g.alturas[pc]=-1;
    }
    if(!testes_validar(p,e))return false;
    if(g.usa_testes)for(unsigned pc=0;pc<p->tamanho;pc++)if(p->instrucoes[pc].op==P_FS_TRECHO)g.usa_unicode=true;
    if((g.usa_testes&&alocado>TEST_PROVIDERS)||(g.usa_ipc&&alocado>4072)||(g.usa_texto_op&&alocado>4080)||(g.usa_aleatorio&&alocado>4092))return erro_em(e,0,"P nativo: globais e estado de runtime excedem página");
    for(unsigned d=0;d<=total;d++){
        unsigned ini=0,fim=1;g.fila[0]=g.entradas[d];g.alturas[g.entradas[d]]=0;bool saiu=false;
        while(ini<fim){
            unsigned pc=g.fila[ini++];const p_instrucao *i=&p->instrucoes[pc];
            int a,b;(void)efeito(p,i,&a,&b);int h=g.alturas[pc];
            if(h<a||h-a+b>P_PILHA)return erro_em(e,i,"P nativo: pilha fora do limite");
            h=h-a+b;
            if((i->op==P_TESTE_INICIO||i->op==P_TESTE_FIM||i->op==P_TESTE_RESUMO)&&h)return erro_em(e,i,"P nativo: pilha desequilibrada na fronteira de teste");
            int pico=h+(i->op==P_COPIAR_REGISTRO?i->arg+1:0);
            if(pico>P_PILHA)return erro_em(e,i,"P nativo: cópia excede pilha");
            if(pico>g.picos[d])g.picos[d]=(uint16_t)pico;
            if(i->op==P_RETORNAR||i->op==P_RETORNAR_REGISTRO||i->op==P_FALHA_RETORNO||i->op==P_FALHA_RETORNO_REFINADO){if(h)return erro_em(e,i,"P nativo: pilha desequilibrada no retorno");saiu=true;continue;}
            unsigned alvos[2],n=0;
            if(i->op==P_SALTO||i->op==P_SALTO_FALSO||i->op==P_SALTO_VERDADE)alvos[n++]=(unsigned)i->arg;
            if(i->op!=P_SALTO)alvos[n++]=pc+1;
            for(unsigned j=0;j<n;j++){
                unsigned k=alvos[j];
                if(k>=p->tamanho||g.donos[k]!=d)return erro_em(e,i,"P nativo: caminho sem retorno no domínio");
                if(g.alturas[k]>=0){if(g.alturas[k]!=h)return erro_em(e,i,"P nativo: alturas de pilha divergentes");}
                else {g.alturas[k]=(int16_t)h;g.fila[fim++]=(uint16_t)k;}
            }
        }
        if(!saiu)return erro_em(e,0,"P nativo: função sem saída alcançável");
    }
    return true;
}
static void bloco(const uint8_t *p,unsigned n){
    if(!g.falhou&&!p_x86_anexar(g.bytes,&g.n,g.cap,p,n))g.falhou=true;
}
static void byte(uint8_t x){bloco(&x,1);}
static void u32(uint32_t x){bloco((const uint8_t*)&x,4);} /* i386/AMD64 little-endian */
#define B(...) bloco((const uint8_t[]){__VA_ARGS__},sizeof((const uint8_t[]){__VA_ARGS__}))
static void ajustar(unsigned pos,unsigned alvo){
    uint32_t v=(uint32_t)alvo-(uint32_t)(pos+4);
    if(!p_x86_fix32(g.bytes,g.n,pos,v))g.falhou=true;
}
static unsigned curto(uint8_t cond){B(0x0f,cond);unsigned pos=g.n;u32(0);return pos;}
static unsigned pular(void){byte(0xe9);unsigned pos=g.n;u32(0);return pos;}
static void reg(unsigned loc,unsigned alvo,bool absoluto){
    pl_relocacao_entrada r={loc,alvo,absoluto};
    if(!g.falhou&&!p_x86_registrar(g.rel,&g.patches,MAX_PATCH,g.n,&r))g.falhou=true;
}
static void jcc(uint8_t op,unsigned alvo){reg(curto(op),alvo,false);}
static void call(unsigned alvo){byte(0xe8);unsigned pos=g.n;u32(0);reg(pos,alvo,false);}
static void mov_abs(uint8_t op,unsigned alvo){byte(op);unsigned pos=g.n;u32(0);reg(pos,alvo,true);}
static void binario(void){B(0x5b,0x58);}
static void empilhar_eax(void){byte(0x50);}
/* Copia o modelo de instruções real, registra somente rel32 externos.
 * Nenhuma instrução ALU é montada manualmente nesta etapa. */
static void alu_modelo(const uint8_t *ini,const uint8_t *fim,const uint8_t *p1,unsigned alvo1,const uint8_t *p2,unsigned alvo2){
    uintptr_t t=(uintptr_t)fim-(uintptr_t)ini;
    if(!t||t>64){g.falhou=true;return;}
    unsigned base=g.n;bloco(ini,(unsigned)t);
    if(g.falhou)return;
    if(p1){uintptr_t a=(uintptr_t)p1-(uintptr_t)ini;if(a>t||t-a<4){g.falhou=true;return;}reg(base+(unsigned)a,alvo1,false);}
    if(p2){uintptr_t a=(uintptr_t)p2-(uintptr_t)ini;if(a>t||t-a<4){g.falhou=true;return;}reg(base+(unsigned)a,alvo2,false);}
}
#define ALU_N(n) alu_modelo(p_modelo_alu_##n##_inicio,p_modelo_alu_##n##_fim,0,0,0,0)
#define ALU_1(n,p,a) alu_modelo(p_modelo_alu_##n##_inicio,p_modelo_alu_##n##_fim,p_modelo_alu_##n##_##p,a,0,0)
#define ALU_2(n,p,a,q,b) alu_modelo(p_modelo_alu_##n##_inicio,p_modelo_alu_##n##_fim,p_modelo_alu_##n##_##p,a,p_modelo_alu_##n##_##q,b)
static void imprimir_msg(unsigned msg,unsigned len){
    byte(0xb8);u32(1);mov_abs(0xbb,msg);byte(0xb9);u32(len);B(0xcd,0x80);
}
static void sair_erro(void){B(0x31,0xc0,0xbb);u32(1);B(0xcd,0x80,0x0f,0x0b);}
static void erro_stub(unsigned msg,unsigned len){
    imprimir_msg(msg,len);
    if(g.usa_testes){
        B(0x83,0x3d);u32(USUARIO_DADOS+TEST_FIM);byte(0);
        unsigned fora=curto(0x84);
        B(0xff,0x05);u32(USUARIO_DADOS+TEST_ERROS);
        B(0x8b,0x25);u32(USUARIO_DADOS+TEST_ESP);
        B(0x8b,0x2d);u32(USUARIO_DADOS+TEST_EBP);
        B(0xff,0x25);u32(USUARIO_DADOS+TEST_FIM);
        ajustar(fora,g.n);
    }
    sair_erro();
}
/* ABI interna: argumentos empilhados da esquerda para a direita, EAX
 * retorno, EBP preservado. Proteger limite antes de escrever o frame. */
static void prologo(const p_codigo *p,unsigned d){
    unsigned n=d==p->total_funcoes?0:p->funcoes[d].argumentos_celulas;
    g.funcoes[d]=(uint16_t)g.n;
    B(0x81,0xfc);u32(USUARIO_PILHA+4+4*P_CELULAS+4*g.picos[d]+(g.usa_json?1152:g.usa_console?448:g.usa_args?384:g.usa_ipc?320:g.usa_fs?256:g.usa_unicode||(g.usa_real&&g.usa_texto_op)?192:g.usa_real||g.usa_cadeia||g.usa_graf?128:g.usa_texto_op?96:32));
    jcc(0x82,DEST_PILHA);
    B(0x83,0x3d);u32(USUARIO_DADOS);byte(P_QUADROS);
    jcc(0x83,DEST_PILHA);
    B(0xff,0x05);u32(USUARIO_DADOS);
    B(0x55,0x89,0xe5,0x81,0xec);u32(4*P_CELULAS);
    B(0x89,0xe7,0xb9);u32(P_CELULAS);B(0x31,0xc0,0xfc,0xf3,0xab);
    if(n){
        // ESI primeiro argumento, EDI primeira célula; ambos descem
        // na pilha sem modificar DF, inclusive se houver interrupção.
        B(0x8d,0xb5);u32(8+4*(n-1));B(0x8d,0xbd);u32(0u-4);
        byte(0xb9);u32(n);
        B(0x8b,0x06,0x89,0x07,0x83,0xee,4,0x83,0xef,4,0xe2,0xf4);
    }
}
/* Os helpers de Assembly usam ABI cdecl; o espaço de resultado fica
 * na própria pilha de operandos, sem ponteiros para o kernel. */
static void reservar_resultado(void){B(0x83,0xec,4,0x89,0xe2,0x52);}
static void real_status(unsigned args){B(0x83,0xc4,(uint8_t)args,0x85,0xc0);jcc(0x84,DEST_REAL_ERRO);}
static void real_unario(unsigned alvo){
    B(0x58);reservar_resultado();byte(0x50);call(alvo);real_status(8);
}
static void real_binario(const p_instrucao *i){
    binario();
    if(!(i->arg&P_REAL_ESQ)){B(0x69,0xc0);u32(10000);jcc(0x80,DEST_REAL_ERRO);}
    if(!(i->arg&P_REAL_DIR)){B(0x69,0xdb);u32(10000);jcc(0x80,DEST_REAL_ERRO);}
    if(i->op==P_DIVIDIR){B(0x85,0xdb);jcc(0x84,DEST_ZERO);}
    reservar_resultado();B(0x53,0x50,0x6a,(uint8_t)(i->op==P_SOMAR?'+':i->op==P_SUBTRAIR?'-':i->op==P_MULTIPLICAR?'*':'/'));
    call(DEST_REAL_CALC);real_status(16);
}
static void real_comparar(const p_instrucao *i){
    binario();reservar_resultado();B(0x6a,(uint8_t)i->arg,0x53,0x50,0x6a,(uint8_t)i->op);
    call(DEST_MISTO);B(0x83,0xc4,20,0x85,0xc0);jcc(0x85,DEST_REAL_ERRO);
}
static void real_exibir(void){
    B(0x58,0x83,0xec,20,0x89,0xe2,0x52,0x50);
    call(DEST_REAL_TEXTO);B(0x83,0xc4,8,0x89,0xe3,0x89,0xe7,0x31,0xc0,0xb9);u32(20);
    B(0xfc,0xf2,0xae);jcc(0x85,DEST_REAL_ERRO);
    B(0x89,0xf9,0x29,0xd9,0x49,0xb8);u32(1);B(0xcd,0x80,0x39,0xc8);jcc(0x85,DEST_REAL_ERRO);
    B(0x83,0xc4,20);
}
/* EBP aponta para o frame; a célula b+i está em EBP-4*(b+i+1).
 * Validação estática do descritor e comparações unsigned em runtime
 * antecedem endereçamento SIB. Não há leitura/escrita fora do frame. */
static void limite_eax(unsigned n){byte(0x3d);u32(n);jcc(0x83,DEST_INDICE);}
static void vetor_nativo(uint32_t a,bool guardar){
    if(guardar)byte(0x5b); // EBX valor
    byte(0x58);limite_eax(a&255u);B(0xf7,0xd8);
    if(guardar)B(0x89,0x9c,0x85);else B(0xff,0xb4,0x85);
    u32(0u-4*((a>>8)+1));
}
static void matriz_nativa(uint32_t a,bool guardar){
    unsigned l=(a>>8)&255u,c=a&255u;
    if(guardar)byte(0x5a); // EDX valor
    B(0x5b,0x58);limite_eax(l);
    B(0x81,0xfb);u32(c);jcc(0x83,DEST_INDICE);
    B(0x69,0xc0);u32(c);B(0x01,0xd8,0xf7,0xd8);
    if(guardar)B(0x89,0x94,0x85);else B(0xff,0xb4,0x85);
    u32(0u-4*(((a>>16)&255u)+1));
}
static void limite_reg(unsigned n){
    byte(0x3d);u32(P_CELULAS-n);jcc(0x87,DEST_REGISTRO);
}
static void empilhar_reg(unsigned n){
    byte(0x58);limite_reg(n);B(0xf7,0xd8,0xb9);u32(n);
    B(0xff,0xb4,0x85);u32(0u-4);B(0x48,0xe2,0xf6);
}
static void guardar_reg(unsigned n){
    B(0x8b,0x84,0x24);u32(4*n);limite_reg(n);
    B(0x05);u32(n-1);B(0xf7,0xd8,0xb9);u32(n);
    B(0x5b,0x89,0x9c,0x85);u32(0u-4);B(0x40,0xe2,0xf5);
    B(0x83,0xc4,4);
}
static void ref_nativa(uint32_t a,bool guardar){
    if(guardar)byte(0x5b); // valor fica em EBX durante cada validação
    B(0x8b,0x85);u32(0u-4*((a>>8)+1));
    for(unsigned j=0;j<(a&255u);j++){
        byte(0x3d);u32(P_CELULAS);jcc(0x83,DEST_REF);B(0xf7,0xd8);
        if(j+1<(a&255u)){B(0x8b,0x84,0x85);u32(0u-4);}
    }
    if(guardar)B(0x89,0x9c,0x85);else B(0xff,0xb4,0x85);
    u32(0u-4);
}
/* Página de dados privada: profundidade + bitmap + células globais compactadas. */
static void global_bit(unsigned gidx,bool definido){
    B(0xf7,0x05);u32(USUARIO_DADOS+4);u32(1u<<gidx);jcc(definido?0x84:0x85,DEST_GLOBAL);
}
static void global_definir(unsigned gidx){B(0x81,0x0d);u32(USUARIO_DADOS+4);u32(1u<<gidx);}
static void global_limite(unsigned n,unsigned destino){byte(0x3d);u32(n);jcc(0x83,destino);}
static void global_nativa(const p_codigo *p,const p_instrucao *i){
    unsigned a=(uint32_t)i->arg;bool reg=i->op==P_EMPILHAR_GLOBAL_REGISTRO||i->op==P_GUARDAR_GLOBAL_REGISTRO;
    unsigned k=reg?a>>8:a,n=a&255u;const p_debug_var *v=&p->globais[k];uint32_t base=g.globais[k];
    switch(i->op){
        case P_LER_GLOBAL:global_bit(k,true);B(0xff,0x35);u32(base);return;
        case P_GUARDAR_GLOBAL:
            if(v->flags&P_DEP_CONST)global_bit(k,false);
            B(0x58,0xa3);u32(base);global_definir(k);return;
        case P_ZERAR_GLOBAL:
            global_bit(k,false);byte(0xbf);u32(base);byte(0xb9);u32(v->n);B(0x31,0xc0,0xfc,0xf3,0xab);global_definir(k);return;
        case P_LER_GLOBAL_INDICE:case P_GUARDAR_GLOBAL_INDICE:{
            global_bit(k,true);
            bool guardar=i->op==P_GUARDAR_GLOBAL_INDICE;unsigned col=p->global_colunas[k];
            if(guardar)byte(0x5a);
            if(col){B(0x5b,0x58);global_limite(v->n/col,DEST_INDICE);B(0x81,0xfb);u32(col);jcc(0x83,DEST_INDICE);B(0x69,0xc0);u32(col);B(0x01,0xd8);}
            else{byte(0x58);global_limite(v->n,DEST_INDICE);}
            if(guardar)B(0x89,0x14,0x85);else B(0xff,0x34,0x85);u32(base);return;
        }
        case P_EMPILHAR_GLOBAL_REGISTRO:
            global_bit(k,true);byte(0x58);global_limite(v->n-n+1,DEST_GLOBAL);byte(0xb9);u32(n);
            B(0xff,0x34,0x85);u32(base);B(0x40,0xe2,0xf6);return;
        case P_GUARDAR_GLOBAL_REGISTRO:
            global_bit(k,true);B(0x8b,0x84,0x24);u32(4*n);global_limite(v->n-n+1,DEST_GLOBAL);
            B(0x05);u32(n-1);byte(0xb9);u32(n);B(0x5b,0x89,0x1c,0x85);u32(base);B(0x48,0xe2,0xf5);B(0x83,0xc4,4);return;
        default:g.falhou=true;return;
    }
}
static void guarda_refinada(const p_codigo *p,unsigned i){
    byte(0x3d);u32((uint32_t)p->refinamentos[i].min);jcc(0x8c,DEST_REFINADO);
    byte(0x3d);u32((uint32_t)p->refinamentos[i].max);jcc(0x8f,DEST_REFINADO);
}
static void texto_chamada(const p_codigo *p,unsigned op){
    byte(0x68);u32(p->texto_usado);mov_abs(0xb9,DEST_BASE_TEXTO);
    B(0x51,0x53,0x50,0x6a,(uint8_t)op);call(DEST_TEXTO_OP);
}
static void texto_resultado(unsigned limpeza){
    B(0x83,0xc4,(uint8_t)limpeza);
    if(g.usa_cadeia){B(0x83,0xf8,0xfe);jcc(0x84,DEST_CADEIA);}
    if(g.usa_conversao){B(0x83,0xf8,0xfd);jcc(0x84,DEST_CONVERTER);}
    B(0x85,0xc0);jcc(0x88,DEST_TEXTO);
}
static void texto_op_nativo(const p_codigo *p,const p_instrucao *i){
    unsigned op=i->op==P_TAMANHO_TEXTO?0:i->op==P_TEXTO_IGUAL?1:i->op==P_TEXTO_DIFERENTE?2:i->op==P_TEXTO_CONTEM?3:i->op==P_JUNTAR?4:i->op==P_INTEIRO_TEXTO?5:6;
    if(!op||op>=5)B(0x58,0x31,0xdb);else binario();
    texto_chamada(p,op);texto_resultado(20);if(op!=6)empilhar_eax();
}
static void texto_real_nativo(const p_codigo *p){
    B(0x58,0x83,0xec,20,0x89,0xe2,0x52,0x50);call(DEST_REAL_TEXTO);B(0x83,0xc4,8,0x89,0xe0,0x31,0xdb);
    texto_chamada(p,7);texto_resultado(40);empilhar_eax();
}
static void texto_converter(const p_codigo *p,bool real){
    B(0x58,0x83,0xec,4,0x89,0xe2);
    if(real){mov_abs(0xb9,DEST_REAL_LER);byte(0x51);}else B(0x6a,0);
    B(0x52,0x31,0xdb);texto_chamada(p,real?9:8);texto_resultado(28);
}
static void unicode_nativo(const p_codigo *p,const p_instrucao *i){
    unsigned op=i->op==P_TEXTO_CARACTERES?0:i->op==P_TEXTO_COMECA?1:i->op==P_TEXTO_TERMINA?2:i->op==P_TEXTO_TRECHO?3:i->op==P_TEXTO_MAIUSC?4:i->op==P_TEXTO_MINUSC?5:i->op==P_TEXTO_APARAR?6:i->op==P_TEXTO_REPETIR?7:i->op==P_TEXTO_TROCAR?8:i->op==P_TEXTO_PARTES?9:10;
    if(op==3||op==8||op==10)B(0x5a,0x5b,0x58);
    else if(op==1||op==2||op==7||op==9){binario();B(0x31,0xd2);}
    else B(0x58,0x31,0xdb,0x31,0xd2);
    mov_abs(0xb9,DEST_ALOCAR);byte(0x51);mov_abs(0xb9,DEST_RESOLVER);byte(0x51);
    byte(0x68);u32(p->texto_usado);mov_abs(0xb9,DEST_BASE_TEXTO);
    B(0x51,0x52,0x53,0x50,0x6a,(uint8_t)op);call(DEST_UNICODE);B(0x83,0xc4,32);
    if(g.usa_cadeia){B(0x83,0xf8,0xfe);jcc(0x84,DEST_CADEIA);}
    B(0x85,0xc0);jcc(0x88,DEST_UNICODE_ERRO);empilhar_eax();
}
static void espera_nativa(void){
    byte(0x58);byte(0x3d);u32(600000);jcc(0x87,DEST_SERVICO);
    B(0x85,0xc0);unsigned fim=curto(0x84);
    B(0x83,0xc0,9,0x31,0xd2,0xbb);u32(10);B(0xf7,0xf3,0x89,0xc1);
    unsigned loop=g.n;
    byte(0xbb);u32(1000);B(0x39,0xd9,0x0f,0x46,0xd9,0x29,0xd9,0xb8);u32(12);
    B(0xcd,0x80,0x85,0xc0);jcc(0x85,DEST_SERVICO);B(0x85,0xc9);
    unsigned novamente=curto(0x85);ajustar(novamente,loop);ajustar(fim,g.n);
    B(0x6a,0);
}
static void aleatorio_nativo(void){
    byte(0xa1);u32(USUARIO_DADOS+4092);B(0x85,0xc0);unsigned existe=curto(0x85);
    byte(0xb8);u32(3);B(0xcd,0x80,0x69,0xc0);u32(0x9e3779b9u);B(0x89,0xc3,0xb8);u32(4);
    B(0xcd,0x80,0x01,0xd8,0x35);u32(0x6d2b79f5u);B(0x85,0xc0);unsigned nao_zero=curto(0x85);byte(0x40);
    ajustar(nao_zero,g.n);ajustar(existe,g.n);
    B(0x89,0xc3,0xc1,0xe3,13,0x31,0xd8,0x89,0xc3,0xc1,0xeb,17,0x31,0xd8,0x89,0xc3,0xc1,0xe3,5,0x31,0xd8,0xa3);
    u32(USUARIO_DADOS+4092);byte(0x25);u32(0x7fffffffu);empilhar_eax();
}
static void data_hora_nativa(const p_codigo *p){
    B(0x83,0xec,20,0x89,0xe3,0xb9);u32(20);byte(0xb8);u32(88);
    B(0xcd,0x80,0x83,0xf8,19);jcc(0x85,DEST_SERVICO);
    B(0x89,0xe0,0x31,0xdb);texto_chamada(p,7);texto_resultado(40);empilhar_eax();
}
static void arquivo_nativo(const p_codigo *p,const p_instrucao *i){
    unsigned op=i->op==P_FS_EXISTE?0:i->op==P_FS_TAMANHO?1:i->op==P_FS_LER?2:i->op==P_FS_ESCREVER?3:
                i->op==P_FS_LISTAR?4:i->op==P_FS_REMOVER?5:i->op==P_FS_RENOMEAR?6:i->op==P_FS_ANEXAR?7:8;
    if(op==8)B(0x5a,0x5b,0x58);
    else if(op==3||op==6||op==7){binario();B(0x31,0xd2);}
    else if(op==4)B(0x31,0xc0,0x31,0xdb,0x31,0xd2);
    else B(0x58,0x31,0xdb,0x31,0xd2);
    B(0x83,0xec,4,0x89,0xe6,0x56);mov_abs(0xb9,DEST_ALOCAR);byte(0x51);mov_abs(0xb9,DEST_RESOLVER);byte(0x51);
    byte(0x68);u32(p->texto_usado);mov_abs(0xb9,DEST_BASE_TEXTO);
    B(0x51,0x52,0x53,0x50,0x6a,(uint8_t)op);call(DEST_FS);B(0x83,0xc4,36);
    if(g.usa_cadeia){B(0x83,0xf8,0xfe);jcc(0x84,DEST_CADEIA);}
    B(0x85,0xc0);jcc(0x88,DEST_FS_ERRO);
}
static void ipc_nativo(const p_codigo *p,const p_instrucao *i){
    if(i->op==P_IPC_STATUS||i->op==P_IPC_ORIGEM){
        B(0xff,0x35);u32(USUARIO_DADOS+(i->op==P_IPC_STATUS?4072:4076));return;
    }
    unsigned op=i->op==P_IPC_PUBLICAR?0:i->op==P_IPC_LOCALIZAR?1:i->op==P_IPC_ENVIAR?2:i->op==P_IPC_ENVIAR_HEX?3:i->op==P_IPC_RECEBER?4:i->op==P_IPC_RECEBER_HEX?5:6;
    if(op==2||op==3)binario();
    else if(op<2)B(0x58,0x31,0xdb);
    else B(0x31,0xc0,0x31,0xdb);
    B(0x83,0xec,4,0x89,0xe6,0x56);
    mov_abs(0xb9,DEST_UTF8_CONTAR);byte(0x51);
    mov_abs(0xb9,DEST_ALOCAR);byte(0x51);mov_abs(0xb9,DEST_RESOLVER);byte(0x51);
    byte(0x68);u32(p->texto_usado);mov_abs(0xb9,DEST_BASE_TEXTO);
    B(0x51,0x53,0x50,0x6a,(uint8_t)op);call(DEST_IPC);B(0x83,0xc4,36);
    if(g.usa_cadeia){B(0x83,0xf8,0xfe);jcc(0x84,DEST_CADEIA);}
    B(0x85,0xc0);jcc(0x88,DEST_TEXTO);
}
static void args_nativos(const p_codigo *p,const p_instrucao *i){
    unsigned op=i->op==P_ARG_CONTAR?0:i->op==P_ARG_OBTER?1:2;
    if(op)byte(0x58);else B(0x31,0xc0);
    B(0x83,0xec,4,0x89,0xe6,0x56);
    mov_abs(0xb9,DEST_ALOCAR);byte(0x51);mov_abs(0xb9,DEST_RESOLVER);byte(0x51);
    byte(0x68);u32(p->texto_usado);mov_abs(0xb9,DEST_BASE_TEXTO);
    B(0x51,0x50,0x6a,(uint8_t)op);call(DEST_ARGS);B(0x83,0xc4,28);
    if(g.usa_cadeia){B(0x83,0xf8,0xfe);jcc(0x84,DEST_CADEIA);}
    B(0x85,0xc0);jcc(0x88,DEST_ARGS_ERRO);
}
static void json_nativo(const p_codigo *p,const p_instrucao *i){
    unsigned op=i->op==P_JSON_VALIDAR?0:i->op==P_JSON_CONTAR?1:i->op==P_JSON_EXISTE?2:i->op==P_JSON_OBTER?3:4;
    if(op<2)B(0x58,0x31,0xdb);else binario();
    B(0x83,0xec,4,0x89,0xe6,0x56);
    mov_abs(0xb9,DEST_ALOCAR);byte(0x51);mov_abs(0xb9,DEST_UTF8_CONTAR);byte(0x51);mov_abs(0xb9,DEST_RESOLVER);byte(0x51);
    byte(0x68);u32(p->texto_usado);mov_abs(0xb9,DEST_BASE_TEXTO);
    B(0x51,0x53,0x50,0x6a,(uint8_t)op);call(DEST_JSON);B(0x83,0xc4,36);
    if(g.usa_cadeia){B(0x83,0xf8,0xfa);jcc(0x84,DEST_CADEIA);}
    B(0x83,0xf8,0xfe);jcc(0x84,DEST_JSON_TIPO);
    B(0x83,0xf8,0xfd);jcc(0x84,DEST_JSON_AUSENTE);
    B(0x83,0xf8,0xfc);jcc(0x84,DEST_JSON_DUP);
    B(0x83,0xf8,0xfb);jcc(0x84,DEST_JSON_TEXTO);
    B(0x85,0xc0);jcc(0x88,DEST_JSON_ERRO);
}
static void grafico_nativo(const p_codigo *p,const p_instrucao *i){
    unsigned sc=i->op==P_GRAF_ABRIR?7:i->op==P_GRAF_APRES?9:i->op==P_GRAF_TECLA?10:i->op==P_GRAF_FECHAR?78:i->op==P_GRAF_CLIQUE?77:i->op==P_GRAF_PONTEIRO?89:0;
    if(sc){byte(0xb8);u32(sc);B(0xcd,0x80);empilhar_eax();return;}
    unsigned op=i->op==P_COR_RGB?0:i->op==P_GRAF_LIMPAR?1:i->op==P_GRAF_RET?2:i->op==P_GRAF_LINHA?3:i->op==P_GRAF_CIRCULO?4:5;
    unsigned n=op==0?3:op==1?1:op==2||op==3?5:4;
    B(0x89,0xe0);
    mov_abs(0xb9,DEST_RESOLVER);byte(0x51);byte(0x68);u32(p->texto_usado);mov_abs(0xb9,DEST_BASE_TEXTO);
    B(0x51,0x50,0x6a,(uint8_t)op);call(DEST_GRAF);B(0x83,0xc4,(uint8_t)(20+n*4));
    byte(0x3d);u32(0x80000000u);jcc(0x84,DEST_GRAF_ERRO);empilhar_eax();
}
static void console_nativo(const p_instrucao *i){
    uint32_t a=(uint32_t)i->arg;unsigned tipo;
    if(i->op==P_LER_CONSOLE){tipo=a>>8;B(0x8d,0x9d);u32(0u-4*((a&255u)+1));}
    else if(i->op==P_LER_CONSOLE_VETOR){
        tipo=a>>16;byte(0x58);limite_eax(a&255u);B(0xf7,0xd8,0x8d,0x9c,0x85);u32(0u-4*(((a>>8)&255u)+1));
    }else{
        tipo=a>>24;B(0x5b,0x58);limite_eax((a>>8)&255u);
        B(0x81,0xfb);u32(a&255u);jcc(0x83,DEST_INDICE);
        B(0x69,0xc0);u32(a&255u);B(0x01,0xd8,0xf7,0xd8,0x8d,0x9c,0x85);u32(0u-4*(((a>>16)&255u)+1));
    }
    /* Mensagem RX, tamanho em bytes; ponteiros só quando necessários. */
    byte(0x68);u32(sizeof("Valor inválido. Digite novamente.\n")-1);
    mov_abs(0xb9,DEST_MSG_CONSOLE_RETRY);byte(0x51);
    if(tipo==3){mov_abs(0xb9,DEST_REAL_LER);byte(0x51);}else B(0x6a,0);
    if(tipo==1){mov_abs(0xb9,DEST_ALOCAR);byte(0x51);}else B(0x6a,0);
    B(0x53,0x6a,(uint8_t)tipo);call(DEST_CONSOLE);B(0x83,0xc4,24);
    if(g.usa_cadeia){B(0x83,0xf8,0xfe);jcc(0x84,DEST_CADEIA);}
    B(0x85,0xc0);jcc(0x88,DEST_CONSOLE_ERRO);
}
static void http_nativo(const p_codigo *p,const p_instrucao *i){
    byte(0x58);mov_abs(0xb9,DEST_ALOCAR);byte(0x51);mov_abs(0xb9,DEST_RESOLVER);byte(0x51);
    byte(0x68);u32(p->texto_usado);mov_abs(0xb9,DEST_BASE_TEXTO);
    B(0x51,0x50,0x6a,(uint8_t)(i->op==P_HTTP_TRECHO));call(DEST_HTTP);B(0x83,0xc4,24);
    B(0x83,0xf8,0xfe);jcc(0x84,DEST_CADEIA);B(0x85,0xc0);jcc(0x88,DEST_TEXTO);empilhar_eax();
}
static void escrever_nome(unsigned dest,unsigned indice,const char *nome){
    unsigned n=0;while(n<24&&nome[n])n++;
    byte(0xb8);u32(1);mov_abs(0xbb,dest);B(0x81,0xc3);u32(indice*24);byte(0xb9);u32(n);B(0xcd,0x80);
}
static void imprimir_numero(uint32_t n){byte(0xb8);u32(n);call(DEST_IMPRIMIR);}
static void teste_copiar(bool restaurar){
    if(restaurar){B(0x8b,0x35);u32(USUARIO_DADOS+TEST_SNAPSHOT);byte(0xbf);u32(USUARIO_DADOS);}
    else{byte(0xbe);u32(USUARIO_DADOS);B(0x8b,0x3d);u32(USUARIO_DADOS+TEST_SNAPSHOT);}
    byte(0xb9);u32(TEST_PROVIDERS/4);B(0xfc,0xf3,0xa5);
    if(g.usa_cadeia){
        if(restaurar){B(0x81,0xc6);u32(4080-TEST_PROVIDERS);byte(0xbf);u32(USUARIO_DADOS+4080);}
        else{byte(0xbe);u32(USUARIO_DADOS+4080);B(0x81,0xc7);u32(4080-TEST_PROVIDERS);}
        B(0xb9);u32(4);B(0xf3,0xa5);
        if(restaurar){B(0x8b,0x3d);u32(USUARIO_DADOS+4080);}
        else{B(0x8b,0x35);u32(USUARIO_DADOS+4080);}
        byte(0xb9);u32(8192);B(0xf3,0xa5);
    }
    B(0x8d,0xbd);u32(0u-4*P_CELULAS);B(0x31,0xc0,0xb9);u32(P_CELULAS);B(0xf3,0xab);
}
static void limpar_provedores(void){
    for(unsigned off=TEST_PROVIDERS;off<=TEST_ALEATORIO;off+=4){
        B(0xc7,0x05);u32(USUARIO_DADOS+off);u32(0);
    }
    if(g.usa_ipc){
        B(0xc7,0x05);u32(USUARIO_DADOS+4072);u32(0);
        B(0xc7,0x05);u32(USUARIO_DADOS+4076);u32(0);
    }
}
static void teste_inicio_nativo(const p_codigo *p,unsigned u){
    B(0x89,0x25);u32(USUARIO_DADOS+TEST_ESP);
    B(0x89,0x2d);u32(USUARIO_DADOS+TEST_EBP);
    mov_abs(0xb8,p->testes[u].fim);byte(0xa3);u32(USUARIO_DADOS+TEST_FIM);
    B(0xc7,0x05);u32(USUARIO_DADOS+TEST_ERROS);u32(0);
    limpar_provedores();teste_copiar(false);
}
static void teste_fim_nativo(const p_codigo *p,unsigned u){
    B(0x83,0x3d);u32(USUARIO_DADOS+TEST_ERROS);byte(0);
    unsigned falhou=curto(0x85);
    B(0xff,0x05);u32(USUARIO_DADOS+TEST_OK);imprimir_msg(DEST_TEST_OK,sizeof st_ok-1);unsigned nome=pular();
    ajustar(falhou,g.n);B(0xff,0x05);u32(USUARIO_DADOS+TEST_FALHAS);imprimir_msg(DEST_TEST_FALHA,sizeof st_falha-1);
    ajustar(nome,g.n);escrever_nome(DEST_TEST_NOMES,u,p->testes[u].nome);imprimir_msg(DEST_NOVA_LINHA,1);
    B(0xc7,0x05);u32(USUARIO_DADOS+TEST_FIM);u32(0);
    limpar_provedores();teste_copiar(true);
}
static void afirmar_nativo(const p_codigo *p,bool msg){
    if(msg)binario();else byte(0x58);
    B(0x85,0xc0);unsigned ok=curto(0x85);
    B(0xff,0x05);u32(USUARIO_DADOS+TEST_ERROS);
    if(msg)byte(0x53);
    imprimir_msg(DEST_TEST_ASSERT,sizeof st_assert-1);
    if(msg){B(0x58,0x31,0xdb);texto_chamada(p,6);texto_resultado(20);imprimir_msg(DEST_NOVA_LINHA,1);}
    else imprimir_msg(DEST_TEST_FALSO,sizeof st_falso-1);
    ajustar(ok,g.n);
}
static void resumo_nativo(void){
    imprimir_msg(DEST_TEST_RESUMO,sizeof st_resumo-1);
    byte(0xa1);u32(USUARIO_DADOS+TEST_OK);call(DEST_IMPRIMIR);imprimir_msg(DEST_TEST_PASSARAM,sizeof st_passaram-1);
    byte(0xa1);u32(USUARIO_DADOS+TEST_FALHAS);call(DEST_IMPRIMIR);imprimir_msg(DEST_TEST_FALHARAM,sizeof st_falharam-1);
    B(0x83,0x3d);u32(USUARIO_DADOS+TEST_FALHAS);byte(0);unsigned ok=curto(0x84);
    imprimir_msg(DEST_TEST_BLOQUEIO,sizeof st_bloqueio-1);sair_erro();ajustar(ok,g.n);
}
static void modelo_nativo(const p_codigo *p,unsigned u){
    imprimir_msg(DEST_MODELO_PREFIXO,sizeof sm_prefixo-1);escrever_nome(DEST_MODELO_NOMES,u,p->modelos[u].nome);
    imprimir_msg(DEST_MODELO_SEP,sizeof sm_sep-1);imprimir_numero(p->modelos[u].alcancaveis);
    imprimir_msg(DEST_MODELO_BARRA,1);imprimir_numero(p->modelos[u].total);imprimir_msg(DEST_MODELO_ESTADOS,sizeof sm_estados-1);
}
static void instrucao_real(const p_codigo *p,const p_instrucao *i,unsigned d){
    unsigned textos=p->texto_usado;
    uint32_t u=(uint32_t)i->arg;
    if(u&&i->op>=P_SOMAR&&i->op<=P_DIVIDIR){real_binario(i);return;}
    if(u&&i->op>=P_IGUAL&&i->op<=P_MAIOR_IGUAL){real_comparar(i);return;}
    switch(i->op){
        case P_LER_GLOBAL:case P_GUARDAR_GLOBAL:case P_ZERAR_GLOBAL:
        case P_LER_GLOBAL_INDICE:case P_GUARDAR_GLOBAL_INDICE:
        case P_EMPILHAR_GLOBAL_REGISTRO:case P_GUARDAR_GLOBAL_REGISTRO:global_nativa(p,i);return;
        case P_VALOR:byte(0x68);u32(u);return;
        case P_LER_REF:case P_GUARDAR_REF:ref_nativa(u,i->op==P_GUARDAR_REF);return;
        case P_LER:B(0xff,0xb5);u32(0u-4*(u+1));return;
        case P_GUARDAR:B(0x58,0x89,0x85);u32(0u-4*(u+1));return;
        case P_ZERAR:B(0x8d,0xbd);u32(0u-4*((u>>8)+(u&255)));byte(0xb9);u32(u&255);B(0x31,0xc0,0xfc,0xf3,0xab);return;
        case P_LER_VETOR:case P_GUARDAR_VETOR:vetor_nativo(u,i->op==P_GUARDAR_VETOR);return;
        case P_LER_MATRIZ:case P_GUARDAR_MATRIZ:matriz_nativa(u,i->op==P_GUARDAR_MATRIZ);return;
        case P_INDICE_LIMITE:B(0x58);limite_eax(u);empilhar_eax();return;
        case P_EMPILHAR_REGISTRO:empilhar_reg(u);return;
        case P_GUARDAR_REGISTRO:guardar_reg(u);return;
        case P_COPIAR_REGISTRO:empilhar_reg(u);guardar_reg(u);return;
        case P_SOMAR:ALU_1(soma,over,DEST_OVER);return;
        case P_SUBTRAIR:ALU_1(sub,over,DEST_OVER);return;
        case P_MULTIPLICAR:ALU_1(mul,over,DEST_OVER);return;
        case P_DIVIDIR:ALU_2(div,zero,DEST_ZERO,over,DEST_OVER);return;
        case P_RESTO:ALU_1(resto,zero,DEST_ZERO);return;
        case P_NEGAR:ALU_1(neg,over,u?DEST_REAL_ERRO:DEST_OVER);return;
        case P_ABSOLUTO:ALU_1(abs,over,DEST_OVER);return;
        case P_NAO:ALU_N(nao);return;
        case P_BOOL:ALU_N(bool);return;
        case P_IGUAL:ALU_N(igual);return;
        case P_DIFERENTE:ALU_N(dif);return;
        case P_MENOR:ALU_N(menor);return;
        case P_MAIOR:ALU_N(maior);return;
        case P_MENOR_IGUAL:ALU_N(menorig);return;
        case P_MAIOR_IGUAL:ALU_N(maiorig);return;
        case P_SALTO:reg(pular(),u,false);return;
        case P_SALTO_FALSO:case P_SALTO_VERDADE:B(0x58,0x85,0xc0);jcc(i->op==P_SALTO_FALSO?0x84:0x85,u);return;
        case P_CHAMAR:
            call(DEST_FUNCAO+u);
            if(g.retornos[u])return; // retorno agregado já substituiu os argumentos
            if(p->funcoes[u].argumentos_celulas){B(0x81,0xc4);u32(4*p->funcoes[u].argumentos_celulas);}
            empilhar_eax();return;
        case P_DESCARTAR:B(0x83,0xc4,4);return;
        case P_REAL_CONVERTER:real_unario(DEST_REAL_INT);return;
        case P_REAL_RAIZ:real_unario(DEST_REAL_RAIZ);return;
        case P_REAL_POTENCIA:binario();reservar_resultado();B(0x53,0x50);call(DEST_REAL_POT);real_status(12);return;
        case P_REAL_ARREDONDAR:B(0x58,0x50);call(DEST_REAL_ARRED);B(0x83,0xc4,4,0x50);return;
        case P_EXIBIR_REAL:real_exibir();return;
        case P_EXIBIR:byte(0x58);call(DEST_IMPRIMIR);return;
        case P_PROVER:{
            unsigned off=u==P_EFX_FS?TEST_FS:u==P_EFX_REDE?TEST_REDE:u==P_EFX_RELOGIO?TEST_RELOGIO:TEST_ALEATORIO;
            byte(0x58);byte(0xa3);u32(USUARIO_DADOS+off);
            B(0x81,0x0d);u32(USUARIO_DADOS+TEST_PROVIDERS);u32(u);return;
        }
        case P_TESTE_INICIO:teste_inicio_nativo(p,u);return;
        case P_TESTE_FIM:teste_fim_nativo(p,u);return;
        case P_AFIRMAR:afirmar_nativo(p,u!=0);return;
        case P_TESTE_RESUMO:resumo_nativo();return;
        case P_MODELO_RELATORIO:modelo_nativo(p,u);return;
        case P_HTTP_GET:case P_HTTP_TRECHO:http_nativo(p,i);return;
        case P_LER_CONSOLE:case P_LER_CONSOLE_VETOR:case P_LER_CONSOLE_MATRIZ:console_nativo(i);return;
        case P_GRAF_ABRIR:case P_GRAF_APRES:case P_GRAF_TECLA:case P_GRAF_FECHAR:case P_GRAF_CLIQUE:case P_GRAF_PONTEIRO:case P_COR_RGB:case P_GRAF_LIMPAR:case P_GRAF_RET:case P_GRAF_LINHA:case P_GRAF_CIRCULO:case P_GRAF_TEXTO:grafico_nativo(p,i);return;
        case P_JSON_VALIDAR:case P_JSON_CONTAR:case P_JSON_EXISTE:case P_JSON_OBTER:case P_JSON_INDICE:json_nativo(p,i);return;
        case P_ARG_CONTAR:case P_ARG_OBTER:case P_AMBIENTE:args_nativos(p,i);return;
        case P_IPC_PUBLICAR:case P_IPC_LOCALIZAR:case P_IPC_ENVIAR:case P_IPC_ENVIAR_HEX:case P_IPC_RECEBER:case P_IPC_RECEBER_HEX:case P_IPC_STATUS:case P_IPC_ORIGEM:case P_IPC_FECHAR:ipc_nativo(p,i);return;
        case P_FS_EXISTE:case P_FS_TAMANHO:case P_FS_LER:case P_FS_ESCREVER:case P_FS_LISTAR:case P_FS_REMOVER:
        case P_FS_RENOMEAR:case P_FS_ANEXAR:case P_FS_TRECHO:arquivo_nativo(p,i);return;
        case P_AGORA:byte(0xb8);u32(4);B(0xcd,0x80,0x6b,0xc0,10);empilhar_eax();return;
        case P_ESPERAR:espera_nativa();return;
        case P_ALEATORIO:aleatorio_nativo();return;
        case P_DATA_HORA:data_hora_nativa(p);return;
        case P_TEXTO_CARACTERES:case P_TEXTO_COMECA:case P_TEXTO_TERMINA:case P_TEXTO_TRECHO:
        case P_TEXTO_MAIUSC:case P_TEXTO_MINUSC:case P_TEXTO_APARAR:case P_TEXTO_REPETIR:case P_TEXTO_TROCAR:case P_TEXTO_PARTES:case P_TEXTO_PARTE:unicode_nativo(p,i);return;
        case P_REAL_TEXTO:texto_real_nativo(p);return;
        case P_TEXTO_INT:case P_TEXTO_REAL:texto_converter(p,i->op==P_TEXTO_REAL);return;
        case P_JUNTAR:case P_INTEIRO_TEXTO:case P_TAMANHO_TEXTO:case P_TEXTO_IGUAL:case P_TEXTO_DIFERENTE:case P_TEXTO_CONTEM:texto_op_nativo(p,i);return;
        case P_EXIBIR_TEXTO:if(g.usa_cadeia){texto_op_nativo(p,i);return;}B(0x58,0xba);u32(textos);mov_abs(0xbe,DEST_BASE_TEXTO);mov_abs(0xbf,DEST_ADDR_ERRO_TEXTO);call(DEST_LITERAL);return;
        case P_GUARDA_REFINAMENTO:byte(0x58);guarda_refinada(p,u);empilhar_eax();return;
        case P_FALHA_RETORNO_REFINADO:reg(pular(),DEST_SEM_REFINADO,false);return;
        case P_FALHA_RETORNO:reg(pular(),DEST_SEM_RETORNO,false);return;
        case P_RETORNAR_REGISTRO:{
            unsigned n=p->funcoes[d].argumentos_celulas;
            // Copiar células do topo para região do chamador, sem alias:
            // origem termina abaixo EBP-256, destino começa >= EBP-248.
            // Preservar retorno e EBP antes de sobrescrever o frame.
            B(0x8b,0x55,4,0x8b,0x5d,0,0x89,0xe6,0x8d,0xbd);u32(8+4*n-4*u);
            byte(0xb9);u32(u);B(0xfc,0xf3,0xa5,0x8d,0xa7);u32(0u-4*u);
            B(0xff,0x0d);u32(USUARIO_DADOS);B(0x89,0xdd,0x52,0xc3);return;
        }
        case P_RETORNAR:
            if(d==p->total_funcoes){B(0x5b,0x31,0xc0,0xcd,0x80,0x0f,0x0b);}
            else{byte(0x58);if(p->funcoes[d].refinamento_retorno)guarda_refinada(p,p->funcoes[d].refinamento_retorno-1);B(0xff,0x0d);u32(USUARIO_DADOS);B(0x89,0xec,0x5d,0xc3);}
            return;
        default:g.falhou=true;return;
    }
}
static void mock_empilhar(unsigned off){byte(0xa1);u32(USUARIO_DADOS+off);empilhar_eax();}
static void mock_constante(int32_t v){byte(0x68);u32((uint32_t)v);}
static void mock_fs_presente(void){byte(0xa1);u32(USUARIO_DADOS+TEST_PROVIDERS);B(0x83,0xe0,P_EFX_FS);}
/* Data simulada: época fixa 1970-01-01, relógio int32 ms não negativo.
 * DIV 1000, 86400, 3600, 60; ESI mantém resto entre campos. */
static void mock_dividir(unsigned divisor){
    B(0x31,0xd2,0xb9);u32(divisor);B(0xf7,0xf1);
}
static void mock_dois(unsigned off){
    mock_dividir(10);
    B(0x04,'0',0x80,0xc2,'0',0x88,0x44,0x24,(uint8_t)off,0x88,0x54,0x24,(uint8_t)(off+1));
}
static void mock_data(const p_codigo *p){
    byte(0xa1);u32(USUARIO_DADOS+TEST_RELOGIO);B(0x85,0xc0);jcc(0x88,DEST_SERVICO);
    B(0x83,0xec,20);
    static const char base[20]="1970-01-01 00:00:00";
    for(unsigned j=0;j<20;j+=4){
        B(0xc7,0x44,0x24,(uint8_t)j);
        u32((uint32_t)(uint8_t)base[j]|((uint32_t)(uint8_t)base[j+1]<<8)|((uint32_t)(uint8_t)base[j+2]<<16)|((uint32_t)(uint8_t)base[j+3]<<24));
    }
    mock_dividir(1000);mock_dividir(86400);B(0x89,0xd6,0x40);mock_dois(8);
    B(0x89,0xf0);mock_dividir(3600);B(0x89,0xd6);mock_dois(11);
    B(0x89,0xf0);mock_dividir(60);B(0x89,0xd6);mock_dois(14);
    B(0x89,0xf0);mock_dois(17);
    B(0x89,0xe0,0x31,0xdb);texto_chamada(p,7);texto_resultado(40);empilhar_eax();
}
static void mock_ipc_status(bool recebe){
    B(0xc7,0x05);u32(USUARIO_DADOS+4072);u32((uint32_t)-13);
    if(recebe){B(0xc7,0x05);u32(USUARIO_DADOS+4076);u32(0);}
    mock_constante(recebe?0:-13);
}
static void mock_instrucao(const p_codigo *p,const p_instrucao *i){
    switch(i->op){
        case P_FS_LER:B(0x83,0xc4,4);mock_empilhar(TEST_FS);return;
        case P_HTTP_GET:case P_HTTP_TRECHO:B(0x83,0xc4,4);mock_empilhar(TEST_REDE);return;
        case P_AGORA:mock_empilhar(TEST_RELOGIO);return;
        case P_DATA_HORA:mock_data(p);return;
        case P_ARG_CONTAR:mock_constante(0);return;
        case P_ARG_OBTER:byte(0x58);B(0x85,0xc0);jcc(0x85,DEST_ARGS_ERRO);mock_constante(0);return;
        case P_AMBIENTE:B(0x83,0xc4,4);mock_constante(0);return;
        case P_IPC_PUBLICAR:case P_IPC_LOCALIZAR:B(0x83,0xc4,4);mock_ipc_status(false);return;
        case P_IPC_ENVIAR:case P_IPC_ENVIAR_HEX:B(0x83,0xc4,8);mock_ipc_status(false);return;
        case P_IPC_FECHAR:mock_ipc_status(false);return;
        case P_IPC_RECEBER:case P_IPC_RECEBER_HEX:mock_ipc_status(true);return;
        case P_GRAF_ABRIR:case P_GRAF_APRES:case P_GRAF_TECLA:case P_GRAF_FECHAR:case P_GRAF_CLIQUE:case P_GRAF_PONTEIRO:mock_constante(-13);return;
        case P_GRAF_LIMPAR:B(0x83,0xc4,4);mock_constante(-13);return;
        case P_GRAF_RET:case P_GRAF_LINHA:B(0x83,0xc4,20);mock_constante(-13);return;
        case P_GRAF_CIRCULO:case P_GRAF_TEXTO:B(0x83,0xc4,16);mock_constante(-13);return;
        case P_ALEATORIO:mock_empilhar(TEST_ALEATORIO);return;
        case P_FS_EXISTE:B(0x83,0xc4,4);mock_fs_presente();B(0x0f,0x95,0xc0,0x0f,0xb6,0xc0);empilhar_eax();return;
        case P_FS_ESCREVER:B(0x83,0xc4,8);mock_constante(0);return;
        case P_FS_LISTAR:mock_constante(0);return;
        case P_FS_REMOVER:B(0x83,0xc4,4);mock_constante(-13);return;
        case P_FS_RENOMEAR:case P_FS_ANEXAR:B(0x83,0xc4,8);mock_constante(-13);return;
        case P_FS_TAMANHO:{
            B(0x83,0xc4,4);mock_fs_presente();B(0x85,0xc0);unsigned ausente=curto(0x84);
            byte(0xa1);u32(USUARIO_DADOS+TEST_FS);B(0x31,0xdb);texto_chamada(p,0);texto_resultado(20);empilhar_eax();
            unsigned fim=pular();ajustar(ausente,g.n);mock_constante(-2);ajustar(fim,g.n);return;
        }
        case P_FS_TRECHO:
            mock_fs_presente();B(0x85,0xc0);jcc(0x84,DEST_FS_ERRO);
            B(0x5a,0x5b,0x58);byte(0xa1);u32(USUARIO_DADOS+TEST_FS);
            mov_abs(0xb9,DEST_ALOCAR);byte(0x51);mov_abs(0xb9,DEST_RESOLVER);byte(0x51);
            byte(0x68);u32(p->texto_usado);mov_abs(0xb9,DEST_BASE_TEXTO);
            B(0x51,0x52,0x53,0x50,0x6a,11);call(DEST_UNICODE);B(0x83,0xc4,32);
            B(0x83,0xf8,0xfe);jcc(0x84,DEST_CADEIA);B(0x85,0xc0);jcc(0x88,DEST_FS_ERRO);empilhar_eax();return;
        case P_ESPERAR:byte(0x58);byte(0x3d);u32(600000);jcc(0x87,DEST_SERVICO);mock_constante(0);return;
        default:g.falhou=true;return;
    }
}
static void instrucao(const p_codigo *p,const p_instrucao *i,unsigned d){
    if(g.usa_testes&&mock_suportado(i->op)){
        B(0x83,0x3d);u32(USUARIO_DADOS+TEST_FIM);byte(0);
        unsigned real=curto(0x84);mock_instrucao(p,i);unsigned fim=pular();
        ajustar(real,g.n);instrucao_real(p,i,d);ajustar(fim,g.n);return;
    }
    instrucao_real(p,i,d);
}
static void marca(unsigned alvo){g.especiais[alvo-DEST_OVER]=(uint16_t)g.n;}
bool p_emitir_x86(const p_codigo *p,uint8_t *saida,unsigned capacidade,unsigned *tamanho,p_erro_nativo *e){
    if(e)memset(e,0,sizeof *e);
    if(!saida||!tamanho||!capacidade)return erro_em(e,0,"P nativo: destino inválido");
    memset(&g,0,sizeof g);g.cap=capacidade<BRX_COD_MAX_P?capacidade:BRX_COD_MAX_P;
    if(!validar(p,e))return false;
    B(0xfc); // CLD, a VM de hardware começa com pilha limpa e páginas zeradas.
    if(g.usa_cadeia){
        byte(0xb8);u32(13);byte(0xbb);u32(8);B(0xcd,0x80);byte(0x3d);u32(USUARIO_HEAP);jcc(0x82,DEST_CADEIA);
        byte(0x3d);u32(USUARIO_HEAP_FIM-8*PAGINA);jcc(0x87,DEST_CADEIA);
        byte(0xa9);u32(PAGINA-1);jcc(0x85,DEST_CADEIA);
        byte(0xa3);u32(USUARIO_DADOS+4080);B(0xc7,0x05);u32(USUARIO_DADOS+4084);u32(0);B(0xc7,0x05);u32(USUARIO_DADOS+4088);u32(0);
    }
    if(g.usa_testes){
        unsigned paginas=g.usa_cadeia?9:1;byte(0xb8);u32(27);byte(0xbb);u32(paginas);B(0xcd,0x80);
        byte(0x3d);u32(USUARIO_HEAP_GRANDE);jcc(0x82,DEST_PILHA);
        byte(0x3d);u32(USUARIO_GRANDE_FIM-paginas*PAGINA);jcc(0x87,DEST_PILHA);
        byte(0xa9);u32(PAGINA-1);jcc(0x85,DEST_PILHA);byte(0xa3);u32(USUARIO_DADOS+TEST_SNAPSHOT);
    }
    if(p->total_funcoes)reg(pular(),DEST_FUNCAO+p->total_funcoes,false);
    for(unsigned pc=0;pc<p->tamanho;pc++){
        unsigned d=g.donos[pc];
        if(pc==g.entradas[d])prologo(p,d);
        g.offsets[pc]=(uint16_t)g.n;
        instrucao(p,&p->instrucoes[pc],d);
        if(g.falhou)return erro_em(e,&p->instrucoes[pc],"P nativo: limite BRX2 de 32 KiB excedido");
    }
    static const char over[]="P nativo: inteiro fora do limite\n";
    static const char zero[]="P nativo: divisão por zero\n";
    static const char texto[]="P nativo: índice de texto inválido\n";
    static const char pilha[]="P nativo: limite de pilha de chamadas\n";
    static const char real[]="P nativo: real inválido ou fora do limite\n";
    static const char indice[]="P nativo: índice fora do vetor ou matriz\n";
    static const char console[]="P nativo: console indisponível\n";
    static const char console_retry[]="Valor inválido. Digite novamente.\n";
    static const char graf[]="P nativo: componente RGB ou handle de texto inválido\n";
    static const char json[]="P nativo JSON001: documento inválido\n";
    static const char json_tipo[]="P nativo JSON003: tipo de recipiente incompatível\n";
    static const char json_ausente[]="P nativo JSON002: campo ou índice ausente\n";
    static const char json_dup[]="P nativo JSON004: chave ambígua duplicada\n";
    static const char json_texto[]="P nativo JSON005: texto contém NUL ou excede limite\n";
    static const char args[]="P nativo: argumentos inválidos ou índice fora do limite\n";
    static const char fs[]="P nativo: operação de arquivo privado recusada ou indisponível\n";
    static const char servico[]="P nativo: serviço de tempo inválido ou indisponível\n";
    static const char unicode[]="P nativo: UTF-8 ou intervalo de texto inválido\n";
    static const char conversao[]="P nativo: conversão de cadeia inválida ou fora do limite\n";
    static const char cadeia[]="P nativo: cadeia excede 511 bytes ou arena de 64 cadeias esgotada\n";
    static const char refinado[]="P nativo REF001: valor fora do intervalo refinado\n";
    static const char sem_refinado[]="P nativo REF001: função refinada terminou sem retorno\n";
    static const char global[]="P nativo: global inválida, constante ou não inicializada\n";
    static const char ref[]="P nativo: referência local fora do limite\n";
    static const char sem_retorno[]="P nativo: função de registro terminou sem retorno\n";
    static const char registro[]="P nativo: região de registro inválida\n";
    marca(DEST_OVER);erro_stub(DEST_MSG_OVER,sizeof over-1);
    marca(DEST_ZERO);erro_stub(DEST_MSG_ZERO,sizeof zero-1);
    marca(DEST_TEXTO);marca(DEST_ADDR_ERRO_TEXTO);erro_stub(DEST_MSG_TEXTO,sizeof texto-1);
    marca(DEST_PILHA);erro_stub(DEST_MSG_PILHA,sizeof pilha-1);
    if(g.usa_console){marca(DEST_CONSOLE_ERRO);erro_stub(DEST_MSG_CONSOLE,sizeof console-1);}
    if(g.usa_graf){marca(DEST_GRAF_ERRO);erro_stub(DEST_MSG_GRAF,sizeof graf-1);}
    if(g.usa_json){marca(DEST_JSON_ERRO);erro_stub(DEST_MSG_JSON,sizeof json-1);marca(DEST_JSON_TIPO);erro_stub(DEST_MSG_JSON_TIPO,sizeof json_tipo-1);
        marca(DEST_JSON_AUSENTE);erro_stub(DEST_MSG_JSON_AUSENTE,sizeof json_ausente-1);
        marca(DEST_JSON_DUP);erro_stub(DEST_MSG_JSON_DUP,sizeof json_dup-1);
        marca(DEST_JSON_TEXTO);erro_stub(DEST_MSG_JSON_TEXTO,sizeof json_texto-1);}
    if(g.usa_args){marca(DEST_ARGS_ERRO);erro_stub(DEST_MSG_ARGS,sizeof args-1);}
    if(g.usa_fs){marca(DEST_FS_ERRO);erro_stub(DEST_MSG_FS,sizeof fs-1);}
    if(g.usa_servico){marca(DEST_SERVICO);erro_stub(DEST_MSG_SERVICO,sizeof servico-1);}
    if(g.usa_unicode){marca(DEST_UNICODE_ERRO);erro_stub(DEST_MSG_UNICODE,sizeof unicode-1);}
    if(g.usa_conversao){marca(DEST_CONVERTER);erro_stub(DEST_MSG_CONVERTER,sizeof conversao-1);}
    if(g.usa_cadeia){marca(DEST_CADEIA);erro_stub(DEST_MSG_CADEIA,sizeof cadeia-1);}
    if(g.usa_refinado){marca(DEST_REFINADO);erro_stub(DEST_MSG_REFINADO,sizeof refinado-1);marca(DEST_SEM_REFINADO);erro_stub(DEST_MSG_SEM_REFINADO,sizeof sem_refinado-1);}
    if(g.usa_global){marca(DEST_GLOBAL);erro_stub(DEST_MSG_GLOBAL,sizeof global-1);}
    if(g.usa_ref){marca(DEST_REF);erro_stub(DEST_MSG_REF,sizeof ref-1);}
    if(g.usa_indice){marca(DEST_INDICE);erro_stub(DEST_MSG_INDICE,sizeof indice-1);}
    if(g.usa_registro){marca(DEST_REGISTRO);erro_stub(DEST_MSG_REGISTRO,sizeof registro-1);marca(DEST_SEM_RETORNO);erro_stub(DEST_MSG_SEM_RETORNO,sizeof sem_retorno-1);}
    if(g.usa_real){marca(DEST_REAL_ERRO);erro_stub(DEST_MSG_REAL,sizeof real-1);}
    marca(DEST_IMPRIMIR);bloco(p_modelo_inteiro_inicio,(unsigned)((uintptr_t)p_modelo_inteiro_fim-(uintptr_t)p_modelo_inteiro_inicio));
    marca(DEST_LITERAL);bloco(p_modelo_texto_inicio,(unsigned)((uintptr_t)p_modelo_texto_fim-(uintptr_t)p_modelo_texto_inicio));
    if(g.usa_texto_op){
        marca(DEST_TEXTO_OP);unsigned base=g.n,n=(unsigned)((uintptr_t)p_modelo_texto_op_fim-(uintptr_t)p_modelo_texto_op_inicio);
        if(g.usa_unicode||g.usa_fs||g.usa_ipc||g.usa_args||g.usa_graf||g.usa_console||g.usa_http){
            uintptr_t r=(uintptr_t)p_modelo_texto_resolver-(uintptr_t)p_modelo_texto_op_inicio,a=(uintptr_t)p_modelo_texto_alocar-(uintptr_t)p_modelo_texto_op_inicio;
            if(r>=n||a>=n)return erro_em(e,0,"P nativo: modelo texto inválido");
            g.especiais[DEST_RESOLVER-DEST_OVER]=(uint16_t)(base+r);g.especiais[DEST_ALOCAR-DEST_OVER]=(uint16_t)(base+a);
        }
        bloco(p_modelo_texto_op_inicio,n);
    }
    if(g.usa_unicode){marca(DEST_UNICODE);
        unsigned n=(unsigned)((uintptr_t)p_modelo_unicode_fim-(uintptr_t)p_modelo_unicode_inicio);
        uintptr_t u=(uintptr_t)p_modelo_unicode_contar-(uintptr_t)p_modelo_unicode_inicio;
        if(u>=n)return erro_em(e,0,"P nativo: modelo UTF-8 inválido");
        g.especiais[DEST_UTF8_CONTAR-DEST_OVER]=(uint16_t)(g.n+u);bloco(p_modelo_unicode_inicio,n);}
    if(g.usa_ipc){marca(DEST_IPC);bloco(p_modelo_ipc_inicio,(unsigned)((uintptr_t)p_modelo_ipc_fim-(uintptr_t)p_modelo_ipc_inicio));}
    if(g.usa_fs){marca(DEST_FS);bloco(p_modelo_fs_inicio,(unsigned)((uintptr_t)p_modelo_fs_fim-(uintptr_t)p_modelo_fs_inicio));}
    if(g.usa_args){marca(DEST_ARGS);bloco(p_modelo_args_inicio,(unsigned)((uintptr_t)p_modelo_args_fim-(uintptr_t)p_modelo_args_inicio));}
    if(g.usa_json){marca(DEST_JSON);bloco(p_modelo_json_inicio,(unsigned)((uintptr_t)p_modelo_json_fim-(uintptr_t)p_modelo_json_inicio));}
    if(g.usa_graf){marca(DEST_GRAF);bloco(p_modelo_graf_inicio,(unsigned)((uintptr_t)p_modelo_graf_fim-(uintptr_t)p_modelo_graf_inicio));}
    if(g.usa_console){marca(DEST_CONSOLE);bloco(p_modelo_console_inicio,(unsigned)((uintptr_t)p_modelo_console_fim-(uintptr_t)p_modelo_console_inicio));}
    if(g.usa_http){marca(DEST_HTTP);bloco(p_modelo_http_inicio,(unsigned)((uintptr_t)p_modelo_http_fim-(uintptr_t)p_modelo_http_inicio));}
    if(g.usa_testes){
        marca(DEST_TEST_NOMES);for(unsigned i=0;i<p->total_testes;i++)bloco((const uint8_t*)p->testes[i].nome,24);
        marca(DEST_TEST_OK);bloco((const uint8_t*)st_ok,sizeof st_ok-1);marca(DEST_TEST_FALHA);bloco((const uint8_t*)st_falha,sizeof st_falha-1);
        marca(DEST_TEST_ASSERT);bloco((const uint8_t*)st_assert,sizeof st_assert-1);marca(DEST_TEST_FALSO);bloco((const uint8_t*)st_falso,sizeof st_falso-1);
        marca(DEST_TEST_RESUMO);bloco((const uint8_t*)st_resumo,sizeof st_resumo-1);marca(DEST_TEST_PASSARAM);bloco((const uint8_t*)st_passaram,sizeof st_passaram-1);
        marca(DEST_TEST_FALHARAM);bloco((const uint8_t*)st_falharam,sizeof st_falharam-1);marca(DEST_TEST_BLOQUEIO);bloco((const uint8_t*)st_bloqueio,sizeof st_bloqueio-1);
        marca(DEST_NOVA_LINHA);byte(sn_linha[0]);
    }
    if(g.usa_modelos){
        marca(DEST_MODELO_NOMES);for(unsigned i=0;i<p->total_modelos;i++)bloco((const uint8_t*)p->modelos[i].nome,24);
        marca(DEST_MODELO_PREFIXO);bloco((const uint8_t*)sm_prefixo,sizeof sm_prefixo-1);marca(DEST_MODELO_BARRA);byte(sm_barra[0]);
        marca(DEST_MODELO_SEP);bloco((const uint8_t*)sm_sep,sizeof sm_sep-1);marca(DEST_MODELO_ESTADOS);bloco((const uint8_t*)sm_estados,sizeof sm_estados-1);
    }
    marca(DEST_BASE_TEXTO);bloco((const uint8_t*)p->textos,p->texto_usado);
    marca(DEST_MSG_OVER);bloco((const uint8_t*)over,sizeof over-1);
    marca(DEST_MSG_ZERO);bloco((const uint8_t*)zero,sizeof zero-1);
    marca(DEST_MSG_TEXTO);bloco((const uint8_t*)texto,sizeof texto-1);
    marca(DEST_MSG_PILHA);bloco((const uint8_t*)pilha,sizeof pilha-1);
    if(g.usa_console){marca(DEST_MSG_CONSOLE);bloco((const uint8_t*)console,sizeof console-1);marca(DEST_MSG_CONSOLE_RETRY);bloco((const uint8_t*)console_retry,sizeof console_retry-1);}
    if(g.usa_graf){marca(DEST_MSG_GRAF);bloco((const uint8_t*)graf,sizeof graf-1);}
    if(g.usa_json){marca(DEST_MSG_JSON);bloco((const uint8_t*)json,sizeof json-1);marca(DEST_MSG_JSON_TIPO);bloco((const uint8_t*)json_tipo,sizeof json_tipo-1);
        marca(DEST_MSG_JSON_AUSENTE);bloco((const uint8_t*)json_ausente,sizeof json_ausente-1);
        marca(DEST_MSG_JSON_DUP);bloco((const uint8_t*)json_dup,sizeof json_dup-1);
        marca(DEST_MSG_JSON_TEXTO);bloco((const uint8_t*)json_texto,sizeof json_texto-1);}
    if(g.usa_args){marca(DEST_MSG_ARGS);bloco((const uint8_t*)args,sizeof args-1);}
    if(g.usa_fs){marca(DEST_MSG_FS);bloco((const uint8_t*)fs,sizeof fs-1);}
    if(g.usa_servico){marca(DEST_MSG_SERVICO);bloco((const uint8_t*)servico,sizeof servico-1);}
    if(g.usa_unicode){marca(DEST_MSG_UNICODE);bloco((const uint8_t*)unicode,sizeof unicode-1);}
    if(g.usa_conversao){marca(DEST_MSG_CONVERTER);bloco((const uint8_t*)conversao,sizeof conversao-1);}
    if(g.usa_cadeia){marca(DEST_MSG_CADEIA);bloco((const uint8_t*)cadeia,sizeof cadeia-1);}
    if(g.usa_refinado){marca(DEST_MSG_REFINADO);bloco((const uint8_t*)refinado,sizeof refinado-1);marca(DEST_MSG_SEM_REFINADO);bloco((const uint8_t*)sem_refinado,sizeof sem_refinado-1);}
    if(g.usa_global){marca(DEST_MSG_GLOBAL);bloco((const uint8_t*)global,sizeof global-1);}
    if(g.usa_ref){marca(DEST_MSG_REF);bloco((const uint8_t*)ref,sizeof ref-1);}
    if(g.usa_indice){marca(DEST_MSG_INDICE);bloco((const uint8_t*)indice,sizeof indice-1);}
    if(g.usa_registro){marca(DEST_MSG_REGISTRO);bloco((const uint8_t*)registro,sizeof registro-1);marca(DEST_MSG_SEM_RETORNO);bloco((const uint8_t*)sem_retorno,sizeof sem_retorno-1);}
    if(g.usa_real){
        marca(DEST_MSG_REAL);bloco((const uint8_t*)real,sizeof real-1);
        const uint8_t *rot[]={modelo_real_de_inteiro,modelo_real_calcular,modelo_real_texto,modelo_real_raiz,modelo_real_potencia,modelo_real_arredondar,modelo_alu_comparar_misto,modelo_real_ler};
        unsigned n=(unsigned)((uintptr_t)p_modelo_real_fim-(uintptr_t)p_modelo_real_inicio),base=g.n;
        for(unsigned j=0;j<sizeof rot/sizeof *rot;j++){
            uintptr_t off=(uintptr_t)rot[j]-(uintptr_t)p_modelo_real_inicio;
            if(off>=n||base+off>BRX_COD_MAX_P)return erro_em(e,0,"P nativo: modelo real inválido");
            g.especiais[DEST_REAL_INT+j-DEST_OVER]=(uint16_t)(base+off);
        }
        bloco(p_modelo_real_inicio,n);
    }
    if(g.falhou)return erro_em(e,0,"P nativo: limite BRX2 de 32 KiB incluindo runtime e textos");
    for(unsigned j=0;j<g.patches;j++){
        const patch *a=&g.rel[j];unsigned alvo;
        if(a->alvo<DEST_FUNCAO){if(a->alvo>=p->tamanho)return erro_em(e,0,"P nativo: destino inválido");alvo=g.offsets[a->alvo];}
        else if(a->alvo<DEST_OVER){unsigned d=a->alvo-DEST_FUNCAO;if(d>p->total_funcoes)return erro_em(e,0,"P nativo: função inválida");alvo=g.funcoes[d];}
        else {if(a->alvo>=DEST_FIM)return erro_em(e,0,"P nativo: relocalização inválida");alvo=g.especiais[a->alvo-DEST_OVER];}
        if(a->absoluto){if(!p_x86_fix32(g.bytes,g.n,a->pos,USUARIO_IMAGEM+alvo))g.falhou=true;}
        else ajustar(a->pos,alvo);
    }
    if(g.falhou)return erro_em(e,0,"P nativo: relocalização fora da imagem");
    memcpy(saida,g.bytes,g.n);*tamanho=g.n;return true;
}
