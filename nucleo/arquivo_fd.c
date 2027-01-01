#include "arquivo_fd.h"
#include "arquivos.h"
#include "paginacao.h"
#include "aplicativos.h"
// Snapshots privados. Escrita em lotes somente no fechamento explícito.
typedef struct {
    uint32_t id,modo,pos,tamanho,anterior_tam;
    bool existia;
    char caminho[CAMINHO_MAX];
    char dados[ARQ_BYTES],anterior[ARQ_BYTES];
} descritor_arquivo;
static descritor_arquivo arquivos_fd[NATIVOS_MAX][ARQUIVO_FD_MAX];
static uint32_t proximo_id=1000;
static descritor_arquivo *buscar(unsigned dono,uint32_t id){
    if(dono>=NATIVOS_MAX||!id)return 0;
    for(unsigned i=0;i<ARQUIVO_FD_MAX;i++)if(arquivos_fd[dono][i].id==id)return &arquivos_fd[dono][i];
    return 0;
}
static void limpar(descritor_arquivo *f){memset(f,0,sizeof *f);}
void arquivo_fd_resetar(unsigned dono){
    if(dono<NATIVOS_MAX)memset(arquivos_fd[dono],0,sizeof arquivos_fd[dono]);
}
int32_t arquivo_fd_abrir(unsigned dono,const char *caminho,unsigned modo){
    if(dono>=NATIVOS_MAX||!caminho||caminho[0]!='/'||comprimento(caminho)>=CAMINHO_MAX||modo<FD_LER||modo>FD_ATUALIZAR)return -22;
    unsigned i=0;while(i<ARQUIVO_FD_MAX&&arquivos_fd[dono][i].id)i++;
    if(i==ARQUIVO_FD_MAX)return -24;
    const entrada_arquivo *e=arquivos_obter(caminho);
    if(e&&e->tipo!=1)return -21;
    if(!e&&modo==FD_LER)return -2;
    if(proximo_id>0x7fffffffu)return -24;
    descritor_arquivo *f=&arquivos_fd[dono][i];limpar(f);
    f->id=proximo_id++;f->modo=modo;copiar_texto(f->caminho,caminho,sizeof f->caminho);
    if(e){
        f->existia=true;f->anterior_tam=e->tamanho;
        if(modo!=FD_LER)memcpy(f->anterior,e->dados,e->tamanho);
        if(modo!=FD_GRAVAR){memcpy(f->dados,e->dados,e->tamanho);f->tamanho=e->tamanho;}
    }
    if(modo==FD_ATUALIZAR)f->pos=f->tamanho;
    return (int32_t)f->id;
}
int32_t arquivo_fd_ler(unsigned dono,uint32_t id,void *buf,unsigned n){
    descritor_arquivo *f=buscar(dono,id);if(!f||f->modo!=FD_LER)return -9;
    if(!buf||!n||n>ARQUIVO_FD_BLOCO)return -22;
    if(n>f->tamanho-f->pos)n=f->tamanho-f->pos;
    memcpy(buf,f->dados+f->pos,n);f->pos+=n;return (int32_t)n;
}
int32_t arquivo_fd_gravar(unsigned dono,uint32_t id,const void *buf,unsigned n){
    descritor_arquivo *f=buscar(dono,id);if(!f||f->modo==FD_LER)return -9;
    if(!buf||!n||n>ARQUIVO_FD_BLOCO)return -22;
    unsigned limite=arquivos_limite_bytes();
    if(f->pos>limite||n>limite-f->pos)return -28;
    memcpy(f->dados+f->pos,buf,n);f->pos+=n;
    if(f->pos>f->tamanho)f->tamanho=f->pos;
    return (int32_t)n;
}
int32_t arquivo_fd_buscar(unsigned dono,uint32_t id,int32_t desloc,unsigned origem){
    descritor_arquivo *f=buscar(dono,id);if(!f)return -9;
    if(origem>2)return -22;
    int64_t p=(int64_t)(origem==0?0:origem==1?f->pos:f->tamanho)+desloc;
    if(p<0||p>f->tamanho)return -22;
    f->pos=(uint32_t)p;return (int32_t)p;
}
int32_t arquivo_fd_tamanho(unsigned dono,uint32_t id){
    descritor_arquivo *f=buscar(dono,id);return f?(int32_t)f->tamanho:-9;
}
static bool original_igual(const descritor_arquivo *f){
    const entrada_arquivo *e=arquivos_obter(f->caminho);
    if(!f->existia)return e==0;
    if(!e||e->tipo!=1||e->tamanho!=f->anterior_tam)return false;
    for(unsigned i=0;i<e->tamanho;i++)if(e->dados[i]!=f->anterior[i])return false;
    return true;
}
int32_t arquivo_fd_fechar(unsigned dono,uint32_t id,const char *base,const char *pasta){
    descritor_arquivo *f=buscar(dono,id);if(!f)return -9;
    if(f->modo==FD_LER){limpar(f);return 0;}
    // A comparação byte a byte evita perder alterações concorrentes, inclusive
    // de APIs antigas, editor ou outro processo com o mesmo nome de aplicativo.
    if(!original_igual(f))return -116;
    if(!base||!pasta||!*base||!*pasta||!arquivos_filho(pasta,f->caminho))return -13;
    if(f->tamanho>arquivos_limite_bytes())return -28;
    if(!editor_pode_mover(0,f->caminho))return -16;
    if(!arquivos_diretorio(base)&&!arquivos_criar_pasta(base))return -5;
    if(!arquivos_diretorio(pasta)&&!arquivos_criar_pasta(pasta))return -5;
    if(!arquivos_gravar(f->caminho,f->dados,f->tamanho))return -5;
    editor_atualizar_mudanca(0,f->caminho);limpar(f);return 0;
}
int32_t arquivo_fd_abortar(unsigned dono,uint32_t id){
    descritor_arquivo *f=buscar(dono,id);if(!f)return -9;limpar(f);return 0;
}
