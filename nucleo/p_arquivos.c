#include "p_interno.h"
#include "arquivos.h"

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
static bool montar(const char *fonte,const char *nome,char *pasta,char *arquivo){
    char canon[CAMINHO_MAX];
    if(!fonte||fonte[0]!='/'||!sufixo(fonte,".lp")||!nome||!nome_valido(nome))return false;
    if(!caminho_resolver("/",fonte,canon)||strcmp(canon,fonte)||arquivos_subarvore(BASE_P,canon))return false;
    unsigned raiz=(unsigned)comprimento(BASE_P),n=(unsigned)comprimento(canon),m=(unsigned)comprimento(nome);
    if(raiz+n+1+m>=CAMINHO_MAX)return false;
    copiar_texto(pasta,BASE_P,CAMINHO_MAX);copiar_texto(pasta+raiz,canon,CAMINHO_MAX-raiz);
    copiar_texto(arquivo,pasta,CAMINHO_MAX);arquivo[raiz+n]='/';
    copiar_texto(arquivo+raiz+n+1,nome,CAMINHO_MAX-raiz-n-1);
    return true;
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
    if(!criar_pastas(pasta)||!arquivos_gravar(arquivo,copia,n))return -5;
    return (int32_t)n;
}
int32_t p_fs_existe(const char *fonte,const char *nome){
    char pasta[CAMINHO_MAX],arquivo[CAMINHO_MAX];
    if(!montar(fonte,nome,pasta,arquivo))return -22;
    const entrada_arquivo *e=arquivos_obter(arquivo);
    return e&&e->tipo==1;
}
