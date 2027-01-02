#include "arquivos.h"
#include "disco.h"

#define TAM_SETOR 512u
#define V1_MAX 24u
#define V1_BYTES 2048u
#define MARCA1 0x31465342u
#define MARCA2 0x32465342u
#define MARCA3 0x33465342u
#define BANCO1(i) (1u+(i)*128u)
#define BANCO2(i) (257u+(i)*895u)
#define CAP2 ((895u-1u)*TAM_SETOR)
#define BANCO3(i) (2048u+(i)*8320u)
#define CAP3 ((8320u-1u)*TAM_SETOR)
typedef struct {uint32_t tipo,tamanho;char caminho[CAMINHO_MAX],dados[V1_BYTES];} entrada_v1;
#define SETORES1 ((sizeof(entrada_v1)*V1_MAX+TAM_SETOR-1)/TAM_SETOR)
typedef union {entrada_v1 entradas[V1_MAX];uint8_t bytes[SETORES1*TAM_SETOR];} tabela_v1;
typedef struct {uint32_t marca,geracao,hash;uint8_t reservado[500];} cabecalho1;
typedef struct {uint32_t marca,geracao,hash,bytes,quantidade;uint8_t reservado[492];} cabecalho2;
typedef struct {uint32_t tipo,tamanho;char caminho[CAMINHO_MAX];} registro2;
typedef struct {entrada_arquivo entradas[ARQ_MAX];} tabela;
_Static_assert(sizeof(entrada_v1)==2120,"Layout BRFS1 incompatível");
_Static_assert(sizeof(cabecalho1)==512&&sizeof(cabecalho2)==512,"Cabeçalho deve ocupar um setor");
_Static_assert(sizeof(registro2)==72,"Registro BRFS2 incompatível");
_Static_assert(ARQ_MAX*(sizeof(registro2)+ARQ_BYTES_V2-1)<CAP2,"Dados não cabem no banco BRFS2");
_Static_assert(ARQ_MAX*(sizeof(registro2)+ARQ_BYTES-1)<CAP3,"Dados não cabem em BRFS3");
_Static_assert(BANCO3(1)+8320<=BRFS3_SETORES,"Bancos excedem o disco BRFS3");
_Static_assert(BANCO2(1)+895<=2048,"Bancos excedem a imagem de 1 MiB");

static tabela dados,candidato,backup;
static tabela_v1 antigo;
static uint8_t serializado[CAP3];
static uint32_t geracao,banco;
static unsigned versao=2;
static bool persistente,bloqueado,cap3,regiao3_vazia;
static const char *erro="";
static bool falhar(const char *e){erro=e;return false;}
const char *arquivos_erro(void){return erro;}
bool arquivos_persistentes(void){return persistente&&!bloqueado;}
unsigned arquivos_versao(void){return versao;}
unsigned arquivos_entradas_limite(void){return versao==1?V1_MAX:ARQ_MAX;}
unsigned arquivos_limite_bytes(void){return versao==1?V1_BYTES-1:versao==2?ARQ_BYTES_V2-1:ARQ_BYTES-1;}
bool arquivos_pode_brfs3(void){return cap3&&regiao3_vazia&&versao==2&&persistente&&!bloqueado;}
unsigned arquivos_entradas_usadas(void){unsigned n=0;for(unsigned i=0;i<ARQ_MAX;i++)if(dados.entradas[i].tipo)n++;return n;}
uint32_t arquivos_bytes_usados(void){uint32_t n=0;for(unsigned i=0;i<ARQ_MAX;i++)if(dados.entradas[i].tipo==1)n+=dados.entradas[i].tamanho;return n;}

