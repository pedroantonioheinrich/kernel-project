/* Backend inicial P -> instruções x86 reais de um BRX, sem compilador
 * externo. O frontend P já valida sintaxe/tipos; o backend independente
 * verifica o recorte, limites de código/pilha e todos os destinos. */
#include "p_emitir_x86.h"
#include "brx.h"
#include "paginacao.h"

enum {DEST_FUNCAO=0xff00,DEST_OVER=0xffc0,DEST_ZERO,DEST_TEXTO,DEST_PILHA,DEST_IMPRIMIR,DEST_LITERAL,
      DEST_BASE_TEXTO,DEST_ADDR_ERRO_TEXTO,DEST_MSG_OVER,DEST_MSG_ZERO,DEST_MSG_TEXTO,DEST_MSG_PILHA,
      DEST_INDICE,DEST_MSG_INDICE,DEST_REGISTRO,DEST_MSG_REGISTRO,DEST_REAL_ERRO,DEST_MSG_REAL,DEST_REAL_INT,DEST_REAL_CALC,DEST_REAL_TEXTO,DEST_REAL_RAIZ,DEST_REAL_POT,DEST_REAL_ARRED,DEST_MISTO,DEST_REAL_LER,DEST_SEM_RETORNO,DEST_MSG_SEM_RETORNO,DEST_REF,DEST_MSG_REF,DEST_GLOBAL,DEST_MSG_GLOBAL,DEST_REFINADO,DEST_MSG_REFINADO,DEST_SEM_REFINADO,DEST_MSG_SEM_REFINADO,DEST_TEXTO_OP,DEST_CADEIA,DEST_MSG_CADEIA,DEST_CONVERTER,DEST_MSG_CONVERTER,DEST_UNICODE,DEST_RESOLVER,DEST_ALOCAR,DEST_UNICODE_ERRO,DEST_MSG_UNICODE,DEST_SERVICO,DEST_MSG_SERVICO,DEST_FS,DEST_FS_ERRO,DEST_MSG_FS,DEST_IPC,DEST_UTF8_CONTAR,DEST_ARGS,DEST_ARGS_ERRO,DEST_MSG_ARGS,DEST_JSON,DEST_JSON_ERRO,DEST_MSG_JSON,DEST_JSON_TIPO,DEST_MSG_JSON_TIPO,DEST_FIM};
_Static_assert(DEST_FIM<=0xffff, "Destinos especiais cabem na relocalização");
#define MAX_PATCH 4096
typedef struct {uint16_t pos,alvo;bool absoluto;} patch;
typedef struct {
    uint8_t bytes[BRX_COD_MAX_P];unsigned n,cap,patches;
    uint16_t offsets[P_COD_MAX],fila[P_COD_MAX],especiais[DEST_FIM-DEST_OVER];
    int16_t alturas[P_COD_MAX];
    uint8_t donos[P_COD_MAX];
    uint16_t funcoes[P_FUNCOES+1],entradas[P_FUNCOES+1],picos[P_FUNCOES+1],retornos[P_FUNCOES+1];
    uint32_t globais[P_GLOBAIS_MAX];
    patch rel[MAX_PATCH];
    bool falhou,usa_real,usa_indice,usa_registro,usa_ref,usa_global,usa_refinado,usa_texto_op,usa_cadeia,usa_conversao,usa_unicode,usa_servico,usa_aleatorio,usa_fs,usa_ipc,usa_args,usa_json;
} gerador;
static gerador g;
extern const uint8_t p_modelo_inteiro_inicio[],p_modelo_inteiro_fim[];
extern const uint8_t p_modelo_texto_inicio[],p_modelo_texto_fim[];
extern const uint8_t p_modelo_texto_op_inicio[],p_modelo_texto_op_fim[],p_modelo_texto_resolver[],p_modelo_texto_alocar[];
extern const uint8_t p_modelo_unicode_inicio[],p_modelo_unicode_fim[],p_modelo_fs_inicio[],p_modelo_fs_fim[],p_modelo_ipc_inicio[],p_modelo_ipc_fim[],p_modelo_unicode_contar[],p_modelo_args_inicio[],p_modelo_args_fim[],p_modelo_json_inicio[],p_modelo_json_fim[];
extern const uint8_t p_modelo_real_inicio[],p_modelo_real_fim[];
extern const uint8_t modelo_real_de_inteiro[],modelo_real_calcular[],modelo_real_texto[];
extern const uint8_t modelo_real_raiz[],modelo_real_potencia[],modelo_real_arredondar[],modelo_alu_comparar_misto[],modelo_real_ler[];

