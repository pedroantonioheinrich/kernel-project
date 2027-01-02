#include "brx.h"
#include "executavel.h"
#include "disco.h"
#include "brsh.h"
#define BRX_MARCA 0x31585242u // BRX1 em little endian.
typedef struct {uint32_t marca,versao,abi,tamanho,entrada,hash;} cabecalho_brx;
_Static_assert(sizeof(cabecalho_brx)==BRX_CABECALHO,"Formato BRX inválido");
static const char *erro="";
static bool falhar(const char *e){erro=e;return false;}
const char *brx_erro(void){return erro;}
static uint32_t hash(const uint8_t *p,size_t n){uint32_t h=2166136261u;while(n--){h^=*p++;h*=16777619u;}return h;}
bool brx_extensao(const char *p){size_t n=comprimento(p);return n>4&&iguais_sem_caixa(p+n-4,".brx");}
bool app_extensao(const char *p){return brx_extensao(p)||executavel_tipo(p)!=0;}
bool brx_nome(const char *s){
    unsigned n=0;
    while(*s){char c=*s++;if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-')||++n>=BRX_NOME_MAX)return false;}
    return n!=0;
}
static void juntar(char *dest,const char *a,const char *b,const char *c){
    copiar_texto(dest,a,CAMINHO_MAX);size_t n=comprimento(dest);copiar_texto(dest+n,b,CAMINHO_MAX-n);n=comprimento(dest);copiar_texto(dest+n,c,CAMINHO_MAX-n);
}
bool brx_identidade(const char *p,char *nome){
    const char *prefixo=BRX_PASTA "/";while(*prefixo&&*p==*prefixo){p++;prefixo++;}
    if(*prefixo||!brx_extensao(p))return false;
    size_t n=comprimento(p)-4;if(n>=BRX_NOME_MAX)return false;
    memcpy(nome,p,n);nome[n]=0;return brx_nome(nome)&&!strcmp(p+n,".brx");
}
bool app_identidade(const char *p,char *nome){
    const char *prefixo=BRX_PASTA "/";while(*prefixo&&*p==*prefixo){p++;prefixo++;}
    if(*prefixo||!app_extensao(p))return false;
    size_t n=comprimento(p)-4;if(n>=BRX_NOME_MAX)return false;
    memcpy(nome,p,n);nome[n]=0;
    return brx_nome(nome)&&(!strcmp(p+n,".brx")||!strcmp(p+n,".elf")||!strcmp(p+n,".exe"));
}
bool brx_validar_versao(const void *pacote,size_t tamanho,const uint8_t **codigo,uint32_t *n,uint32_t *entrada,unsigned *versao){
    if(!pacote||tamanho<BRX_CABECALHO||tamanho>=ARQ_BYTES)return falhar("Tamanho BRX inválido");
    cabecalho_brx h;memcpy(&h,pacote,sizeof h);
    if(h.marca!=BRX_MARCA||(h.versao!=1&&h.versao!=2)||h.abi!=1)return falhar("Formato ou ABI BRX incompatível");
    if(!h.tamanho||h.tamanho>(h.versao==1?BRX_COD_MAX:BRX_COD_MAX_P)||h.tamanho!=tamanho-sizeof h||h.entrada>=h.tamanho)return falhar("Código ou entrada BRX inválidos");
    const uint8_t *p=(const uint8_t*)pacote+sizeof h;
    if(hash(p,h.tamanho)!=h.hash)return falhar("Checksum BRX inválido");
    if(codigo)*codigo=p;
    if(n)*n=h.tamanho;
    if(entrada)*entrada=h.entrada;
    if(versao)*versao=h.versao;
    return true;
}
bool brx_validar(const void *pacote,size_t tamanho,const uint8_t **codigo,uint32_t *n,uint32_t *entrada){
    return brx_validar_versao(pacote,tamanho,codigo,n,entrada,0);
}
static bool instalar_pacote(const char *nome,const void *p,size_t n,unsigned tipo){
    if(!brx_nome(nome))return falhar("Nome de aplicativo inválido");
    if(tipo){if(!executavel_preparar(tipo,p,n))return falhar(executavel_erro());}
    else if(!brx_validar(p,n,0,0,0))return false;
    char caminho[CAMINHO_MAX];juntar(caminho,BRX_PASTA "/",nome,tipo==EXEC_ELF?".elf":tipo==EXEC_PE?".exe":".brx");
    if(arquivos_obter(caminho))return falhar("Aplicativo já instalado; remova antes de substituir");
    if(!arquivos_diretorio(BRX_PASTA)&&!arquivos_criar_pasta(BRX_PASTA))return falhar(arquivos_erro());
    if(!arquivos_gravar(caminho,p,n))return falhar(arquivos_erro());
    brsh_escrever("Aplicativo instalado: ");brsh_linha(caminho);return true;
}
bool brx_instalar_externo(const char *nome,const void *pacote,size_t tamanho,unsigned tipo){
    if(tipo>EXEC_PE||!pacote||tamanho>arquivos_limite_bytes())return falhar("Pacote externo inválido ou maior que o volume BRFS");
    return instalar_pacote(nome,pacote,tamanho,tipo);
}
bool brx_instalar(const char *nome,const void *codigo,size_t tamanho){
    if(!codigo||!tamanho||tamanho>BRX_COD_MAX||tamanho>=ARQ_BYTES-BRX_CABECALHO)return falhar("Executável maior que o limite BRFS");
    uint8_t pacote[BRX_CABECALHO+BRX_COD_MAX];cabecalho_brx h={BRX_MARCA,1,1,(uint32_t)tamanho,0,hash(codigo,tamanho)};
    memcpy(pacote,&h,sizeof h);memcpy(pacote+sizeof h,codigo,tamanho);
    return instalar_pacote(nome,pacote,sizeof h+tamanho,0);
}
bool brx_publicar_compilado(const char *nome,const void *codigo,size_t tamanho,bool substituir){
    if(!brx_nome(nome)||!codigo||!tamanho||tamanho>BRX_COD_MAX_P||
       tamanho>=ARQ_BYTES-BRX_CABECALHO||sizeof(cabecalho_brx)+tamanho>arquivos_limite_bytes())
        return falhar("Nome, imagem P nativa ou limite do volume BRFS inválido");
    char caminho[CAMINHO_MAX];juntar(caminho,BRX_PASTA "/",nome,".brx");
    const entrada_arquivo *antigo=arquivos_obter(caminho);
    if(antigo&&(!substituir||antigo->tipo!=1||!brx_validar(antigo->dados,antigo->tamanho,0,0,0)))
        return falhar(!substituir?"Aplicativo já instalado; remova antes de substituir":"Destino existente não é pacote BRX válido");
    static uint8_t pacote[BRX_CABECALHO+BRX_COD_MAX_P];
    cabecalho_brx h={BRX_MARCA,2,1,(uint32_t)tamanho,0,hash(codigo,tamanho)};
    memcpy(pacote,&h,sizeof h);memcpy(pacote+sizeof h,codigo,tamanho);
    if(!brx_validar(pacote,sizeof h+tamanho,0,0,0))return false;
    if(!antigo)return instalar_pacote(nome,pacote,sizeof h+tamanho,0);
    if(!arquivos_gravar(caminho,(const char*)pacote,sizeof h+tamanho))return falhar(arquivos_erro());
    brsh_escrever("Aplicativo recompilado: ");brsh_linha(caminho);return true;
}
bool brx_importar(void){
    uint8_t setor[512];static uint8_t pacote[ARQ_BYTES];char nome[BRX_NOME_MAX];
    if(!disco_ler_importacao(0,setor)||setor[0]!='B'||setor[1]!='R'||setor[2]!='I'||setor[3]!='M'||setor[4]!='1'||setor[5])return falhar("Mídia BRIM ausente ou inválida");
    unsigned tipo=setor[6];if(tipo>EXEC_PE||setor[7])return falhar("Tipo de mídia inválido");
    uint32_t n;memcpy(&n,setor+8,4);
    memcpy(nome,setor+12,sizeof nome);
    if(nome[BRX_NOME_MAX-1]||!brx_nome(nome)||n<BRX_CABECALHO||n>=ARQ_BYTES)return falhar("Cabeçalho da mídia inválido");
    for(uint32_t i=0;i<(n+511)/512;i++)if(!disco_ler_importacao(1+i,pacote+i*512))return falhar("Falha ao ler mídia");
    return instalar_pacote(nome,pacote,n,tipo);
}
