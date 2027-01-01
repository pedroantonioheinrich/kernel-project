#include "tarefas.h"
#include "memoria.h"
extern void trocar_contexto(uint32_t **antiga,uint32_t *nova);
typedef struct {const char *nome;uint32_t *pilha;funcao_tarefa executar;uint32_t rodadas;bool ativa;} tarefa;
static tarefa lista[MAX_TAREFAS];static uint32_t quantidade,atual;
static void entrada_tarefa(void){
    lista[atual].executar();
    lista[atual].ativa=false;
    for(;;)ceder();
}
void tarefas_iniciar(void){memset(lista,0,sizeof lista);quantidade=1;atual=0;lista[0].nome="Núcleo interativo";lista[0].ativa=true;}
bool tarefa_criar(const char *nome,funcao_tarefa funcao){
    if(quantidade==MAX_TAREFAS||!funcao)return false;
    uint8_t *base=memoria_alocar(8192);if(!base)return false;
    uint32_t *p=(uint32_t*)(base+8192);
    *--p=(uint32_t)(uintptr_t)entrada_tarefa;
    *--p=0;*--p=0;*--p=0;*--p=0;
    lista[quantidade]=(tarefa){nome,p,funcao,0,true};quantidade++;return true;
}
void ceder(void){
    uint32_t antiga=atual,nova=atual;
    for(uint32_t i=0;i<quantidade;i++){nova=(nova+1)%quantidade;if(lista[nova].ativa)break;}
    if(nova==antiga)return;
    atual=nova;lista[nova].rodadas++;
    trocar_contexto(&lista[antiga].pilha,lista[nova].pilha);
}
uint32_t tarefas_quantidade(void){uint32_t n=0;for(uint32_t i=0;i<quantidade;i++)if(lista[i].ativa)n++;return n;}
const char *tarefa_nome(uint32_t i){return i<quantidade?lista[i].nome:"";}
uint32_t tarefa_rodadas(uint32_t i){return i<quantidade?lista[i].rodadas:0;}
