#include "p_interno.h"
#include "arquivos.h"
#include "aplicativos.h"

/* Identidade: caminho canônico completo do fonte principal, incluindo .lp.
 * Não usamos um hash sujeito a colisões. Dados têm nomes simples e nunca
 * podem criar fontes/executáveis. O shell administrativo ainda pode ver BRFS. */
#define BASE_P "/dados-p"
static bool letra_digito(char c){
    return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9');
}
static bool sufixo(const char *s,const char *ext){
    size_t n=comprimento(s),k=comprimento(ext);
    return n>=k&&iguais_sem_caixa(s+n-k,ext);
}
static bool nome_valido(const char *s){
    unsigned n=0;
    while(s[n]){
        char c=s[n];
        if(n>=31||!(letra_digito(c)||c=='_'||c=='-'||(c=='.'&&n&&s[n-1]!='.')))return false;
        n++;
    }
    return n&&s[n-1]!='.'&&!sufixo(s,".lp")&&!sufixo(s,".elf")&&!sufixo(s,".exe")&&!sufixo(s,".brx");
}
static bool montar_pasta(const char *fonte,char *pasta){
    char canon[CAMINHO_MAX];
    if(!fonte||fonte[0]!='/'||!sufixo(fonte,".lp"))return false;
    if(!caminho_resolver("/",fonte,canon)||strcmp(canon,fonte)||arquivos_subarvore(BASE_P,canon))return false;
    unsigned raiz=(unsigned)comprimento(BASE_P),n=(unsigned)comprimento(canon);if(raiz+n>=CAMINHO_MAX)return false;
    copiar_texto(pasta,BASE_P,CAMINHO_MAX);copiar_texto(pasta+raiz,canon,CAMINHO_MAX-raiz);return true;
}
static bool montar(const char *fonte,const char *nome,char *pasta,char *arquivo){
    if(!nome||!nome_valido(nome)||!montar_pasta(fonte,pasta))return false;
    unsigned n=(unsigned)comprimento(pasta),m=(unsigned)comprimento(nome);if(n+1+m>=CAMINHO_MAX)return false;
    copiar_texto(arquivo,pasta,CAMINHO_MAX);arquivo[n]='/';copiar_texto(arquivo+n+1,nome,CAMINHO_MAX-n-1);return true;
}
static bool criar_pastas(char *pasta){
    /* Cada criação é confirmada pelo BRFS. Nenhum arquivo antigo é apagado. */
    for(char *p=pasta+1;;p++){
        if(*p!='/'&&*p)continue;
        char c=*p;*p=0;
        bool ok=arquivos_diretorio(pasta)||arquivos_criar_pasta(pasta);
        *p=c;
        if(!ok)return false;
        if(!c)return true;
    }
}
int32_t p_fs_ler(const char *fonte,const char *nome,char *saida,unsigned cap){
    char pasta[CAMINHO_MAX],arquivo[CAMINHO_MAX];
    if(!saida||!cap||!montar(fonte,nome,pasta,arquivo))return -22;
    const entrada_arquivo *e=arquivos_obter(arquivo);
    if(!e||e->tipo!=1)return -2;
    if(e->tamanho>=cap||comprimento(e->dados)!=e->tamanho)return -28;
    memcpy(saida,e->dados,e->tamanho+1);
    return (int32_t)e->tamanho;
}
int32_t p_fs_escrever(const char *fonte,const char *nome,const char *dados,unsigned n){
    char pasta[CAMINHO_MAX],arquivo[CAMINHO_MAX];
    if(!dados||n>=P_CADEIA_BYTES||n>arquivos_limite_bytes()||comprimento(dados)!=n||!montar(fonte,nome,pasta,arquivo))return -22;
    /* Copiar porque alterações BRFS podem invalidar referências à tabela. */
    char copia[P_CADEIA_BYTES];memcpy(copia,dados,n+1);
    if(!editor_pode_mover(0,arquivo))return -16;
    if(!criar_pastas(pasta)||!arquivos_gravar(arquivo,copia,n))return -5;
    editor_atualizar_mudanca(0,arquivo);return (int32_t)n;
}
int32_t p_fs_existe(const char *fonte,const char *nome){
    char pasta[CAMINHO_MAX],arquivo[CAMINHO_MAX];
    if(!montar(fonte,nome,pasta,arquivo))return -22;
    const entrada_arquivo *e=arquivos_obter(arquivo);
    return e&&e->tipo==1;
}

