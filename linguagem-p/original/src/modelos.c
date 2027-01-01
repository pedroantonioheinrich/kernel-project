/* Verificação formal finita na cópia Furya da LinguagemP.
 * Explora o grafo explícito completo alcançável; BFS gera caminho mínimo
 * para a primeira violação de uma propriedade de segurança. */
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lexico.h"
#include "tradutores.h"
#include "semantico.h"
#include "gerador.h"
#include "modelos.h"

extern Token token_atual;
#define MODELOS_MAX 8
#define ESTADOS_MAX 64
#define TRANSICOES_MAX 256
typedef struct {unsigned origem,destino;bool habilitada;} transicao;
typedef struct {
    char nome[64],estados[ESTADOS_MAX][64];
    unsigned n,nt,alcancaveis;
    int inicial;
    uint64_t permitidos;
    bool tem_invariante,verificado;
    transicao t[TRANSICOES_MAX];
} modelo;
static modelo modelos[MODELOS_MAX];
static unsigned total;

void modelos_resetar(void){total=0;memset(modelos,0,sizeof modelos);}
static void erro_modelo(const char *msg){
    semantico_erro(token_atual.linha,token_atual.coluna,"MODV002","%s",msg);
    exit(1);
}
static void avancar(void){do{proximo();}while(token_atual.tipo==TOKEN_NOVA_LINHA);}
static void exigir_modelo(TipoToken t,const char *msg){if(token_atual.tipo!=t)erro_modelo(msg);avancar();}
static void nome_ler_modelo(char nome[64]){
    if(token_atual.tipo!=TOKEN_IDENTIFICADOR||strlen(token_atual.lexema)>=64)
        erro_modelo("esperado identificador de modelo/estado com ate 63 bytes");
    strcpy(nome,token_atual.lexema);avancar();
}
static int buscar_modelo(const char *nome){
    for(unsigned i=0;i<total;i++)if(!strcmp(modelos[i].nome,nome))return (int)i;
    return -1;
}
static int buscar_estado(const modelo *m,const char *nome){
    for(unsigned i=0;i<m->n;i++)if(!strcmp(m->estados[i],nome))return (int)i;
    return -1;
}
static unsigned estado_ler(modelo *m){
    char nome[64];nome_ler_modelo(nome);int i=buscar_estado(m,nome);
    if(i<0){char msg[128];snprintf(msg,sizeof msg,"estado '%s' nao declarado no modelo",nome);erro_modelo(msg);}
    return (unsigned)i;
}
static uint64_t todos(const modelo *m){return m->n==64?UINT64_MAX:(UINT64_C(1)<<m->n)-1;}
static uint64_t condicao_ou(modelo *m,unsigned profundidade);
static uint64_t condicao_atom(modelo *m,unsigned profundidade){
    if(profundidade>32)erro_modelo("condicao excede 32 niveis de parenteses ou negacao");
    if(token_atual.tipo==TOKEN_NAO_LOGICO){avancar();return todos(m)^condicao_atom(m,profundidade+1);}
    if(token_atual.tipo==TOKEN_ABRE_PARENTESES){
        avancar();uint64_t r=condicao_ou(m,profundidade+1);
        exigir_modelo(TOKEN_FECHA_PARENTESES,"esperado ')' na condicao do modelo");return r;
    }
    if(token_atual.tipo==TOKEN_VERDADEIRO){avancar();return todos(m);}
    if(token_atual.tipo==TOKEN_FALSO){avancar();return 0;}
    exigir_modelo(TOKEN_ESTADO,"condicao exige estado == nome, estado != nome ou valor logico");
    bool diferente=token_atual.tipo==TOKEN_DIFERENTE;
    if(!diferente&&token_atual.tipo!=TOKEN_IGUAL_IGUAL)erro_modelo("compare estado com == ou !=");
    avancar();uint64_t bit=UINT64_C(1)<<estado_ler(m);
    return diferente?todos(m)^bit:bit;
}
static bool operador_e(void){return token_atual.tipo==TOKEN_E_LOGICO||(token_atual.tipo==TOKEN_IDENTIFICADOR&&(!strcmp(token_atual.lexema,"e")||!strcmp(token_atual.lexema,"E")));}
static uint64_t condicao_e(modelo *m,unsigned p){uint64_t r=condicao_atom(m,p);while(operador_e()){avancar();r&=condicao_atom(m,p);}return r;}
static uint64_t condicao_ou(modelo *m,unsigned p){uint64_t r=condicao_e(m,p);while(token_atual.tipo==TOKEN_OU_LOGICO){avancar();r|=condicao_e(m,p);}return r;}
void modelo_definir(void){
    avancar();char nome[64];nome_ler_modelo(nome);
    if(total>=MODELOS_MAX||buscar_modelo(nome)>=0)erro_modelo("modelo duplicado ou limite de oito modelos");
    modelo *m=&modelos[total++];strcpy(m->nome,nome);m->inicial=-1;m->permitidos=UINT64_MAX;
    exigir_modelo(TOKEN_ABRE_CHAVE,"esperado '{' no modelo");
    bool fechou_estados=false;
    while(token_atual.tipo!=TOKEN_FECHA_CHAVE){
        if(token_atual.tipo==TOKEN_ESTADO){
            if(fechou_estados||m->n>=ESTADOS_MAX)erro_modelo("declare os estados primeiro, limite de 64");
            avancar();char nome_estado[64];nome_ler_modelo(nome_estado);
            if(buscar_estado(m,nome_estado)>=0)erro_modelo("estado duplicado");
            strcpy(m->estados[m->n++],nome_estado);
        }else{
            fechou_estados=true;
            if(token_atual.tipo==TOKEN_INICIO){
                if(m->inicial>=0)erro_modelo("estado inicial duplicado");
                avancar();m->inicial=(int)estado_ler(m);
            }else if(token_atual.tipo==TOKEN_TRANSICAO){
                if(m->nt>=TRANSICOES_MAX)erro_modelo("limite de 256 transicoes");
                avancar();unsigned origem=estado_ler(m);
                exigir_modelo(TOKEN_SETA,"esperado '->' na transicao");
                unsigned destino=estado_ler(m);bool habilitada=true;
                if(token_atual.tipo==TOKEN_QUANDO){avancar();habilitada=(condicao_ou(m,0)&(UINT64_C(1)<<origem))!=0;}
                m->t[m->nt++]=(transicao){origem,destino,habilitada};
            }else if(token_atual.tipo==TOKEN_INVARIANTE){
                avancar();m->permitidos&=condicao_ou(m,0);m->tem_invariante=true;
            }else erro_modelo("esperado estado, inicio, transicao, invariante ou '}'");
        }
        exigir_modelo(TOKEN_PONTO_VIRGULA,"esperado ';' apos declaracao do modelo");
    }
    avancar();
    if(!m->n||m->inicial<0)erro_modelo("modelo exige estados e um inicio");
}
static bool verificar_bfs(modelo *m,int linha,int coluna){
    unsigned fila[ESTADOS_MAX],prof[ESTADOS_MAX],ini=0,fim=0;int pai[ESTADOS_MAX];
    for(unsigned i=0;i<ESTADOS_MAX;i++){pai[i]=-2;prof[i]=0;}
    unsigned raiz=(unsigned)m->inicial;fila[fim++]=raiz;pai[raiz]=-1;
    while(ini<fim){
        unsigned e=fila[ini++];
        if(!(m->permitidos&(UINT64_C(1)<<e))){
            unsigned caminho[ESTADOS_MAX],n=0;
            for(int i=(int)e;i>=0;i=pai[i])caminho[n++]=(unsigned)i;
            fprintf(stderr,"MODELO [FALHOU]: %s | contraexemplo minimo: ",m->nome);
            for(unsigned i=n;i>0;i--)fprintf(stderr,"%s%s",m->estados[caminho[i-1]],i>1?" -> ":"\n");
            semantico_erro(linha,coluna,"MODV001","invariante de '%s' violada em '%s' apos %u transicao(oes)",m->nome,m->estados[e],prof[e]);
            return false;
        }
        for(unsigned i=0;i<m->nt;i++){
            transicao t=m->t[i];if(!t.habilitada||t.origem!=e||pai[t.destino]!=-2)continue;
            pai[t.destino]=(int)e;prof[t.destino]=prof[e]+1;fila[fim++]=t.destino;
        }
    }
    m->alcancaveis=fim;
    printf("MODELO [OK]: %s | %u/%u estados alcancaveis, invariantes validas\n",m->nome,fim,m->n);
    return true;
}
void modelo_verificar(void){
    int linha=token_atual.linha,coluna=token_atual.coluna;
    avancar();char nome[64];nome_ler_modelo(nome);
    exigir_modelo(TOKEN_PONTO_VIRGULA,"esperado ';' apos verificar");
    int i=buscar_modelo(nome);if(i<0)erro_modelo("modelo a verificar nao declarado");
    modelo *m=&modelos[i];if(!m->tem_invariante)erro_modelo("verificar exige pelo menos uma invariante");
    if(!m->verificado)m->verificado=verificar_bfs(m,linha,coluna);
}
int modelos_existem_verificados(void){for(unsigned i=0;i<total;i++)if(modelos[i].verificado)return 1;return 0;}
void modelos_emitir_relatorio(void){
    gerador_escrever("\nvoid lp_executar_modelos(void) {\n");
    for(unsigned i=0;i<total;i++)if(modelos[i].verificado){
        const modelo *m=&modelos[i];
        gerador_escrever_formatado("printf(\"MODELO [VERIFICADO NA COMPILACAO]: %s | %u/%u estados\\n\");\n",m->nome,m->alcancaveis,m->n);
    }
    gerador_escrever("}\n");
}