static uint32_t hash(const uint8_t *p,size_t n){uint32_t h=2166136261u;while(n--){h^=*p++;h*=16777619u;}return h;}
static bool cab_vazio(const void *p){const uint8_t *b=p;for(unsigned i=0;i<TAM_SETOR;i++)if(b[i])return false;return true;}
static int buscar(const tabela *t,const char *p){for(int i=0;i<ARQ_MAX;i++)if(t->entradas[i].tipo&&!strcmp(t->entradas[i].caminho,p))return i;return -1;}
static void pai_de(const char *c,char *pai){
    copiar_texto(pai,c,CAMINHO_MAX);size_t n=comprimento(pai);while(n>1&&pai[n-1]!='/')n--;
    if(n>1)pai[n-1]=0;else{pai[0]='/';pai[1]=0;}
}
bool caminho_resolver(const char *base,const char *texto,char *saida){
    char p[CAMINHO_MAX];copiar_texto(p,*texto=='/'?"/":base,sizeof p);
    size_t n=comprimento(p);const char *s=texto;
    while(*s){
        while(*s=='/')s++;
        if(!*s)break;
        const char *ini=s;while(*s&&*s!='/'){if((uint8_t)*s<33||*s=='\\'||*s==':')return false;s++;}
        size_t k=(size_t)(s-ini);
        if(k==1&&*ini=='.')continue;
        if(k==2&&ini[0]=='.'&&ini[1]=='.'){pai_de(p,p);n=comprimento(p);continue;}
        if(n+(n>1)+k>=sizeof p)return false;
        if(n>1)p[n++]='/';
        memcpy(p+n,ini,k);n+=k;p[n]=0;
    }
    copiar_texto(saida,p,CAMINHO_MAX);return true;
}
bool arquivos_subarvore(const char *pai,const char *filho){
    if(!strcmp(pai,"/"))return filho[0]=='/';
    while(*pai&&*filho==*pai){pai++;filho++;}
    return !*pai&&(!*filho||*filho=='/');
}
bool arquivos_filho(const char *pai,const char *filho){char p[CAMINHO_MAX];pai_de(filho,p);return !strcmp(pai,p);}
static bool validar(const tabela *t){
    for(int i=0;i<ARQ_MAX;i++){
        const entrada_arquivo *e=&t->entradas[i];if(!e->tipo)continue;
        if(e->tipo>2||e->tamanho>=ARQ_BYTES||(e->tipo==2&&e->tamanho)||e->caminho[0]!='/'||!e->caminho[1]||e->caminho[CAMINHO_MAX-1]||e->dados[e->tamanho])return false;
        char c[CAMINHO_MAX],pai[CAMINHO_MAX];if(!caminho_resolver("/",e->caminho,c)||strcmp(c,e->caminho)||buscar(t,c)!=i)return false;
        pai_de(c,pai);if(strcmp(pai,"/")){int j=buscar(t,pai);if(j<0||t->entradas[j].tipo!=2)return false;}
    }return true;
}
static bool carregar1(unsigned b,const cabecalho1 *h){
    if(h->marca!=MARCA1||!h->geracao)return false;
    for(unsigned i=0;i<SETORES1;i++)if(!disco_ler(BANCO1(b)+1+i,antigo.bytes+i*TAM_SETOR))return false;
    if(h->hash!=hash(antigo.bytes,sizeof antigo.bytes))return false;
    memset(&candidato,0,sizeof candidato);
    for(unsigned i=0;i<V1_MAX;i++){
        const entrada_v1 *a=&antigo.entradas[i];if(!a->tipo)continue;
        if(a->tipo>2||a->tamanho>=V1_BYTES||a->caminho[CAMINHO_MAX-1]||a->dados[a->tamanho])return false;
        entrada_arquivo *e=&candidato.entradas[i];e->tipo=a->tipo;e->tamanho=a->tamanho;
        memcpy(e->caminho,a->caminho,CAMINHO_MAX);memcpy(e->dados,a->dados,a->tamanho+1);
    }return validar(&candidato);
}
static bool carregar_compacto(unsigned b,const cabecalho2 *h,unsigned v){
    uint32_t base=v==3?BANCO3(b):BANCO2(b),cap=v==3?CAP3:CAP2,limite=v==3?ARQ_BYTES:ARQ_BYTES_V2;
    if(h->marca!=(v==3?MARCA3:MARCA2)||!h->geracao||h->bytes>cap||h->quantidade>ARQ_MAX)return false;
    for(unsigned i=0;i<(h->bytes+511)/512;i++)if(!disco_ler(base+1+i,serializado+i*TAM_SETOR))return false;
    if(h->hash!=hash(serializado,h->bytes))return false;
    memset(&candidato,0,sizeof candidato);size_t pos=0;
    for(unsigned i=0;i<h->quantidade;i++){
        registro2 r;if(h->bytes-pos<sizeof r)return false;
        memcpy(&r,serializado+pos,sizeof r);pos+=sizeof r;
        if(!r.tipo||r.tipo>2||r.tamanho>=limite||r.tamanho>h->bytes-pos||r.caminho[CAMINHO_MAX-1])return false;
        entrada_arquivo *e=&candidato.entradas[i];e->tipo=r.tipo;e->tamanho=r.tamanho;
        memcpy(e->caminho,r.caminho,CAMINHO_MAX);memcpy(e->dados,serializado+pos,r.tamanho);pos+=r.tamanho;
    }return pos==h->bytes&&validar(&candidato);
}
static uint32_t proxima_geracao(void){return geracao+1u?geracao+1u:1u;}
/* Diagnóstico técnico sem caminhos nem conteúdo de arquivo. O chamador
   mantém o bloqueio e restaura RAM; cabeçalho pode ter persistido após FLUSH. */