/* Operações somente na pasta dos dados do fonte principal, sem subárvores. */
int32_t p_fs_listar(const char *fonte,char *saida,unsigned cap){
    char pasta[CAMINHO_MAX];if(!saida||!cap||!montar_pasta(fonte,pasta))return -22;
    saida[0]=0;if(!arquivos_diretorio(pasta))return arquivos_obter(pasta)?-22:0;
    unsigned n=0,prefixo=(unsigned)comprimento(pasta)+1;const entrada_arquivo *anterior=0;
    for(unsigned j=0;j<ARQ_MAX;j++){
        const entrada_arquivo *melhor=0;
        for(unsigned i=0;i<ARQ_MAX;i++){
            const entrada_arquivo *e=arquivos_indice(i);
            if(!e||e->tipo!=1||!arquivos_filho(pasta,e->caminho)||!nome_valido(e->caminho+prefixo))continue;
            if(anterior&&strcmp(e->caminho,anterior->caminho)<=0)continue;
            if(!melhor||strcmp(e->caminho,melhor->caminho)<0)melhor=e;
        }
        if(!melhor)break;
        const char *nome=melhor->caminho+prefixo;unsigned k=(unsigned)comprimento(nome);
        if(n>=cap||k+1>=cap-n){saida[0]=0;return -28;}
        memcpy(saida+n,nome,k);n+=k;saida[n++]='\n';saida[n]=0;anterior=melhor;
    }
    return (int32_t)n;
}
int32_t p_fs_remover(const char *fonte,const char *nome){
    char pasta[CAMINHO_MAX],arquivo[CAMINHO_MAX];if(!montar(fonte,nome,pasta,arquivo))return -22;
    const entrada_arquivo *e=arquivos_obter(arquivo);if(!e||e->tipo!=1)return -2;
    if(editor_arquivo_em_uso(arquivo))return -16;
    return arquivos_apagar(arquivo)?0:-5;
}
int32_t p_fs_renomear(const char *fonte,const char *origem,const char *destino){
    char pasta[CAMINHO_MAX],a[CAMINHO_MAX],b[CAMINHO_MAX];
    if(!montar(fonte,origem,pasta,a)||!montar(fonte,destino,pasta,b)||!strcmp(a,b))return -22;
    const entrada_arquivo *e=arquivos_obter(a);if(!e||e->tipo!=1)return -2;
    if(arquivos_obter(b))return -17;
    if(!editor_pode_mover(a,b))return -16;
    if(!arquivos_mover(a,b))return -5;
    editor_atualizar_mudanca(a,b);return 0;
}
/* Buffer de trabalho do núcleo, usado somente durante a operação síncrona
 * e limitado ao tamanho real do volume (nenhuma cópia parcial em disco). */
static char anexar_buf[ARQ_BYTES];
int32_t p_fs_anexar(const char *fonte,const char *nome,const char *dados,unsigned n){
    char pasta[CAMINHO_MAX],arquivo[CAMINHO_MAX];
    if(!dados||n>=P_CADEIA_BYTES||comprimento(dados)!=n||!montar(fonte,nome,pasta,arquivo))return -22;
    const entrada_arquivo *e=arquivos_obter(arquivo);unsigned anterior=0,limite=arquivos_limite_bytes();
    if(limite>=sizeof anexar_buf)limite=sizeof anexar_buf-1;
    if(e){
        if(e->tipo!=1||e->tamanho>limite||comprimento(e->dados)!=e->tamanho)return -28;
        anterior=e->tamanho;
    }
    if(n>limite-anterior)return -28;
    if(!editor_pode_mover(0,arquivo))return -16;
    if(e&&anterior)memcpy(anexar_buf,e->dados,anterior);
    if(n)memcpy(anexar_buf+anterior,dados,n);
    anexar_buf[anterior+n]=0;
    if(!criar_pastas(pasta)||!arquivos_gravar(arquivo,anexar_buf,anterior+n))return -5;
    editor_atualizar_mudanca(0,arquivo);return (int32_t)(anterior+n);
}
int32_t p_fs_tamanho(const char *fonte,const char *nome){
    char pasta[CAMINHO_MAX],arquivo[CAMINHO_MAX];
    if(!montar(fonte,nome,pasta,arquivo))return -22;
    const entrada_arquivo *e=arquivos_obter(arquivo);
    if(!e||e->tipo!=1)return -2;
    if(comprimento(e->dados)!=e->tamanho)return -22;
    return (int32_t)e->tamanho;
}
int32_t p_fs_ler_trecho(const char *fonte,const char *nome,unsigned off,unsigned max,char *saida,unsigned cap){
    char pasta[CAMINHO_MAX],arquivo[CAMINHO_MAX];
    if(!montar(fonte,nome,pasta,arquivo))return -22;
    const entrada_arquivo *e=arquivos_obter(arquivo);
    if(!e||e->tipo!=1)return -2;
    return p_fs_texto_trecho(e->dados,e->tamanho,off,max,saida,cap);
}