static bool erro_em(p_erro_nativo *e,const p_instrucao *i,const char *s){
    if(e){e->mensagem=s;e->linha=i?i->linha:0;e->coluna=i?i->coluna:0;}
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
        case P_JSON_VALIDAR:case P_JSON_CONTAR:g.usa_json=g.usa_unicode=g.usa_texto_op=true;*pop=*push=1;return i->arg==0;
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
/* Cada domínio tem sua entrada e pilha de operandos próprias; chamadas
 * são a única maneira de cruzar domínios. Alvos de laço não repetem o prólogo. */
static bool validar(const p_codigo *p,p_erro_nativo *e){
    if(!p||!p->tamanho||p->tamanho>P_COD_MAX||p->entrada>=p->tamanho||p->total_funcoes>P_FUNCOES||
       p->total_globais>P_GLOBAIS_MAX||p->total_refinamentos>P_REFINAMENTOS||p->total_testes||p->total_modelos||p->total_unidades>1||
       p->texto_usado>P_TEXTOS||p->debug_incompleto||p->total_debug_vars>P_DEBUG_VARS_MAX)
        return erro_em(e,0,"P nativo: recorte não suporta globais, testes ou módulos");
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
        if(!efeito(p,i,&a,&b))return erro_em(e,i,"P nativo: instrução fora do recorte x86");
        if((i->op==P_SALTO||i->op==P_SALTO_FALSO||i->op==P_SALTO_VERDADE)&&
           (i->arg<0||(unsigned)i->arg>=p->tamanho||g.donos[i->arg]!=g.donos[pc]))
            return erro_em(e,i,"P nativo: salto fora do domínio de função");
        g.alturas[pc]=-1;
    }
    if((g.usa_ipc&&alocado>4072)||(g.usa_texto_op&&alocado>4080)||(g.usa_aleatorio&&alocado>4092))return erro_em(e,0,"P nativo: globais e estado de runtime excedem página");
    for(unsigned d=0;d<=total;d++){
        unsigned ini=0,fim=1;g.fila[0]=g.entradas[d];g.alturas[g.entradas[d]]=0;bool saiu=false;
        while(ini<fim){
            unsigned pc=g.fila[ini++];const p_instrucao *i=&p->instrucoes[pc];
            int a,b;(void)efeito(p,i,&a,&b);int h=g.alturas[pc];
            if(h<a||h-a+b>P_PILHA)return erro_em(e,i,"P nativo: pilha fora do limite");
            h=h-a+b;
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
static void byte(uint8_t x){if(g.n>=g.cap){g.falhou=true;return;}g.bytes[g.n++]=x;}
static void u32(uint32_t x){for(unsigned j=0;j<4;j++)byte((uint8_t)(x>>(8*j)));}
static void bloco(const uint8_t *p,unsigned n){for(unsigned j=0;j<n&&!g.falhou;j++)byte(p[j]);}
#define B(...) bloco((const uint8_t[]){__VA_ARGS__},sizeof((const uint8_t[]){__VA_ARGS__}))
static void ajustar(unsigned pos,unsigned alvo){
    if(pos+4>g.n){g.falhou=true;return;}
    uint32_t v=(uint32_t)alvo-(uint32_t)(pos+4);
    for(unsigned j=0;j<4;j++)g.bytes[pos+j]=(uint8_t)(v>>(8*j));
}
static unsigned curto(uint8_t cond){B(0x0f,cond);unsigned pos=g.n;u32(0);return pos;}
static unsigned pular(void){byte(0xe9);unsigned pos=g.n;u32(0);return pos;}
static void reg(unsigned loc,unsigned alvo,bool absoluto){
    if(g.patches>=MAX_PATCH||loc+4>g.n){g.falhou=true;return;}
    g.rel[g.patches++]=(patch){(uint16_t)loc,(uint16_t)alvo,absoluto};
}
static void jcc(uint8_t op,unsigned alvo){reg(curto(op),alvo,false);}
static void call(unsigned alvo){byte(0xe8);unsigned pos=g.n;u32(0);reg(pos,alvo,false);}
static void mov_abs(uint8_t op,unsigned alvo){byte(op);unsigned pos=g.n;u32(0);reg(pos,alvo,true);}
static void binario(void){B(0x5b,0x58);}
static void empilhar_eax(void){byte(0x50);}
static void comparar(uint8_t cond){binario();B(0x39,0xd8,0x0f,cond,0xc0,0x0f,0xb6,0xc0);empilhar_eax();}
static void erro_stub(unsigned msg,unsigned len){
    byte(0xb8);u32(1);mov_abs(0xbb,msg);byte(0xb9);u32(len);B(0xcd,0x80,0x31,0xc0,0xbb);u32(1);B(0xcd,0x80,0x0f,0x0b);
}
/* ABI interna: argumentos empilhados da esquerda para a direita, EAX
 * retorno, EBP preservado. Proteger limite antes de escrever o frame. */
static void prologo(const p_codigo *p,unsigned d){
    unsigned n=d==p->total_funcoes?0:p->funcoes[d].argumentos_celulas;
    g.funcoes[d]=(uint16_t)g.n;
    B(0x81,0xfc);u32(USUARIO_PILHA+4+4*P_CELULAS+4*g.picos[d]+(g.usa_json?640:g.usa_args?384:g.usa_ipc?320:g.usa_fs?256:g.usa_unicode||(g.usa_real&&g.usa_texto_op)?192:g.usa_real||g.usa_cadeia?128:g.usa_texto_op?96:32));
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
    byte(0x58);B(0x83,0xec,4,0x89,0xe6,0x56);
    mov_abs(0xb9,DEST_UTF8_CONTAR);byte(0x51);mov_abs(0xb9,DEST_RESOLVER);byte(0x51);
    byte(0x68);u32(p->texto_usado);mov_abs(0xb9,DEST_BASE_TEXTO);
    B(0x51,0x50,0x6a,(uint8_t)(i->op==P_JSON_CONTAR));call(DEST_JSON);B(0x83,0xc4,28);
    B(0x83,0xf8,0xfe);jcc(0x84,DEST_JSON_TIPO);B(0x85,0xc0);jcc(0x88,DEST_JSON_ERRO);
}
static void instrucao(const p_codigo *p,const p_instrucao *i,unsigned d){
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
        case P_SOMAR:binario();B(0x01,0xd8);jcc(0x80,DEST_OVER);empilhar_eax();return;
        case P_SUBTRAIR:binario();B(0x29,0xd8);jcc(0x80,DEST_OVER);empilhar_eax();return;
        case P_MULTIPLICAR:binario();B(0x0f,0xaf,0xc3);jcc(0x80,DEST_OVER);empilhar_eax();return;
        case P_DIVIDIR:{
            binario();B(0x85,0xdb);jcc(0x84,DEST_ZERO);byte(0x3d);u32(0x80000000u);
            unsigned sair=curto(0x85);B(0x83,0xfb,0xff);jcc(0x84,DEST_OVER);
            ajustar(sair,g.n);B(0x99,0xf7,0xfb);empilhar_eax();return;
        }
        case P_RESTO:{
            binario();B(0x85,0xdb);jcc(0x84,DEST_ZERO);B(0x83,0xfb,0xff);
            unsigned normal=curto(0x85);B(0x31,0xc0);unsigned fim=pular();
            ajustar(normal,g.n);B(0x99,0xf7,0xfb,0x89,0xd0);ajustar(fim,g.n);empilhar_eax();return;
        }
        case P_NEGAR:B(0x58,0xf7,0xd8);jcc(0x80,u?DEST_REAL_ERRO:DEST_OVER);empilhar_eax();return;
        case P_ABSOLUTO:{
            B(0x58,0x85,0xc0);unsigned pos=curto(0x89);B(0xf7,0xd8);jcc(0x80,DEST_OVER);ajustar(pos,g.n);empilhar_eax();return;
        }
        case P_NAO:case P_BOOL:B(0x58,0x85,0xc0,0x0f,(i->op==P_NAO?0x94:0x95),0xc0,0x0f,0xb6,0xc0,0x50);return;
        case P_IGUAL:comparar(0x94);return;case P_DIFERENTE:comparar(0x95);return;
        case P_MENOR:comparar(0x9c);return;case P_MAIOR:comparar(0x9f);return;
        case P_MENOR_IGUAL:comparar(0x9e);return;case P_MAIOR_IGUAL:comparar(0x9d);return;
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
        case P_JSON_VALIDAR:case P_JSON_CONTAR:json_nativo(p,i);return;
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
    static const char json[]="P nativo JSON001: documento inválido\n";
    static const char json_tipo[]="P nativo JSON003: tipo de recipiente incompatível\n";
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
    if(g.usa_json){marca(DEST_JSON_ERRO);erro_stub(DEST_MSG_JSON,sizeof json-1);marca(DEST_JSON_TIPO);erro_stub(DEST_MSG_JSON_TIPO,sizeof json_tipo-1);}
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
        if(g.usa_unicode||g.usa_fs||g.usa_ipc||g.usa_args){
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
    marca(DEST_BASE_TEXTO);bloco((const uint8_t*)p->textos,p->texto_usado);
    marca(DEST_MSG_OVER);bloco((const uint8_t*)over,sizeof over-1);
    marca(DEST_MSG_ZERO);bloco((const uint8_t*)zero,sizeof zero-1);
    marca(DEST_MSG_TEXTO);bloco((const uint8_t*)texto,sizeof texto-1);
    marca(DEST_MSG_PILHA);bloco((const uint8_t*)pilha,sizeof pilha-1);
    if(g.usa_json){marca(DEST_MSG_JSON);bloco((const uint8_t*)json,sizeof json-1);marca(DEST_MSG_JSON_TIPO);bloco((const uint8_t*)json_tipo,sizeof json_tipo-1);}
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
        if(a->absoluto){uint32_t v=USUARIO_IMAGEM+alvo;for(unsigned k=0;k<4;k++)g.bytes[a->pos+k]=(uint8_t)(v>>(8*k));}
        else ajustar(a->pos,alvo);
    }
    if(g.falhou)return erro_em(e,0,"P nativo: relocalização fora da imagem");
    memcpy(saida,g.bytes,g.n);*tamanho=g.n;return true;
}