static bool falha_transacao(const char *fase){serial_linha(fase);return false;}

static bool salvar1(unsigned b,uint32_t g){
    memset(&antigo,0,sizeof antigo);
    for(unsigned i=0;i<ARQ_MAX;i++){
        const entrada_arquivo *e=&dados.entradas[i];if(!e->tipo)continue;
        if(i>=V1_MAX||e->tamanho>=V1_BYTES)return false;
        entrada_v1 *a=&antigo.entradas[i];a->tipo=e->tipo;a->tamanho=e->tamanho;
        memcpy(a->caminho,e->caminho,CAMINHO_MAX);memcpy(a->dados,e->dados,e->tamanho+1);
    }
    cabecalho1 h={0};h.marca=MARCA1;h.geracao=g;h.hash=hash(antigo.bytes,sizeof antigo.bytes);
    for(unsigned i=0;i<SETORES1;i++)if(!disco_gravar(BANCO1(b)+1+i,antigo.bytes+i*TAM_SETOR))return falha_transacao("BRFS TX: dados");
    if(!disco_sincronizar())return falha_transacao("BRFS TX: flush dados");
    if(!disco_gravar(BANCO1(b),&h))return falha_transacao("BRFS TX: publicar cabecalho");
    if(!disco_sincronizar())return falha_transacao("BRFS TX: flush cabecalho");
    cabecalho1 l;
    if(!disco_ler(BANCO1(b),&l))return falha_transacao("BRFS TX: reler cabecalho");
    if(l.marca!=h.marca||l.geracao!=g||l.hash!=h.hash)return falha_transacao("BRFS TX: cabecalho divergente");
    return carregar1(b,&l)?true:falha_transacao("BRFS TX: validar dados");
}
static bool salvar_compacto(unsigned b,uint32_t g,unsigned v){
    uint32_t base=v==3?BANCO3(b):BANCO2(b),cap=v==3?CAP3:CAP2,limite=v==3?ARQ_BYTES:ARQ_BYTES_V2;
    size_t pos=0;unsigned qtd=0;
    for(unsigned i=0;i<ARQ_MAX;i++){
        const entrada_arquivo *e=&dados.entradas[i];if(!e->tipo)continue;
        registro2 r={0};r.tipo=e->tipo;r.tamanho=e->tamanho;copiar_texto(r.caminho,e->caminho,sizeof r.caminho);
        if(e->tamanho>=limite||sizeof r+e->tamanho>cap-pos)return false;
        memcpy(serializado+pos,&r,sizeof r);pos+=sizeof r;
        memcpy(serializado+pos,e->dados,e->tamanho);pos+=e->tamanho;qtd++;
    }
    cabecalho2 h={0};h.marca=v==3?MARCA3:MARCA2;h.geracao=g;h.bytes=(uint32_t)pos;h.quantidade=qtd;h.hash=hash(serializado,pos);
    unsigned setores=(unsigned)(pos+511)/512;if(setores)memset(serializado+pos,0,setores*TAM_SETOR-pos);
    for(unsigned i=0;i<setores;i++)if(!disco_gravar(base+1+i,serializado+i*TAM_SETOR))return falha_transacao("BRFS TX: dados");
    if(!disco_sincronizar())return falha_transacao("BRFS TX: flush dados");
    if(!disco_gravar(base,&h))return falha_transacao("BRFS TX: publicar cabecalho");
    if(!disco_sincronizar())return falha_transacao("BRFS TX: flush cabecalho");
    cabecalho2 l;
    if(!disco_ler(base,&l))return falha_transacao("BRFS TX: reler cabecalho");
    if(l.marca!=h.marca||l.geracao!=g||l.hash!=h.hash||l.bytes!=h.bytes||l.quantidade!=qtd)return falha_transacao("BRFS TX: cabecalho divergente");
    return carregar_compacto(b,&l,v)?true:falha_transacao("BRFS TX: validar dados");
}
static bool salvar(void){
    if(bloqueado)return falhar("Disco protegido contra gravação");
    if(!persistente)return true;
    unsigned b=banco^1u;uint32_t g=proxima_geracao();
    if(!(versao==1?salvar1(b,g):salvar_compacto(b,g,versao))){bloqueado=true;return falhar("Falha ao gravar ou verificar; volume bloqueado");}
    banco=b;geracao=g;return true;
}
void arquivos_iniciar(void){
    uint8_t s[512];memset(&dados,0,sizeof dados);persistente=false;bloqueado=false;cap3=false;regiao3_vazia=false;geracao=0;banco=1;versao=2;
    if(!disco_ler(0,s)||s[0]!='B'||s[1]!='R'||s[2]!='F'||s[3]!='S'||s[4]!='1'||s[5]!=0){serial_linha("ARQUIVOS: sessão em RAM (disco dedicado ausente)");return;}
    persistente=true;cap3=disco_capacidade()>=BRFS3_SETORES;
    bool problema3=false;
    if(cap3){
        cabecalho2 h3[2]={{0},{0}};bool leu3[2],val3[2];
        for(unsigned i=0;i<2;i++){
            leu3[i]=disco_ler(BANCO3(i),&h3[i]);val3[i]=leu3[i]&&carregar_compacto(i,&h3[i],3);
            if(val3[i]&&(!geracao||(int32_t)(h3[i].geracao-geracao)>0)){dados=candidato;geracao=h3[i].geracao;banco=i;}
        }
        if(val3[0]||val3[1]){versao=3;serial_linha("ARQUIVOS: disco virtual montado (BRFS3)");return;}
        regiao3_vazia=leu3[0]&&leu3[1]&&cab_vazio(&h3[0])&&cab_vazio(&h3[1]);problema3=!regiao3_vazia;
        geracao=0;banco=1;
    }
    cabecalho2 h2[2]={{0},{0}};bool leu2[2],val2[2];
    for(unsigned i=0;i<2;i++){leu2[i]=disco_ler(BANCO2(i),&h2[i]);val2[i]=leu2[i]&&carregar_compacto(i,&h2[i],2);
        if(val2[i]&&(!geracao||(int32_t)(h2[i].geracao-geracao)>0)){dados=candidato;geracao=h2[i].geracao;banco=i;}}
    if(val2[0]||val2[1]){bloqueado=problema3;serial_linha(bloqueado?"ARQUIVOS: BRFS2 recuperado, BRFS3 inválido; somente leitura":"ARQUIVOS: disco virtual montado (BRFS2)");return;}
    bool novo_vazio=leu2[0]&&leu2[1]&&cab_vazio(&h2[0])&&cab_vazio(&h2[1]);
    cabecalho1 h1[2]={{0},{0}};bool leu1[2],val1[2];geracao=0;banco=1;
    for(unsigned i=0;i<2;i++){leu1[i]=disco_ler(BANCO1(i),&h1[i]);val1[i]=leu1[i]&&carregar1(i,&h1[i]);
        if(val1[i]&&(!geracao||(int32_t)(h1[i].geracao-geracao)>0)){dados=candidato;geracao=h1[i].geracao;banco=i;}}
    if(val1[0]||val1[1]){
        versao=1;bloqueado=!novo_vazio||problema3;
        serial_linha(bloqueado?"ARQUIVOS: BRFS1 recuperado, BRFS2 inválido; somente leitura":"ARQUIVOS: disco virtual montado (BRFS1; MIGRAR disponível)");
        return;
    }
    if(problema3||!novo_vazio||!leu1[0]||!leu1[1]||!cab_vazio(&h1[0])||!cab_vazio(&h1[1])){bloqueado=true;serial_linha("ARQUIVOS: volume inválido; sem gravações");return;}
    if(!salvar()){serial_linha("ARQUIVOS: disco sem gravação");return;}
    serial_linha("ARQUIVOS: disco virtual montado (BRFS2)");
}
bool arquivos_migrar(void){
    if(!persistente||bloqueado)return falhar("Volume sem gravação persistente");
    if(versao!=1)return falhar("Volume já está em BRFS2 ou superior");
    uint32_t antigo_b=banco,antigo_g=geracao;
    versao=2;banco=1;geracao=0;
    // Salva somente nos setores reservados ao BRFS2, mantendo os bancos do BRFS1.
    if(!salvar()){versao=1;banco=antigo_b;geracao=antigo_g;return false;}
    dados=candidato;serial_linha("ARQUIVOS: migração BRFS2 confirmada");return true;
}
bool arquivos_migrar3(void){
    if(!persistente||bloqueado)return falhar("Volume sem gravação persistente");
    if(versao!=2)return falhar("MIGRAR3 requer BRFS2");
    if(!cap3||!regiao3_vazia)return falhar("BRFS3 requer imagem ampliada e bancos novos vazios");
    uint32_t antigo_b=banco,antigo_g=geracao;
    versao=3;banco=1;geracao=0;
    if(!salvar()){versao=2;banco=antigo_b;geracao=antigo_g;return false;}
    dados=candidato;regiao3_vazia=false;serial_linha("ARQUIVOS: migração BRFS3 confirmada");return true;
}
bool arquivos_diretorio(const char *p){if(!strcmp(p,"/"))return true;int i=buscar(&dados,p);return i>=0&&dados.entradas[i].tipo==2;}
const entrada_arquivo *arquivos_obter(const char *p){int i=buscar(&dados,p);return i<0?0:&dados.entradas[i];}
const entrada_arquivo *arquivos_indice(unsigned i){return i<ARQ_MAX&&dados.entradas[i].tipo?&dados.entradas[i]:0;}
static bool destino_valido(const char *p){
    char c[CAMINHO_MAX],pai[CAMINHO_MAX];if(!caminho_resolver("/",p,c)||strcmp(c,p)||!strcmp(c,"/"))return falhar("Caminho inválido");
    pai_de(p,pai);if(!arquivos_diretorio(pai))return falhar("Pasta não existe");return true;
}
static bool gravar(const char *p,const char *s,size_t n,uint32_t tipo){
    erro="";if(n>arquivos_limite_bytes())return falhar("Arquivo excede o limite do volume; consulte VOLUME");
    if(!destino_valido(p))return false;
    int i=buscar(&dados,p);if(i>=0&&(dados.entradas[i].tipo!=tipo||tipo==2))return falhar("Nome já utilizado");
    unsigned limite=arquivos_entradas_limite();
    if(i<0)for(i=0;(unsigned)i<limite&&dados.entradas[i].tipo;i++);
    if((unsigned)i>=limite)return falhar("Volume cheio");
    // O buffer de rollback é estático para não ocupar a pilha das interrupções.
    entrada_arquivo *e=&dados.entradas[i];backup.entradas[i]=*e;
    memset(e,0,sizeof *e);e->tipo=tipo;e->tamanho=(uint32_t)n;copiar_texto(e->caminho,p,sizeof e->caminho);if(n)memcpy(e->dados,s,n);
    if(!salvar()){*e=backup.entradas[i];return false;}return true;
}
bool arquivos_criar_pasta(const char *p){return gravar(p,"",0,2);}
bool arquivos_gravar(const char *p,const char *s,size_t n){return gravar(p,s,n,1);}
bool arquivos_apagar(const char *p){
    int i=buscar(&dados,p);if(i<0)return falhar("Arquivo ou pasta não encontrado");
    for(unsigned j=0;j<ARQ_MAX;j++)if(dados.entradas[j].tipo&&arquivos_filho(p,dados.entradas[j].caminho))return falhar("Pasta não vazia");
    entrada_arquivo *e=&dados.entradas[i];backup.entradas[i]=*e;memset(e,0,sizeof *e);
    if(!salvar()){*e=backup.entradas[i];return false;}return true;
}
bool arquivos_copiar(const char *origem,const char *destino){
    const entrada_arquivo *e=arquivos_obter(origem);
    if(!e||e->tipo!=1)return falhar("Origem deve ser um arquivo");
    if(arquivos_obter(destino)||!strcmp(destino,"/"))return falhar("Destino já existe; cópia não sobrescreve");
    return arquivos_gravar(destino,e->dados,e->tamanho);
}
bool arquivos_copiar_pasta(const char *origem,const char *destino){
    const entrada_arquivo *e=arquivos_obter(origem);
    if(!e||e->tipo!=2||!strcmp(origem,"/"))return falhar("Origem deve ser uma pasta");
    if(!destino_valido(destino))return false;
    if(arquivos_obter(destino)||arquivos_subarvore(origem,destino))return falhar("Destino existente ou dentro da origem");
    unsigned qtd=0,limite=arquivos_entradas_limite();size_t a=comprimento(origem),b=comprimento(destino);
    for(unsigned i=0;i<ARQ_MAX;i++){
        const entrada_arquivo *r=&dados.entradas[i];if(!r->tipo||!arquivos_subarvore(origem,r->caminho))continue;
        if(b+comprimento(r->caminho+a)>=CAMINHO_MAX)return falhar("Novo caminho excede o limite");
        qtd++;
    }
    if(qtd>limite-arquivos_entradas_usadas())return falhar("Volume sem entradas suficientes");
    backup=dados;unsigned livre=0;
    for(unsigned i=0;i<ARQ_MAX;i++){
        const entrada_arquivo *r=&backup.entradas[i];if(!r->tipo||!arquivos_subarvore(origem,r->caminho))continue;
        while(livre<limite&&dados.entradas[livre].tipo)livre++;
        if(livre==limite){dados=backup;return falhar("Volume sem entradas suficientes");}
        entrada_arquivo *novo=&dados.entradas[livre++];*novo=*r;
        memset(novo->caminho,0,CAMINHO_MAX);memcpy(novo->caminho,destino,b);
        copiar_texto(novo->caminho+b,r->caminho+a,CAMINHO_MAX-b);
    }
    if(!validar(&dados)){dados=backup;return falhar("Copia produziria um volume inválido");}
    if(!salvar()){dados=backup;return false;}return true;
}
bool arquivos_mover(const char *origem,const char *destino){
    const entrada_arquivo *e=arquivos_obter(origem);if(!e)return falhar("Origem não encontrada");
    if(!destino_valido(destino))return false;
    if(arquivos_obter(destino))return falhar("Destino já existe; movimento não sobrescreve");
    if(arquivos_subarvore(origem,destino))return falhar("Não mova uma pasta para seu próprio interior");
    size_t a=comprimento(origem),b=comprimento(destino);
    for(unsigned i=0;i<ARQ_MAX;i++){
        const entrada_arquivo *r=&dados.entradas[i];if(!r->tipo||!arquivos_subarvore(origem,r->caminho))continue;
        if(b+comprimento(r->caminho+a)>=CAMINHO_MAX)return falhar("Novo caminho excede o limite");
    }
    backup=dados;
    for(unsigned i=0;i<ARQ_MAX;i++){
        entrada_arquivo *r=&dados.entradas[i];const entrada_arquivo *anterior=&backup.entradas[i];
        if(!r->tipo||!arquivos_subarvore(origem,anterior->caminho))continue;
        memset(r->caminho,0,CAMINHO_MAX);memcpy(r->caminho,destino,b);copiar_texto(r->caminho+b,anterior->caminho+a,CAMINHO_MAX-b);
    }
    if(!validar(&dados)){dados=backup;return falhar("Movimento produziria um volume inválido");}
    if(!salvar()){dados=backup;return false;}return true;
}
