#include "ipc.h"
#include "paginacao.h"
#include "programas.h"
#define IPC_CAIXAS_MAX (NATIVOS_MAX+PROG_MAX)

/* Caixas postais no supervisor. Somente o escalonador/INT 0x80 acessam.
   Nenhum ponteiro de usuário permanece guardado entre chamadas. */
typedef struct {
    uint32_t origem,tamanho;
    uint8_t dados[IPC_MENSAGEM_MAX];
} mensagem;
typedef struct {
    uint32_t pid;
    char nome[IPC_NOME_MAX+1];
    unsigned inicio,quantidade;
    mensagem fila[IPC_FILA_MAX];
} caixa;
static caixa caixas[IPC_CAIXAS_MAX];
void ipc_resetar(unsigned slot){if(slot<IPC_CAIXAS_MAX)memset(&caixas[slot],0,sizeof caixas[slot]);}
bool ipc_aberto(unsigned slot){return slot<IPC_CAIXAS_MAX&&caixas[slot].pid!=0;}
const char *ipc_nome(unsigned slot){return ipc_aberto(slot)?caixas[slot].nome:0;}
unsigned ipc_pendentes(unsigned slot){return ipc_aberto(slot)?caixas[slot].quantidade:0;}
static bool validar_nome(const char *nome,uint32_t n,char *normal){
    if(!nome||!n||n>IPC_NOME_MAX)return false;
    for(unsigned i=0;i<n;i++){
        char c=nome[i];
        if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'))return false;
        normal[i]=c;
    }
    normal[n]=0;return true;
}
int32_t ipc_localizar(const char *nome,uint32_t n){
    char normal[IPC_NOME_MAX+1];if(!validar_nome(nome,n,normal))return -22;
    for(unsigned i=0;i<IPC_CAIXAS_MAX;i++)if(ipc_aberto(i)&&!strcmp(caixas[i].nome,normal))return (int32_t)caixas[i].pid;
    return -2;
}
int32_t ipc_publicar(unsigned slot,uint32_t pid,const char *nome,uint32_t n){
    char normal[IPC_NOME_MAX+1];
    if(slot>=IPC_CAIXAS_MAX||!pid||pid>0x7fffffffu||!validar_nome(nome,n,normal))return -22;
    if(ipc_aberto(slot))return caixas[slot].pid==pid&&!strcmp(caixas[slot].nome,normal)?0:-16;
    for(unsigned i=0;i<IPC_CAIXAS_MAX;i++)if(ipc_aberto(i)){
        if(!strcmp(caixas[i].nome,normal))return -17;
        if(caixas[i].pid==pid)return -16;
    }
    caixa *c=&caixas[slot];ipc_resetar(slot);c->pid=pid;copiar_texto(c->nome,normal,sizeof c->nome);return 0;
}
int32_t ipc_enviar(unsigned slot,uint32_t destino,const void *dados,uint32_t n){
    if(!ipc_aberto(slot))return -13;
    if(!dados||!n||n>IPC_MENSAGEM_MAX)return -22;
    caixa *alvo=0;for(unsigned i=0;i<IPC_CAIXAS_MAX;i++)if(ipc_aberto(i)&&caixas[i].pid==destino){alvo=&caixas[i];break;}
    if(!alvo)return -2;
    if(alvo->quantidade>=IPC_FILA_MAX)return -11;
    mensagem *m=&alvo->fila[(alvo->inicio+alvo->quantidade)%IPC_FILA_MAX];
    m->origem=caixas[slot].pid;m->tamanho=n;memcpy(m->dados,dados,n);alvo->quantidade++;return (int32_t)n;
}
int32_t ipc_receber(unsigned slot,void *dados,uint32_t cap,uint32_t *origem){
    if(!ipc_aberto(slot))return -13;
    if(!dados||!cap||cap>IPC_MENSAGEM_MAX||!origem)return -22;
    caixa *c=&caixas[slot];if(!c->quantidade)return -11;
    mensagem *m=&c->fila[c->inicio];
    if(cap<m->tamanho)return -90; // Preserva a mensagem quando o buffer é pequeno.
    uint32_t n=m->tamanho;memcpy(dados,m->dados,n);*origem=m->origem;
    memset(m,0,sizeof *m);c->inicio=(c->inicio+1)%IPC_FILA_MAX;c->quantidade--;return (int32_t)n;
}
int32_t ipc_fechar(unsigned slot){if(!ipc_aberto(slot))return -13;ipc_resetar(slot);return 0;}
