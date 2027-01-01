#include "p_interno.h"
#include "brsh.h"

// Compilador de descida recursiva: pré-declara assinaturas e produz bytecode.
typedef enum {INTEIRO=P_TIPO_INTEIRO,TEXTO=P_TIPO_TEXTO,VAZIO=P_TIPO_VAZIO,REAL=P_TIPO_REAL} tipo_p;
#define P_REGISTROS_MAX 8u
#define P_CAMPOS_MAX 16u
#define P_ESTADOS_MAX 64u
#define P_TRANSICOES_MAX 256u
typedef struct {char nome[24];tipo_p tipo;bool logico;int registro;unsigned offset;} campo_p;
typedef struct {char nome[24];unsigned n,celulas;campo_p campos[P_CAMPOS_MAX];} registro_p;
typedef struct {char nome[24];tipo_p tipo;unsigned base,comprimento,colunas;int registro,refinamento,origem_emprestimo;unsigned escopo,emprestimos,debug_ind,referencia;bool global,enderecado,vetor,constante,logico,movido,alias_leitura,campo_indexado;} simbolo_p;
typedef struct {unsigned inicio,primeiro_pare;} laco_p;
typedef struct {uint8_t origem,destino;bool habilitada;} transicao_p;
typedef struct {
    char nome[24],estados[P_ESTADOS_MAX][24];
    unsigned n,nt;int inicial;
    uint64_t permitidos;bool invariante,verificado;
    transicao_p transicoes[P_TRANSICOES_MAX];
} modelo_p;
/* Compilação síncrona no núcleo: evitar grafo grande na pilha. Os relatórios
 * pequenos são copiados para o bytecode, nunca apontam para esta área. */
static modelo_p modelos[P_MODELOS_MAX];
typedef struct {
    p_codigo *codigo;const char *p,*inicio,*pos_erro,*erro,*esperado;unsigned unidade;
    simbolo_p vars[P_VARS];unsigned total_vars,celulas,prof,escopo;bool proibir_alias;
    simbolo_p globais[P_GLOBAIS_MAX];const char *global_inicio[P_GLOBAIS_MAX],*global_valor[P_GLOBAIS_MAX],*global_fim[P_GLOBAIS_MAX];
    const char *global_fonte[P_GLOBAIS_MAX];uint8_t global_unidade[P_GLOBAIS_MAX];
    unsigned total_globais,globais_visiveis;bool em_global_init;
    registro_p registros[P_REGISTROS_MAX];unsigned total_registros;
    tipo_p retorno;unsigned retorno_registro;int retorno_refinamento;bool retorno_logico,em_teste;
    laco_p lacos[8];unsigned total_lacos;
    unsigned pares[64],total_pares;
    const char *assinaturas[P_FUNCOES];uint8_t unidades_assinatura[P_FUNCOES];char erro_efeito[120],erro_modelo[120];unsigned modelos_n;bool mostrar;
} compilador;

static void posicao(const compilador *c,const char *p,uint16_t *linha,uint16_t *coluna){
    unsigned l=1,k=1;for(const char *q=c->inicio;q<p&&*q;q++){if(*q=='\n'){l++;k=1;}else k++;}
    *linha=(uint16_t)l;*coluna=(uint16_t)k;
}
static void erro(compilador *c,const char *e){if(!c->erro){c->erro=e;c->pos_erro=c->p;}}
static bool letra(char b){return (b>='a'&&b<='z')||(b>='A'&&b<='Z')||b=='_';}
static bool digito(char b){return b>='0'&&b<='9';}
static void espaco(compilador *c){
    for(;;){while(*c->p==' '||*c->p=='\t'||*c->p=='\n'||*c->p=='\r')c->p++;
        if(*c->p=='#'||(c->p[0]=='/'&&c->p[1]=='/')){
            while(*c->p&&*c->p!='\n')c->p++;
        }else if(c->p[0]=='/'&&c->p[1]=='*'){
            c->p+=2;while(*c->p&&!(c->p[0]=='*'&&c->p[1]=='/'))c->p++;
            if(!*c->p){erro(c,"Comentário não fechado");return;}c->p+=2;
        }else return;}
}
static bool simbolo(compilador *c,const char *s){
    espaco(c);const char *p=c->p;while(*s&&*p==*s){p++;s++;}if(*s)return false;c->p=p;return true;
}
static bool palavra(compilador *c,const char *s){
    espaco(c);const char *anterior=c->p;if(!simbolo(c,s))return false;
    if(letra(*c->p)||digito(*c->p)){c->p=anterior;return false;}return true;
}
static void exigir(compilador *c,const char *s){if(!simbolo(c,s)&&!c->erro){erro(c,"Símbolo esperado");c->esperado=s;}}
static bool reservada(const char *n){
    const char *palavras[]={"inicio","usar","registro","funcao","efeitos","blood","test","prover","afirmar","mover","emprestar","modelo","estado","transicao","quando","invariante","verificar","inteiro","real","texto","cadeia","logico","vazio","constante","exibir","ler","retorne","retorno","se","senao","enquanto","sempre","para","de","ate","escolha","caso","padrao","pare","continue","verdadeiro","falso","e","ou","nao"};
    for(unsigned i=0;i<sizeof palavras/sizeof palavras[0];i++)if(!strcmp(n,palavras[i]))return true;
    return false;
}
static bool nome_ler(compilador *c,char *nome){
    espaco(c);unsigned n=0;if(!letra(*c->p)){erro(c,"Identificador esperado");return false;}
    while(letra(*c->p)||digito(*c->p)){if(n>=23){erro(c,"Identificador longo");return false;}nome[n++]=*c->p++;}nome[n]=0;return true;
}
static simbolo_p *procurar_global(compilador *c,const char *nome,unsigned total){for(unsigned i=0;i<total;i++)if(!strcmp(c->globais[i].nome,nome))return &c->globais[i];return 0;}
static simbolo_p *procurar(compilador *c,const char *nome){
    for(unsigned i=c->total_vars;i>0;i--)if(!strcmp(c->vars[i-1].nome,nome))return &c->vars[i-1];
    return procurar_global(c,nome,c->globais_visiveis);
}
static int procurar_funcao(compilador *c,const char *nome){
    for(unsigned i=0;i<c->codigo->total_funcoes;i++)if(!strcmp(c->codigo->funcoes[i].nome,nome))return (int)i;
    return -1;
}
static int procurar_registro(compilador *c,const char *nome){
    for(unsigned i=0;i<c->total_registros;i++)if(!strcmp(c->registros[i].nome,nome))return (int)i;
    return -1;
}
static simbolo_p *declarar(compilador *c,const char *nome,tipo_p tipo,unsigned n,bool vetor){
    if(reservada(nome)||procurar_registro(c,nome)>=0){erro(c,"Identificador reservado ou nome de registro");return 0;}
    simbolo_p *anterior=procurar(c,nome);if(anterior&&!anterior->global&&anterior->escopo==c->escopo){erro(c,"Variável repetida");return 0;}
    if(!n||n>P_CELULAS-c->celulas||c->total_vars>=P_VARS){erro(c,"Limite de variáveis locais excedido");return 0;}
    simbolo_p *s=&c->vars[c->total_vars++];memset(s,0,sizeof *s);s->escopo=c->escopo;s->origem_emprestimo=-1;copiar_texto(s->nome,nome,sizeof s->nome);
    s->tipo=tipo;s->base=c->celulas;s->comprimento=n;s->colunas=0;s->registro=-1;s->refinamento=-1;s->vetor=vetor;s->constante=s->logico=false;c->celulas+=n;return s;
}
static uint32_t emitir(compilador *c,p_operacao op,int32_t a){
    if(c->erro)return 0;
    if(c->codigo->tamanho>=P_COD_MAX){erro(c,"Programa grande demais");return 0;}
    unsigned i=c->codigo->tamanho++;p_instrucao *b=&c->codigo->instrucoes[i];b->op=op;b->arg=a;
    posicao(c,c->p,&b->linha,&b->coluna);b->unidade=(uint8_t)c->unidade;return i;
}
static void corrigir(compilador *c,unsigned i,unsigned alvo){if(!c->erro&&i<c->codigo->tamanho)c->codigo->instrucoes[i].arg=(int32_t)alvo;}
static uint32_t numero(compilador *c){
    espaco(c);uint32_t n=0;if(!digito(*c->p)){erro(c,"Número inteiro esperado");return 0;}
    while(digito(*c->p)){uint32_t d=(uint32_t)(*c->p++-'0');if(n>(2147483647u-d)/10){erro(c,"Inteiro fora do limite");break;}n=n*10+d;}return n;
}
static bool mutavel_posse(compilador *c,const simbolo_p *s){
    if(s->movido){erro(c,"OWN001: uso após mover");return false;}
    if(s->alias_leitura||s->emprestimos){erro(c,"OWN002: mutação de alias ou origem emprestada");return false;}
    return true;
}
/* Intervalos de PC por declaração: não muda o bytecode executado.
 * Uma declaração só passa a ser visível depois da sua inicialização. */
static void debug_iniciar_var(compilador *c,simbolo_p *s){
    if(c->erro||!s||s->debug_ind)return;
    if(c->codigo->total_debug_vars==P_DEBUG_VARS_MAX){c->codigo->debug_incompleto=true;return;}
    unsigned i=c->codigo->total_debug_vars++;s->debug_ind=i+1;
    p_debug_var *d=&c->codigo->debug_vars[i];copiar_texto(d->nome,s->nome,sizeof d->nome);
    d->inicio=d->fim=(uint16_t)c->codigo->tamanho;d->movido=UINT16_MAX;
    d->base=(uint8_t)s->base;d->tipo=(uint8_t)s->tipo;d->n=(uint8_t)s->comprimento;
    d->ref=(uint8_t)s->referencia;d->colunas=(uint8_t)s->colunas;d->flags=(s->logico?P_DEP_LOGICO:0)|(s->registro>=0?P_DEP_REGISTRO:0)|
             (s->vetor?P_DEP_VETOR:0)|(s->constante?P_DEP_CONST:0)|(s->alias_leitura?P_DEP_ALIAS:0);
}
static void debug_fechar_vars(compilador *c,unsigned vars){
    for(unsigned i=vars;i<c->total_vars;i++)if(c->vars[i].debug_ind)
        c->codigo->debug_vars[c->vars[i].debug_ind-1].fim=(uint16_t)c->codigo->tamanho;
}
static void sair_escopo(compilador *c,unsigned vars,unsigned celulas){
    debug_fechar_vars(c,vars);
    for(unsigned i=c->total_vars;i>vars;i--){
        simbolo_p *s=&c->vars[i-1];
        if(s->alias_leitura&&s->origem_emprestimo>=0&&(unsigned)s->origem_emprestimo<i-1){
            simbolo_p *o=&c->vars[s->origem_emprestimo];if(o->emprestimos)o->emprestimos--;
        }
    }
    c->total_vars=vars;c->celulas=celulas;if(c->escopo)c->escopo--;
}
static void exigir_tipo(compilador *c,tipo_p recebido,tipo_p esperado){
    if(recebido==INTEIRO&&esperado==REAL){emitir(c,P_REAL_CONVERTER,0);return;}
    if(recebido!=esperado)erro(c,esperado==REAL?"Expressão real esperada":esperado==INTEIRO?"Expressão inteira esperada":esperado==TEXTO?"Expressão de texto esperada":"Retorno vazio esperado");
}
static bool decimal_a_frente(const char *p){
    while(digito(*p))p++;
    return *p=='.'&&digito(p[1]);
}
static void decimal_literal(compilador *c,bool negativo){
    char buf[32];unsigned n=0;if(negativo)buf[n++]='-';
    while(digito(*c->p)){if(n+1>=sizeof buf){erro(c,"Literal real longo");return;}buf[n++]=*c->p++;}
    if(*c->p=='.')buf[n++]=*c->p++;
    while(digito(*c->p)){if(n+1>=sizeof buf){erro(c,"Literal real longo");return;}buf[n++]=*c->p++;}
    buf[n]=0;int32_t v=0;
    if(!p_real_ler(buf,&v)){erro(c,"Real fora do limite ou mais de quatro casas");return;}
    emitir(c,P_VALOR,v);
}
static bool numerico(tipo_p t){return t==INTEIRO||t==REAL;}
static int32_t reais(tipo_p a,tipo_p b){return (a==REAL?P_REAL_ESQ:0)|(b==REAL?P_REAL_DIR:0);}
static tipo_p binario(compilador *c,tipo_p a,tipo_p b,p_operacao op){
    if(!numerico(a)||!numerico(b)){erro(c,"Expressões numéricas esperadas");return INTEIRO;}
    int32_t modo=reais(a,b);
    if(modo&&op==P_RESTO){erro(c,"Resto exige inteiros");return INTEIRO;}
    emitir(c,op,modo);return modo?REAL:INTEIRO;
}
static int32_t vetor_arg(const simbolo_p *s){return (int32_t)((s->base<<8)|s->comprimento);}
static tipo_p expressao(compilador *c);
static bool campo_ler_modo(compilador *c,const simbolo_p *s,simbolo_p *out,bool agregado){
    if(s->registro<0||(unsigned)s->registro>=c->total_registros){erro(c,"Registro inválido");return false;}
    const registro_p *r=&c->registros[s->registro];
    unsigned passo=r->celulas,offset=0;
    if(s->vetor){
        unsigned colunas=s->colunas?s->colunas:1;
        unsigned linhas=s->comprimento/(passo*colunas);
        exigir(c,"[");exigir_tipo(c,expressao(c),INTEIRO);exigir(c,"]");
        emitir(c,P_INDICE_LIMITE,(int32_t)linhas);
        if(s->colunas){
            emitir(c,P_VALOR,(int32_t)colunas);emitir(c,P_MULTIPLICAR,0);
            exigir(c,"[");exigir_tipo(c,expressao(c),INTEIRO);exigir(c,"]");
            emitir(c,P_INDICE_LIMITE,(int32_t)colunas);emitir(c,P_SOMAR,0);
        }
        emitir(c,P_VALOR,(int32_t)passo);emitir(c,P_MULTIPLICAR,0);
    }
    espaco(c);
    if(agregado&&*c->p!='.'){
        *out=*s;out->colunas=0;out->campo_indexado=s->vetor;
        return !c->erro;
    }
    /* Cada campo aninhado é armazenado em células consecutivas. Busca o
       escalar final e soma o deslocamento; cada eixo foi validado antes. */
    for(unsigned nivel=0;nivel<P_REGISTROS_MAX&&!c->erro;nivel++){
        exigir(c,".");char nome[24];if(!nome_ler(c,nome))return false;
        const campo_p *f=0;
        for(unsigned i=0;i<r->n;i++)if(!strcmp(r->campos[i].nome,nome)){f=&r->campos[i];break;}
        if(!f){erro(c,"Campo não declarado no registro");return false;}
        offset+=f->offset;
        if(f->registro>=0){
            espaco(c);
            if(!agregado||*c->p=='.'){r=&c->registros[f->registro];continue;}
        }
        memset(out,0,sizeof *out);copiar_texto(out->nome,nome,sizeof out->nome);
        out->base=s->base+offset;out->comprimento=f->registro<0?1:c->registros[f->registro].celulas;out->registro=f->registro;out->refinamento=-1;out->origem_emprestimo=-1;
        if(s->vetor||s->global){
            if(s->vetor){if(offset){emitir(c,P_VALOR,(int32_t)offset);emitir(c,P_SOMAR,0);}}
            else emitir(c,P_VALOR,(int32_t)offset);
            out->base=s->base;out->comprimento=s->comprimento;out->vetor=true;out->campo_indexado=true;out->global=s->global;
        }
        out->tipo=f->tipo;out->logico=f->logico;out->constante=s->constante;return !c->erro;
    }
    erro(c,"Caminho de campo aninhado inválido");return false;
}

static bool campo_ler(compilador *c,const simbolo_p *s,simbolo_p *out){return campo_ler_modo(c,s,out,false);}
static void registro_endereco(compilador *c,const simbolo_p *s){
    if(s->global){if(!s->campo_indexado)emitir(c,P_VALOR,0);return;}
    emitir(c,P_VALOR,(int32_t)s->base);
    if(s->campo_indexado)emitir(c,P_SOMAR,0);
}
static tipo_p chamada_modo(compilador *c,const char *nome,int registro_esperado);
static void guardar_refinamento(compilador *c,const simbolo_p *s,unsigned inicio);
static bool registro_valor(compilador *c,int tipo,unsigned proibir_base){
    char nome[24];if(!nome_ler(c,nome))return false;
    if(simbolo(c,"(")){chamada_modo(c,nome,tipo);return !c->erro;}
    simbolo_p *s=procurar(c,nome),origem;
    if(!s||s->registro<0||s->movido||s->alias_leitura){erro(c,"Origem deve ser registro ou elemento do mesmo tipo");return false;}
    if(!campo_ler_modo(c,s,&origem,true))return false;
    if(origem.registro!=tipo){erro(c,"Cópia exige registros do mesmo tipo");return false;}
    if(!origem.global&&origem.base==proibir_base){erro(c,"Registro não pode inicializar a si mesmo");return false;}
    registro_endereco(c,&origem);
    if(origem.global)emitir(c,P_EMPILHAR_GLOBAL_REGISTRO,(int32_t)((origem.base<<8)|c->registros[tipo].celulas));
    else emitir(c,P_EMPILHAR_REGISTRO,(int32_t)c->registros[tipo].celulas);
    return !c->erro;
}
static void registro_copiar(compilador *c,const simbolo_p *destino,bool inicializacao){
    if(!mutavel_posse(c,destino)||destino->constante){if(!c->erro)erro(c,"Registro constante");return;}
    if(destino->vetor&&!destino->campo_indexado){erro(c,"Cópia de vetor inteiro não suportada");return;}
    registro_endereco(c,destino);
    if(!registro_valor(c,destino->registro,inicializacao?destino->base:UINT32_MAX))return;
    if(destino->global)emitir(c,P_GUARDAR_GLOBAL_REGISTRO,(int32_t)((destino->base<<8)|c->registros[destino->registro].celulas));
    else emitir(c,P_GUARDAR_REGISTRO,(int32_t)c->registros[destino->registro].celulas);
}

static int32_t matriz_arg(const simbolo_p *s){return (int32_t)((s->base<<16)|((s->comprimento/s->colunas)<<8)|s->colunas);}
static void indices(compilador *c,const simbolo_p *s){
    exigir(c,"[");exigir_tipo(c,expressao(c),INTEIRO);exigir(c,"]");
    if(s->colunas){exigir(c,"[");exigir_tipo(c,expressao(c),INTEIRO);exigir(c,"]");}
}


static unsigned literal_texto(compilador *c){
    unsigned inicio=c->codigo->texto_usado;
    while(*c->p&&*c->p!='"'&&!c->erro){
        char b=*c->p++;
        if(b=='\\'){
            b=*c->p;if(!b){erro(c,"Escape incompleto");break;}c->p++;
            if(b=='n')b='\n';else if(b=='t')b='\t';else if(b!='\\'&&b!='"'){erro(c,"Escape desconhecido");break;}
        }
        if(c->codigo->texto_usado+1>=sizeof c->codigo->textos){erro(c,"Texto longo demais");break;}
        c->codigo->textos[c->codigo->texto_usado++]=b;
    }
    if(*c->p!='"'){erro(c,"Texto sem aspas de fechamento");return 0;}c->p++;
    if(c->erro)return 0;
    c->codigo->textos[c->codigo->texto_usado++]=0;return inicio;
}
typedef struct {const char *nome;tipo_p retorno;unsigned n;tipo_p args[5];p_operacao op;} nativa_p;
static const nativa_p nativas[]={
    {"juntar",TEXTO,2,{TEXTO,TEXTO},P_JUNTAR},
    {"tamanho_texto",INTEIRO,1,{TEXTO},P_TAMANHO_TEXTO},
    {"iguais",INTEIRO,2,{TEXTO,TEXTO},P_TEXTO_IGUAL},
    {"inteiro_para_cadeia",TEXTO,1,{INTEIRO},P_INTEIRO_TEXTO},
    {"cadeia_para_inteiro",INTEIRO,1,{TEXTO},P_TEXTO_INT},
    {"cadeia_para_real",REAL,1,{TEXTO},P_TEXTO_REAL},
    {"contem_texto",INTEIRO,2,{TEXTO,TEXTO},P_TEXTO_CONTEM},
    {"tamanho_caracteres",INTEIRO,1,{TEXTO},P_TEXTO_CARACTERES},
    {"trecho_texto",TEXTO,3,{TEXTO,INTEIRO,INTEIRO},P_TEXTO_TRECHO},
    {"maiusculo",TEXTO,1,{TEXTO},P_TEXTO_MAIUSC},
    {"minusculo",TEXTO,1,{TEXTO},P_TEXTO_MINUSC},
    {"substituir_texto",TEXTO,3,{TEXTO,TEXTO,TEXTO},P_TEXTO_TROCAR},
    {"aparar_texto",TEXTO,1,{TEXTO},P_TEXTO_APARAR},
    {"comeca_com",INTEIRO,2,{TEXTO,TEXTO},P_TEXTO_COMECA},
    {"termina_com",INTEIRO,2,{TEXTO,TEXTO},P_TEXTO_TERMINA},
    {"repetir_texto",TEXTO,2,{TEXTO,INTEIRO},P_TEXTO_REPETIR},
    {"contar_partes",INTEIRO,2,{TEXTO,TEXTO},P_TEXTO_PARTES},
    {"parte_texto",TEXTO,3,{TEXTO,TEXTO,INTEIRO},P_TEXTO_PARTE},
    {"valor_absoluto",INTEIRO,1,{INTEIRO},P_ABSOLUTO},
    {"ambiente",TEXTO,1,{TEXTO},P_AMBIENTE},
    {"quantidade_argumentos",INTEIRO,0,{0},P_ARG_CONTAR},
    {"argumento",TEXTO,1,{INTEIRO},P_ARG_OBTER},
    {"ler_arquivo",TEXTO,1,{TEXTO},P_FS_LER},
    {"escrever_arquivo",VAZIO,2,{TEXTO,TEXTO},P_FS_ESCREVER},
    {"arquivo_existe",INTEIRO,1,{TEXTO},P_FS_EXISTE},
    {"listar_arquivos",TEXTO,0,{0},P_FS_LISTAR},
    {"remover_arquivo",INTEIRO,1,{TEXTO},P_FS_REMOVER},
    {"renomear_arquivo",INTEIRO,2,{TEXTO,TEXTO},P_FS_RENOMEAR},
    {"anexar_arquivo",INTEIRO,2,{TEXTO,TEXTO},P_FS_ANEXAR},
    {"tamanho_arquivo",INTEIRO,1,{TEXTO},P_FS_TAMANHO},
    {"ler_trecho_arquivo",TEXTO,3,{TEXTO,INTEIRO,INTEIRO},P_FS_TRECHO},
    {"real_para_cadeia",TEXTO,1,{REAL},P_REAL_TEXTO},
    {"arredondar",INTEIRO,1,{REAL},P_REAL_ARREDONDAR},
    {"raiz",REAL,1,{REAL},P_REAL_RAIZ},
    {"potencia",REAL,2,{REAL,INTEIRO},P_REAL_POTENCIA},
    {"agora",INTEIRO,0,{0},P_AGORA},
    {"data_hora",TEXTO,0,{0},P_DATA_HORA},
    {"ipc_publicar",INTEIRO,1,{TEXTO},P_IPC_PUBLICAR},
    {"ipc_localizar",INTEIRO,1,{TEXTO},P_IPC_LOCALIZAR},
    {"ipc_enviar",INTEIRO,2,{INTEIRO,TEXTO},P_IPC_ENVIAR},
    {"ipc_enviar_hex",INTEIRO,2,{INTEIRO,TEXTO},P_IPC_ENVIAR_HEX},
    {"ipc_receber",TEXTO,0,{0},P_IPC_RECEBER},
    {"ipc_receber_hex",TEXTO,0,{0},P_IPC_RECEBER_HEX},
    {"ipc_status",INTEIRO,0,{0},P_IPC_STATUS},
    {"ipc_origem",INTEIRO,0,{0},P_IPC_ORIGEM},
    {"ipc_fechar",INTEIRO,0,{0},P_IPC_FECHAR},
    {"json_valido",INTEIRO,1,{TEXTO},P_JSON_VALIDAR},
    {"json_tamanho",INTEIRO,1,{TEXTO},P_JSON_CONTAR},
    {"json_existe",INTEIRO,2,{TEXTO,TEXTO},P_JSON_EXISTE},
    {"json_obter",TEXTO,2,{TEXTO,TEXTO},P_JSON_OBTER},
    {"json_indice",TEXTO,2,{TEXTO,INTEIRO},P_JSON_INDICE},
    {"esperar",VAZIO,1,{INTEIRO},P_ESPERAR},
    {"aleatorio",INTEIRO,0,{0},P_ALEATORIO},
    {"requisitar",TEXTO,1,{TEXTO},P_HTTP_GET},
    {"requisitar_trecho",TEXTO,1,{TEXTO},P_HTTP_TRECHO},
    {"cor_rgb",INTEIRO,3,{INTEIRO,INTEIRO,INTEIRO},P_COR_RGB},
    {"grafico_abrir",INTEIRO,0,{0},P_GRAF_ABRIR},
    {"grafico_limpar",INTEIRO,1,{INTEIRO},P_GRAF_LIMPAR},
    {"grafico_retangulo",INTEIRO,5,{INTEIRO,INTEIRO,INTEIRO,INTEIRO,INTEIRO},P_GRAF_RET},
    {"grafico_texto",INTEIRO,4,{INTEIRO,INTEIRO,INTEIRO,TEXTO},P_GRAF_TEXTO},
    {"grafico_apresentar",INTEIRO,0,{0},P_GRAF_APRES},
    {"grafico_tecla",INTEIRO,0,{0},P_GRAF_TECLA},
    {"grafico_fechar",INTEIRO,0,{0},P_GRAF_FECHAR},
    {"grafico_linha",INTEIRO,5,{INTEIRO,INTEIRO,INTEIRO,INTEIRO,INTEIRO},P_GRAF_LINHA},
    {"grafico_circulo",INTEIRO,4,{INTEIRO,INTEIRO,INTEIRO,INTEIRO},P_GRAF_CIRCULO},
    {"grafico_clique",INTEIRO,0,{0},P_GRAF_CLIQUE},
    {"grafico_ponteiro",INTEIRO,0,{0},P_GRAF_PONTEIRO}
};
static const nativa_p *nativa_procurar(const char *nome){
    for(unsigned i=0;i<sizeof nativas/sizeof *nativas;i++)if(!strcmp(nome,nativas[i].nome))return &nativas[i];
    return 0;
}
static tipo_p chamada_modo(compilador *c,const char *nome,int registro_esperado){
    if(c->em_global_init){erro(c,"GLO003: inicialização global não chama funções");return INTEIRO;}
    const nativa_p *na=nativa_procurar(nome);int ind=procurar_funcao(c,nome);
    if(!na&&ind<0){erro(c,"Função não declarada");return INTEIRO;}
    const p_funcao *f=ind>=0?&c->codigo->funcoes[ind]:0;
    int retorno=f?(int)f->registro_retorno-1:-1;
    if(retorno!=registro_esperado){erro(c,"Retorno de função exige destino do tipo de registro correspondente");return INTEIRO;}
    unsigned esperado=na?na->n:f->parametros,n=0;
    if(!simbolo(c,")")){
        do{
            if(n>=esperado){erro(c,"Quantidade de argumentos inválida");return INTEIRO;}
            if(f&&f->registro_param[n]){
                if(!registro_valor(c,(int)f->registro_param[n]-1,UINT32_MAX))return INTEIRO;
            }else{
                unsigned inicio=c->codigo->tamanho;bool anterior=c->proibir_alias;if(f)c->proibir_alias=true;
                tipo_p recebido=expressao(c);c->proibir_alias=anterior;
                exigir_tipo(c,recebido,na?na->args[n]:(tipo_p)f->tipos[n]);
                if(f&&(f->logicos&(1u<<n)))emitir(c,P_BOOL,0);
                if(f&&f->refinamento_param[n]){simbolo_p guarda={.tipo=(tipo_p)f->tipos[n],.refinamento=(int)f->refinamento_param[n]-1};guardar_refinamento(c,&guarda,inicio);}
            }
            n++;
        }while(!c->erro&&simbolo(c,","));
        exigir(c,")");
    }
    if(n!=esperado)erro(c,"Quantidade de argumentos inválida");
    if(c->erro)return INTEIRO;
    emitir(c,na?na->op:P_CHAMAR,na?0:ind);
    return na?na->retorno:(tipo_p)f->retorno;
}
static tipo_p chamada(compilador *c,const char *nome){return chamada_modo(c,nome,-1);}
/* Referências confinadas ao quadro atual. O valor armazenado é um índice
 * de célula, nunca endereço físico/virtual. Não passam por expressões comuns. */
static unsigned ref_nivel(compilador *c){
    unsigned n=1;while(simbolo(c,"*")){if(++n>2){erro(c,"PTR001: referência suporta até dois níveis");return 0;}}
    return n;
}
static int32_t ref_arg(const simbolo_p *s){return (int32_t)((s->base<<8)|s->referencia);}
static simbolo_p *ref_desreferenciar(compilador *c,unsigned n){
    char nome[24];if(!nome_ler(c,nome))return 0;
    simbolo_p *s=procurar(c,nome);
    if(!s||!n||s->referencia!=n){erro(c,"PTR001: desreferência exige todos os níveis de referência local");return 0;}
    return s;
}
static void ref_valor(compilador *c,simbolo_p *dest){
    bool endereco=simbolo(c,"&");char nome[24];if(!nome_ler(c,nome))return;
    simbolo_p *o=procurar(c,nome);
    if(!o||o->global||o->registro>=0||o->vetor||o->tipo!=dest->tipo||o->logico!=dest->logico||
       o->referencia+(endereco?1u:0u)!=dest->referencia||!dest->referencia){
        erro(c,"PTR002: tipos de referência incompatíveis");return;
    }
    if(o->escopo>dest->escopo){erro(c,"PTR003: referência não pode sobreviver ao alvo");return;}
    if(o->constante||o->refinamento>=0||!mutavel_posse(c,o)){
        if(!c->erro)erro(c,"PTR004: alvo exige variável mutável sem refinamento");
        return;
    }
    if(endereco){o->enderecado=true;emitir(c,P_VALOR,(int32_t)o->base);}
    else emitir(c,P_LER,(int32_t)o->base);
    emitir(c,P_GUARDAR,(int32_t)dest->base);
}
static void declarar_ref(compilador *c,tipo_p tipo,bool constante,bool logico){
    unsigned n=ref_nivel(c);if(!n||c->erro)return;
    if(constante){erro(c,"PTR004: referência constante não suportada");return;}
    char nome[24];if(!nome_ler(c,nome))return;
    simbolo_p *s=declarar(c,nome,tipo,1,false);if(!s)return;
    s->referencia=n;s->logico=logico;
    exigir(c,"=");if(c->erro)return;
    c->total_vars--;ref_valor(c,s);c->total_vars++;
    exigir(c,";");debug_iniciar_var(c,s);
}
static tipo_p fator(compilador *c){
    if(c->erro)return INTEIRO;
    if(++c->prof>16){erro(c,"Expressão profunda demais");c->prof--;return INTEIRO;}
    tipo_p t=INTEIRO;espaco(c);
    if(simbolo(c,"-")){espaco(c);
        if(decimal_a_frente(c->p)){decimal_literal(c,true);t=REAL;}
        else{t=fator(c);if(!numerico(t))erro(c,"Expressão numérica esperada");emitir(c,P_NEGAR,t==REAL?P_REAL_ESQ:0);}
    }
    else if(simbolo(c,"!")||palavra(c,"nao")||palavra(c,"NAO")){exigir_tipo(c,fator(c),INTEIRO);emitir(c,P_NAO,0);}
    else if(simbolo(c,"*")){simbolo_p *s=ref_desreferenciar(c,ref_nivel(c));if(s){t=s->tipo;emitir(c,P_LER_REF,ref_arg(s));}}
    else if(simbolo(c,"(")){t=expressao(c);exigir(c,")");}
    else if(simbolo(c,"\"")){unsigned i=literal_texto(c);emitir(c,P_VALOR,(int32_t)i);t=TEXTO;}
    else if(digito(*c->p)){if(decimal_a_frente(c->p)){decimal_literal(c,false);t=REAL;}else emitir(c,P_VALOR,(int32_t)numero(c));}
    else if(palavra(c,"verdadeiro"))emitir(c,P_VALOR,1);
    else if(palavra(c,"falso"))emitir(c,P_VALOR,0);
    else if(palavra(c,"mover")||palavra(c,"emprestar"))erro(c,"OWN003: mover/emprestar exige inicializador escalar");
    else{
        char nome[24];
        if(nome_ler(c,nome)){
            if(simbolo(c,"("))t=chamada(c,nome);
            else{
                simbolo_p *s=procurar(c,nome);
                if(!s)erro(c,"Variável não declarada");
                else if(s->movido)erro(c,"OWN001: uso após mover");
                else if(s->referencia)erro(c,"PTR005: use desreferência; referência não é valor escalar");
                else if(s->alias_leitura&&c->proibir_alias)erro(c,"OWN004: alias não pode escapar por atribuição, retorno ou chamada");
                else if(s->registro>=0){
                    simbolo_p f;if(campo_ler(c,s,&f)){t=f.tipo;if(f.global)emitir(c,P_LER_GLOBAL_INDICE,(int32_t)f.base);else emitir(c,f.campo_indexado?P_LER_VETOR:P_LER,f.campo_indexado?vetor_arg(&f):(int32_t)f.base);}
                }else if(s->vetor){
                    indices(c,s);t=s->tipo;
                    if(s->global)emitir(c,P_LER_GLOBAL_INDICE,(int32_t)s->base);else emitir(c,s->colunas?P_LER_MATRIZ:P_LER_VETOR,s->colunas?matriz_arg(s):vetor_arg(s));
                }else{t=s->tipo;emitir(c,s->global?P_LER_GLOBAL:P_LER,(int32_t)s->base);}
            }
        }
    }
    c->prof--;return t;
}
static tipo_p termo(compilador *c){
    tipo_p t=fator(c);
    while(!c->erro){
        p_operacao op;
        if(simbolo(c,"*"))op=P_MULTIPLICAR;else if(simbolo(c,"/"))op=P_DIVIDIR;else if(simbolo(c,"%"))op=P_RESTO;else break;
        t=binario(c,t,fator(c),op);
    }return t;
}
static tipo_p soma(compilador *c){
    tipo_p t=termo(c);
    while(!c->erro){
        p_operacao op;if(simbolo(c,"+"))op=P_SOMAR;else if(simbolo(c,"-"))op=P_SUBTRAIR;else break;
        tipo_p b=termo(c);
        if(t==TEXTO&&op==P_SOMAR){exigir_tipo(c,b,TEXTO);emitir(c,P_JUNTAR,0);}
        else t=binario(c,t,b,op);
    }return t;
}
static tipo_p comparacao(compilador *c){
    tipo_p t=soma(c);p_operacao op;
    if(simbolo(c,"=="))op=P_IGUAL;else if(simbolo(c,"!="))op=P_DIFERENTE;else if(simbolo(c,"<="))op=P_MENOR_IGUAL;else if(simbolo(c,">="))op=P_MAIOR_IGUAL;else if(simbolo(c,"<"))op=P_MENOR;else if(simbolo(c,">"))op=P_MAIOR;else return t;
    tipo_p b=soma(c);
    if(t==TEXTO&&(op==P_IGUAL||op==P_DIFERENTE)){exigir_tipo(c,b,TEXTO);op=op==P_IGUAL?P_TEXTO_IGUAL:P_TEXTO_DIFERENTE;}
    else if(!numerico(t)||!numerico(b))erro(c,"Expressões comparáveis esperadas");
    emitir(c,op,reais(t,b));return INTEIRO;
}
static tipo_p logico_e(compilador *c){
    tipo_p t=comparacao(c);
    while(!c->erro&&(simbolo(c,"&&")||palavra(c,"e")||palavra(c,"E"))){
        exigir_tipo(c,t,INTEIRO);unsigned falso=emitir(c,P_SALTO_FALSO,0);
        exigir_tipo(c,comparacao(c),INTEIRO);emitir(c,P_BOOL,0);
        unsigned fim=emitir(c,P_SALTO,0);corrigir(c,falso,c->codigo->tamanho);
        emitir(c,P_VALOR,0);corrigir(c,fim,c->codigo->tamanho);t=INTEIRO;
    }return t;
}
static tipo_p expressao(compilador *c){
    tipo_p t=logico_e(c);
    while(!c->erro&&(simbolo(c,"||")||palavra(c,"ou")||palavra(c,"OU"))){
        exigir_tipo(c,t,INTEIRO);unsigned verdadeiro=emitir(c,P_SALTO_VERDADE,0);
        exigir_tipo(c,logico_e(c),INTEIRO);emitir(c,P_BOOL,0);
        unsigned fim=emitir(c,P_SALTO,0);corrigir(c,verdadeiro,c->codigo->tamanho);
        emitir(c,P_VALOR,1);corrigir(c,fim,c->codigo->tamanho);t=INTEIRO;
    }return t;
}
static void bloco(compilador *c);
static void comando(compilador *c);
/* Intervalos escalares numéricos da gramática P original. Limites são
 * literais representados na mesma escala do bytecode. */
static bool limite_refinamento(compilador *c,tipo_p tipo,int32_t *valor){
    bool negativo=simbolo(c,"-");espaco(c);
    if(!digito(*c->p)){erro(c,"REF001: limite numérico literal esperado");return false;}
    char b[32];unsigned n=0;if(negativo)b[n++]='-';
    while(digito(*c->p)){if(n+1>=sizeof b){erro(c,"REF001: limite longo demais");return false;}b[n++]=*c->p++;}
    if(*c->p=='.'&&digito(c->p[1])){
        if(tipo!=REAL){erro(c,"REF001: limites inteiros esperados");return false;}
        if(n+1>=sizeof b){erro(c,"REF001: limite longo demais");return false;}b[n++]=*c->p++;
        while(digito(*c->p)){if(n+1>=sizeof b){erro(c,"REF001: limite longo demais");return false;}b[n++]=*c->p++;}
    }
    b[n]=0;
    if(tipo==REAL){if(!p_real_ler(b,valor)){erro(c,"REF001: limite real inválido");return false;}return true;}
    uint32_t v=0,lim=negativo?2147483648u:2147483647u;
    for(unsigned i=negativo?1u:0u;i<n;i++){unsigned d=(unsigned)(b[i]-'0');if(v>(lim-d)/10u){erro(c,"REF001: limite inteiro inválido");return false;}v=v*10u+d;}
    *valor=negativo?(int32_t)(0u-v):(int32_t)v;return true;
}
static int refinamento_ler(compilador *c,tipo_p tipo,bool logico){
    if(!simbolo(c,"{"))return -1;
    if((tipo!=INTEIRO&&tipo!=REAL)||logico){erro(c,"REF001: intervalo exige inteiro ou real escalar");return -1;}
    int32_t min,max;
    if(!limite_refinamento(c,tipo,&min))return -1;
    exigir(c,"..");if(c->erro||!limite_refinamento(c,tipo,&max))return -1;
    exigir(c,"}");if(c->erro)return -1;
    if(min>max){erro(c,"REF001: intervalo vazio ou limite de refinamentos");return -1;}
    for(unsigned j=0;j<c->codigo->total_refinamentos;j++)if(c->codigo->refinamentos[j].min==min&&c->codigo->refinamentos[j].max==max)return (int)j;
    if(c->codigo->total_refinamentos>=P_REFINAMENTOS){erro(c,"REF001: intervalo vazio ou limite de refinamentos");return -1;}
    unsigned i=c->codigo->total_refinamentos++;
    c->codigo->refinamentos[i].min=min;c->codigo->refinamentos[i].max=max;
    return (int)i;
}
static void guardar_refinamento(compilador *c,const simbolo_p *s,unsigned inicio){
    if(c->erro||s->refinamento<0)return;
    unsigned i=(unsigned)s->refinamento;
    int32_t min=c->codigo->refinamentos[i].min,max=c->codigo->refinamentos[i].max,valor=0;
    unsigned n=c->codigo->tamanho-inicio;bool conhecido=false;
    if(n==1&&c->codigo->instrucoes[inicio].op==P_VALOR){valor=c->codigo->instrucoes[inicio].arg;conhecido=true;}
    else if(n==2&&c->codigo->instrucoes[inicio].op==P_VALOR){
        p_instrucao a=c->codigo->instrucoes[inicio],b=c->codigo->instrucoes[inicio+1];
        if(b.op==P_NEGAR&&a.arg!=INT32_MIN){valor=-a.arg;conhecido=true;}
        else if(b.op==P_REAL_CONVERTER)conhecido=p_real_de_inteiro(a.arg,&valor);
    }
    if(conhecido&&(valor<min||valor>max)){erro(c,"REF001: valor literal fora do intervalo");return;}
    emitir(c,P_GUARDA_REFINAMENTO,(int32_t)i);
}
static void declarar_comando(compilador *c,tipo_p tipo,bool constante,bool logico){
    if(simbolo(c,"*")){declarar_ref(c,tipo,constante,logico);return;}
    int ref=refinamento_ler(c,tipo,logico);if(c->erro)return;
    char nome[24];if(!nome_ler(c,nome))return;
    bool vetor=simbolo(c,"[");unsigned n=1,colunas=0;
    if(vetor){
        n=numero(c);exigir(c,"]");
        if(simbolo(c,"[")){
            colunas=numero(c);exigir(c,"]");
            if(!n||!colunas||n>P_CELULAS||colunas>P_CELULAS/n){erro(c,"Matriz excede limite de 64 células");return;}
            n*=colunas;
            if(simbolo(c,"[")){erro(c,"Matriz suporta até duas dimensões");return;}
        }
    }
    simbolo_p *s=declarar(c,nome,tipo,n,vetor);if(!s||c->erro)return;
    s->constante=constante;s->logico=logico;s->colunas=colunas;s->refinamento=ref;
    if(ref>=0&&vetor){erro(c,"REF001: refinamento exige valor escalar");return;}
    if(constante&&vetor){erro(c,"Constante vetorial ainda não suportada");return;}
    if(vetor){
        emitir(c,P_ZERAR,vetor_arg(s));
        if(simbolo(c,"=")){erro(c,"Inicialize o vetor por índices");return;}
    }else{
        if(simbolo(c,"=")){
            unsigned inicio=c->codigo->tamanho;
            // O próprio nome ainda não está disponível no inicializador.
            c->total_vars--;
            bool mover=palavra(c,"mover"),emprestar=!mover&&palavra(c,"emprestar");
            if(mover||emprestar){
                char nome_origem[24];if(!nome_ler(c,nome_origem)){c->total_vars++;return;}
                simbolo_p *o=procurar(c,nome_origem);c->total_vars++;
                if(!o||o->global||o->registro>=0||o->vetor||o->referencia||o->enderecado||o->refinamento>=0||s->refinamento>=0||o->tipo!=s->tipo||o->logico!=s->logico){
                    erro(c,"OWN003: posse exige origem escalar de mesmo tipo sem refinamento");return;
                }
                if(o->movido){erro(c,"OWN001: uso após mover");return;}
                if(o->alias_leitura){erro(c,"OWN002: alias de leitura não pode transferir posse");return;}
                if(mover&&(o->constante||o->emprestimos)){erro(c,"OWN002: mover exige origem mutável sem empréstimos");return;}
                if(mover&&o->escopo!=s->escopo){erro(c,"OWN005: mover exige o mesmo escopo");return;}
                emitir(c,P_LER,(int32_t)o->base);
                if(mover){
                    o->movido=true;emitir(c,P_VALOR,0);emitir(c,P_GUARDAR,(int32_t)o->base);
                    if(o->debug_ind)c->codigo->debug_vars[o->debug_ind-1].movido=(uint16_t)c->codigo->tamanho;
                }else{
                    s->alias_leitura=true;s->origem_emprestimo=(int)(o-c->vars);o->emprestimos++;
                }
            }else{
                bool anterior=c->proibir_alias;c->proibir_alias=true;
                tipo_p recebido=expressao(c);c->proibir_alias=anterior;
                c->total_vars++;
                exigir_tipo(c,recebido,tipo);guardar_refinamento(c,s,inicio);
            }
        }else if(ref>=0){erro(c,"REF001: refinamento exige inicialização");return;}
        else if(constante){erro(c,"Constante exige inicialização");return;}else emitir(c,P_VALOR,0);
        if(logico)emitir(c,P_BOOL,0);
        emitir(c,P_GUARDAR,(int32_t)s->base);
    }
    exigir(c,";");debug_iniciar_var(c,s);
}
static void declarar_registro(compilador *c,unsigned reg){
    char nome[24];if(!nome_ler(c,nome))return;
    unsigned passo=c->registros[reg].celulas,n=1,colunas=0;bool vetor=simbolo(c,"[");
    if(vetor){n=numero(c);exigir(c,"]");
        if(simbolo(c,"[")){colunas=numero(c);exigir(c,"]");if(!colunas){erro(c,"Matriz de registros exige coluna positiva");return;}}
    }
    if(c->erro)return;
    unsigned col=colunas?colunas:1;
    if(!n||!passo||col>P_CELULAS/passo||n>P_CELULAS/(passo*col)){erro(c,"Vetor de registros excede 64 células");return;}
    simbolo_p *s=declarar(c,nome,VAZIO,n*col*passo,vetor);if(!s)return;
    s->registro=(int)reg;s->colunas=colunas;emitir(c,P_ZERAR,vetor_arg(s));
    if(simbolo(c,"=")){if(vetor){erro(c,"Inicialize os elementos do vetor por campos ou cópia");return;}registro_copiar(c,s,true);}
    exigir(c,";");debug_iniciar_var(c,s);
}
static void condicional(compilador *c){
    if(++c->prof>16){erro(c,"Condição profunda demais");c->prof--;return;}
    exigir(c,"(");exigir_tipo(c,expressao(c),INTEIRO);exigir(c,")");
    unsigned salto=emitir(c,P_SALTO_FALSO,0);bloco(c);
    if(!c->erro&&palavra(c,"senao")){
        unsigned fim=emitir(c,P_SALTO,0);corrigir(c,salto,c->codigo->tamanho);
        if(palavra(c,"se"))condicional(c);else bloco(c);
        corrigir(c,fim,c->codigo->tamanho);
    }else corrigir(c,salto,c->codigo->tamanho);
    c->prof--;
}
static void enquanto(compilador *c){
    if(c->total_lacos>=sizeof c->lacos/sizeof c->lacos[0]){erro(c,"Laços profundos demais");return;}
    unsigned inicio=c->codigo->tamanho,primeiro=c->total_pares;
    c->lacos[c->total_lacos++]=(laco_p){inicio,primeiro};
    exigir(c,"(");exigir_tipo(c,expressao(c),INTEIRO);exigir(c,")");unsigned salto=emitir(c,P_SALTO_FALSO,0);
    bloco(c);emitir(c,P_SALTO,(int32_t)inicio);
    unsigned fim=c->codigo->tamanho;corrigir(c,salto,fim);
    for(unsigned i=primeiro;i<c->total_pares;i++)corrigir(c,c->pares[i],fim);
    c->total_pares=primeiro;c->total_lacos--;
}
static void finalizar_laco(compilador *c,unsigned primeiro,unsigned fim){
    for(unsigned i=primeiro;i<c->total_pares;i++)corrigir(c,c->pares[i],fim);
    c->total_pares=primeiro;c->total_lacos--;
}
static void sempre(compilador *c){
    if(c->total_lacos>=sizeof c->lacos/sizeof c->lacos[0]){erro(c,"Laços profundos demais");return;}
    unsigned inicio=c->codigo->tamanho,primeiro=c->total_pares;
    c->lacos[c->total_lacos++]=(laco_p){inicio,primeiro};bloco(c);emitir(c,P_SALTO,(int32_t)inicio);
    finalizar_laco(c,primeiro,c->codigo->tamanho);
}
static void atribuicao(compilador *c,simbolo_p *s){
    if(!mutavel_posse(c,s))return;
    if(s->constante){erro(c,"Constante não pode ser alterada");return;}
    if(s->referencia){exigir(c,"=");if(!c->erro)ref_valor(c,s);return;}
    if(s->vetor){if(!s->campo_indexado)indices(c,s);exigir(c,"=");
        bool anterior=c->proibir_alias;c->proibir_alias=true;tipo_p recebido=expressao(c);c->proibir_alias=anterior;exigir_tipo(c,recebido,s->tipo);if(s->logico)emitir(c,P_BOOL,0);
        if(s->global)emitir(c,P_GUARDAR_GLOBAL_INDICE,(int32_t)s->base);else emitir(c,s->colunas?P_GUARDAR_MATRIZ:P_GUARDAR_VETOR,s->colunas?matriz_arg(s):vetor_arg(s));return;}
    p_operacao op=P_VALOR;bool uni=false;
    if(simbolo(c,"++")){op=P_SOMAR;uni=true;}else if(simbolo(c,"--")){op=P_SUBTRAIR;uni=true;}
    else if(simbolo(c,"+="))op=P_SOMAR;else if(simbolo(c,"-="))op=P_SUBTRAIR;
    else if(simbolo(c,"*="))op=P_MULTIPLICAR;else if(simbolo(c,"/="))op=P_DIVIDIR;
    else if(simbolo(c,"%="))op=P_RESTO;
    else exigir(c,"=");
    if(op!=P_VALOR){
        if(s->refinamento>=0){erro(c,"REF001: use atribuição simples para alterar valor refinado");return;}
        if(s->tipo==TEXTO&&op==P_SOMAR&&!uni)op=P_JUNTAR;
        else if(s->tipo==REAL){if(op==P_RESTO)erro(c,"Resto exige inteiros");}
        else exigir_tipo(c,s->tipo,INTEIRO);
        emitir(c,s->global?P_LER_GLOBAL:P_LER,(int32_t)s->base);
    }
    unsigned inicio=c->codigo->tamanho;
    if(uni)emitir(c,P_VALOR,s->tipo==REAL?P_REAL_ESCALA:1);else{bool anterior=c->proibir_alias;c->proibir_alias=true;tipo_p recebido=expressao(c);c->proibir_alias=anterior;exigir_tipo(c,recebido,s->tipo);}
    guardar_refinamento(c,s,inicio);
    if(op!=P_VALOR)emitir(c,op,s->tipo==REAL?P_REAL_ESQ|P_REAL_DIR:0);
    if(s->logico)emitir(c,P_BOOL,0);
    emitir(c,s->global?P_GUARDAR_GLOBAL:P_GUARDAR,(int32_t)s->base);
}
static void para(compilador *c){
    if(c->total_lacos>=sizeof c->lacos/sizeof c->lacos[0]){erro(c,"Laços profundos demais");return;}
    unsigned vars=c->total_vars,celulas=c->celulas,primeiro=c->total_pares;c->escopo++;
    exigir(c,"(");bool nova=palavra(c,"inteiro");char nome[24];
    if(!nome_ler(c,nome))return;
    simbolo_p *v=nova?declarar(c,nome,INTEIRO,1,false):procurar(c,nome);
    if(!v||!mutavel_posse(c,v)||v->constante||v->vetor||v->logico||v->referencia||v->refinamento>=0||v->tipo!=INTEIRO){erro(c,"PARA exige variável inteira mutável");return;}
    unsigned inicio,teste,corpo,incremento;
    if(palavra(c,"de")||palavra(c,"DE")){
        exigir_tipo(c,expressao(c),INTEIRO);emitir(c,v->global?P_GUARDAR_GLOBAL:P_GUARDAR,(int32_t)v->base);if(nova)debug_iniciar_var(c,v);
        if(!palavra(c,"ate")&&!palavra(c,"ATE")){erro(c,"Esperado ate");return;}
        if(c->celulas>=P_CELULAS){erro(c,"Limite de variáveis locais excedido");return;}
        unsigned limite=c->celulas++;
        exigir_tipo(c,expressao(c),INTEIRO);emitir(c,P_GUARDAR,(int32_t)limite);exigir(c,")");
        inicio=c->codigo->tamanho;emitir(c,v->global?P_LER_GLOBAL:P_LER,(int32_t)v->base);emitir(c,P_LER,(int32_t)limite);
        emitir(c,P_MENOR_IGUAL,0);teste=emitir(c,P_SALTO_FALSO,0);corpo=emitir(c,P_SALTO,0);
        incremento=c->codigo->tamanho;emitir(c,v->global?P_LER_GLOBAL:P_LER,(int32_t)v->base);emitir(c,P_LER,(int32_t)limite);
        emitir(c,P_MAIOR_IGUAL,0);unsigned fim_inc=emitir(c,P_SALTO_VERDADE,0);
        emitir(c,v->global?P_LER_GLOBAL:P_LER,(int32_t)v->base);emitir(c,P_VALOR,1);emitir(c,P_SOMAR,0);emitir(c,v->global?P_GUARDAR_GLOBAL:P_GUARDAR,(int32_t)v->base);emitir(c,P_SALTO,(int32_t)inicio);
        corrigir(c,corpo,c->codigo->tamanho);c->lacos[c->total_lacos++]=(laco_p){incremento,primeiro};
        bloco(c);emitir(c,P_SALTO,(int32_t)incremento);unsigned fim=c->codigo->tamanho;
        corrigir(c,teste,fim);corrigir(c,fim_inc,fim);finalizar_laco(c,primeiro,fim);
    }else{
        exigir(c,"=");exigir_tipo(c,expressao(c),INTEIRO);emitir(c,v->global?P_GUARDAR_GLOBAL:P_GUARDAR,(int32_t)v->base);if(nova)debug_iniciar_var(c,v);exigir(c,";");
        inicio=c->codigo->tamanho;exigir_tipo(c,expressao(c),INTEIRO);exigir(c,";");
        teste=emitir(c,P_SALTO_FALSO,0);corpo=emitir(c,P_SALTO,0);
        incremento=c->codigo->tamanho;char atual[24];
        if(!nome_ler(c,atual))return;
        simbolo_p *destino=procurar(c,atual);
        if(!destino){erro(c,"Variável de incremento não declarada");return;}
        atribuicao(c,destino);exigir(c,")");emitir(c,P_SALTO,(int32_t)inicio);
        corrigir(c,corpo,c->codigo->tamanho);c->lacos[c->total_lacos++]=(laco_p){incremento,primeiro};
        bloco(c);emitir(c,P_SALTO,(int32_t)incremento);unsigned fim=c->codigo->tamanho;
        corrigir(c,teste,fim);finalizar_laco(c,primeiro,fim);
    }
    sair_escopo(c,vars,celulas);
}
static bool espiar_palavra(compilador *c,const char *nome){
    const char *p=c->p;bool sim=palavra(c,nome);c->p=p;return sim;
}
static bool espiar_simbolo(compilador *c,const char *nome){
    const char *p=c->p;bool sim=simbolo(c,nome);c->p=p;return sim;
}
static int32_t caso_literal(compilador *c){
    if(palavra(c,"verdadeiro"))return 1;
    if(palavra(c,"falso"))return 0;
    bool neg=simbolo(c,"-");espaco(c);uint32_t n=0,lim=neg?2147483648u:2147483647u;
    if(!digito(*c->p)){erro(c,"caso exige literal inteiro");return 0;}
    while(digito(*c->p)){
        uint32_t d=(uint32_t)(*c->p++-'0');
        if(n>(lim-d)/10u){erro(c,"Valor de caso fora do limite");return 0;}n=n*10u+d;
    }
    return neg?(int32_t)(0u-n):(int32_t)n;
}
static void escolha(compilador *c){
    if(c->total_lacos>=sizeof c->lacos/sizeof c->lacos[0]||c->celulas>=P_CELULAS){erro(c,"Limite de escolhas/laços ou células excedido");return;}
    unsigned vars=c->total_vars,celulas=c->celulas,primeiro=c->total_pares;
    exigir(c,"(");exigir_tipo(c,expressao(c),INTEIRO);exigir(c,")");if(c->erro)return;
    unsigned seletor=c->celulas++;emitir(c,P_GUARDAR,(int32_t)seletor);
    exigir(c,"{");if(c->erro)return;
    c->lacos[c->total_lacos++]=(laco_p){UINT32_MAX,primeiro};
    int32_t valores[32];unsigned n=0;bool padrao=false;
    while(!c->erro&&!simbolo(c,"}")){
        unsigned falso=UINT32_MAX;
        if(palavra(c,"caso")){
            if(padrao||n==32){erro(c,"caso após padrao ou limite de 32 casos");break;}
            int32_t valor=caso_literal(c);if(c->erro)break;
            for(unsigned i=0;i<n;i++)if(valores[i]==valor){erro(c,"Caso repetido");break;}
            if(c->erro)break;
            valores[n++]=valor;exigir(c,":");
            emitir(c,P_LER,(int32_t)seletor);emitir(c,P_VALOR,valor);emitir(c,P_IGUAL,0);falso=emitir(c,P_SALTO_FALSO,0);
        }else if(palavra(c,"padrao")){
            if(padrao){erro(c,"padrao repetido");break;}padrao=true;exigir(c,":");
        }else{erro(c,"Esperado caso, padrao ou fechamento de escolha");break;}
        c->escopo++;
        while(!c->erro&&!espiar_palavra(c,"caso")&&!espiar_palavra(c,"padrao")&&!espiar_simbolo(c,"}")){
            espaco(c);if(!*c->p){erro(c,"Escolha não fechada");break;}comando(c);
        }
        sair_escopo(c,vars,seletor+1);
        if(!padrao&&!c->erro){
            if(c->total_pares>=64){erro(c,"Limite de saídas de escolha");break;}
            c->pares[c->total_pares++]=emitir(c,P_SALTO,0);
            corrigir(c,falso,c->codigo->tamanho);
        }
    }
    finalizar_laco(c,primeiro,c->codigo->tamanho);c->total_vars=vars;c->celulas=celulas;
}
static void prover_teste(compilador *c){
    if(!c->em_teste){erro(c,"BLOOD001: prover somente dentro de blood test");return;}
    char nome[24];if(!nome_ler(c,nome))return;
    unsigned bit=0;tipo_p tipo=INTEIRO;
    if(!strcmp(nome,"fs")){bit=P_EFX_FS;tipo=TEXTO;}
    else if(!strcmp(nome,"rede")){bit=P_EFX_REDE;tipo=TEXTO;}
    else if(!strcmp(nome,"relogio"))bit=P_EFX_RELOGIO;
    else if(!strcmp(nome,"aleatorio"))bit=P_EFX_ALEATORIO;
    else{erro(c,"BLOOD002: provedor deve ser fs, rede, relogio ou aleatorio");return;}
    exigir(c,"=");bool anterior=c->proibir_alias;c->proibir_alias=true;tipo_p recebido=expressao(c);c->proibir_alias=anterior;exigir_tipo(c,recebido,tipo);exigir(c,";");
    emitir(c,P_PROVER,(int32_t)bit);
}
static void afirmar_teste(compilador *c){
    if(!c->em_teste){erro(c,"BLOOD001: afirmar somente dentro de blood test");return;}
    exigir(c,"(");exigir_tipo(c,expressao(c),INTEIRO);bool msg=simbolo(c,",");
    if(msg)exigir_tipo(c,expressao(c),TEXTO);
    exigir(c,")");exigir(c,";");emitir(c,P_AFIRMAR,msg?1:0);
}
static void comando(compilador *c){
    if(espiar_simbolo(c,"{"))bloco(c);
    else if(palavra(c,"prover"))prover_teste(c);
    else if(palavra(c,"afirmar"))afirmar_teste(c);
    else if(palavra(c,"constante")){
        if(palavra(c,"inteiro"))declarar_comando(c,INTEIRO,true,false);
        else if(palavra(c,"real"))declarar_comando(c,REAL,true,false);
        else if(palavra(c,"logico"))declarar_comando(c,INTEIRO,true,true);
        else if(palavra(c,"texto")||palavra(c,"cadeia"))declarar_comando(c,TEXTO,true,false);
        else erro(c,"Tipo de constante não suportado");
    }
    else if(palavra(c,"inteiro"))declarar_comando(c,INTEIRO,false,false);
    else if(palavra(c,"real"))declarar_comando(c,REAL,false,false);
    else if(palavra(c,"logico"))declarar_comando(c,INTEIRO,false,true);
    else if(palavra(c,"texto")||palavra(c,"cadeia"))declarar_comando(c,TEXTO,false,false);
    else if(palavra(c,"exibir")){
        exigir(c,"(");tipo_p t=expressao(c);if(t==VAZIO)erro(c,"Função vazia não produz valor");emitir(c,t==TEXTO?P_EXIBIR_TEXTO:t==REAL?P_EXIBIR_REAL:P_EXIBIR,0);exigir(c,")");exigir(c,";");
    }else if(palavra(c,"ler")){
        char nome[24];exigir(c,"(");if(!nome_ler(c,nome))return;
        simbolo_p *s=procurar(c,nome),campo;
        if(!s||s->constante||s->referencia){erro(c,"ler exige variável mutável escalar ou indexada, sem referência");return;}
        if(!mutavel_posse(c,s))return;
        if(s->registro>=0){if(!campo_ler(c,s,&campo))return;s=&campo;}
        if(s->refinamento>=0){erro(c,"REF001: ler exige temporário sem refinamento");return;}
        if(s->vetor&&!s->campo_indexado)indices(c,s);
        exigir(c,")");exigir(c,";");
        unsigned tipo=s->tipo==TEXTO?1u:s->logico?2u:s->tipo==REAL?3u:0u;
        if(s->global){
            /* Entrada cooperativa continua usando a célula local da ABI P.
             * Só publica a global após entrada válida; limpa a raiz temporária. */
            if(c->celulas>=P_CELULAS){erro(c,"Limite de células para ler global");return;}
            unsigned temp=c->celulas;
            emitir(c,P_LER_CONSOLE,(int32_t)(temp|(tipo<<8)));
            emitir(c,P_LER,(int32_t)temp);emitir(c,s->vetor?P_GUARDAR_GLOBAL_INDICE:P_GUARDAR_GLOBAL,(int32_t)s->base);
            emitir(c,P_VALOR,0);emitir(c,P_GUARDAR,(int32_t)temp);
        }else if(s->colunas)emitir(c,P_LER_CONSOLE_MATRIZ,matriz_arg(s)|(int32_t)(tipo<<24));
        else if(s->vetor)emitir(c,P_LER_CONSOLE_VETOR,vetor_arg(s)|(int32_t)(tipo<<16));
        else emitir(c,P_LER_CONSOLE,(int32_t)(s->base|(tipo<<8)));
    }else if(palavra(c,"retorne")||palavra(c,"retorno")){
        if(c->em_teste){erro(c,"BLOOD001: retorne não encerra blood test");return;}
        if(c->retorno_registro){
            int reg=(int)c->retorno_registro-1;
            if(registro_valor(c,reg,UINT32_MAX)){exigir(c,";");emitir(c,P_RETORNAR_REGISTRO,(int32_t)c->registros[reg].celulas);}
            return;
        }
        if(c->retorno==VAZIO){exigir(c,";");emitir(c,P_VALOR,0);}
        else{unsigned inicio=c->codigo->tamanho;bool anterior=c->proibir_alias;c->proibir_alias=true;tipo_p recebido=expressao(c);c->proibir_alias=anterior;exigir_tipo(c,recebido,c->retorno);if(c->retorno_logico)emitir(c,P_BOOL,0);simbolo_p guarda={.tipo=c->retorno,.refinamento=c->retorno_refinamento};guardar_refinamento(c,&guarda,inicio);exigir(c,";");}
        emitir(c,P_RETORNAR,0);
    }else if(palavra(c,"enquanto"))enquanto(c);
    else if(palavra(c,"sempre"))sempre(c);
    else if(palavra(c,"para"))para(c);
    else if(palavra(c,"escolha"))escolha(c);
    else if(palavra(c,"se"))condicional(c);
    else if(palavra(c,"pare")){
        if(!c->total_lacos||c->total_pares==64){erro(c,"Pare fora de um laço ou escolha, ou limite excedido");return;}
        c->pares[c->total_pares++]=emitir(c,P_SALTO,0);exigir(c,";");
    }else if(palavra(c,"continue")){
        unsigned i=c->total_lacos;while(i&&c->lacos[i-1].inicio==UINT32_MAX)i--;
        if(!i){erro(c,"Continue fora de um laço");return;}
        emitir(c,P_SALTO,(int32_t)c->lacos[i-1].inicio);exigir(c,";");
    }else if(simbolo(c,"*")){
        simbolo_p *s=ref_desreferenciar(c,ref_nivel(c));if(!s)return;
        exigir(c,"=");bool anterior=c->proibir_alias;c->proibir_alias=true;
        tipo_p t=expressao(c);c->proibir_alias=anterior;exigir_tipo(c,t,s->tipo);
        if(s->logico)emitir(c,P_BOOL,0);
        emitir(c,P_GUARDAR_REF,ref_arg(s));exigir(c,";");
    }else{
        char nome[24];if(!nome_ler(c,nome))return;
        if(simbolo(c,"(")){
            if(!strcmp(nome,"juntar")){
                // Compatibilidade com a forma de comando P original:
                // juntar(destino, origem); altera o destino identificável.
                char alvo[24];if(!nome_ler(c,alvo))return;
                simbolo_p *s=procurar(c,alvo);
                if(!s||s->tipo!=TEXTO||s->vetor||s->referencia||s->registro>=0||s->constante){erro(c,"OWN005: juntar exige destino cadeia escalar mutável");return;}
                if(!mutavel_posse(c,s))return;
                exigir(c,",");emitir(c,s->global?P_LER_GLOBAL:P_LER,(int32_t)s->base);
                exigir_tipo(c,expressao(c),TEXTO);exigir(c,")");exigir(c,";");
                emitir(c,P_JUNTAR,0);emitir(c,s->global?P_GUARDAR_GLOBAL:P_GUARDAR,(int32_t)s->base);return;
            }
            chamada(c,nome);emitir(c,P_DESCARTAR,0);exigir(c,";");return;
        }
        int reg=procurar_registro(c,nome);if(reg>=0){declarar_registro(c,(unsigned)reg);return;}
        simbolo_p *s=procurar(c,nome),campo;if(!s){erro(c,"Comando ou variável desconhecida");return;}
        if(s->registro>=0){if(!campo_ler_modo(c,s,&campo,true))return;s=&campo;}
        if(s->registro>=0){exigir(c,"=");registro_copiar(c,s,false);}
        else atribuicao(c,s);
        exigir(c,";");
    }
}
static void bloco(compilador *c){
    if(++c->prof>16){erro(c,"Bloco profundo demais");c->prof--;return;}
    unsigned vars=c->total_vars,celulas=c->celulas;c->escopo++;
    exigir(c,"{");
    while(!c->erro&&!simbolo(c,"}")){espaco(c);if(!*c->p){erro(c,"Bloco não fechado");break;}comando(c);}
    sair_escopo(c,vars,celulas);c->prof--;
}
static bool ler_tipo(compilador *c,tipo_p *tipo,bool *logico,bool aceita_vazio){
    *logico=false;
    if(palavra(c,"inteiro"))*tipo=INTEIRO;
    else if(palavra(c,"real"))*tipo=REAL;
    else if(palavra(c,"logico")){*tipo=INTEIRO;*logico=true;}
    else if(palavra(c,"cadeia")||palavra(c,"texto"))*tipo=TEXTO;
    else if(aceita_vazio&&palavra(c,"vazio"))*tipo=VAZIO;
    else{erro(c,"Tipo de função não suportado");return false;}
    return !c->erro;
}
static bool registro_ler(compilador *c,bool primeira){
    registro_p r;memset(&r,0,sizeof r);
    if(!nome_ler(c,r.nome))return false;
    if(primeira){
        if(reservada(r.nome)||nativa_procurar(r.nome)||procurar_registro(c,r.nome)>=0||procurar_global(c,r.nome,c->total_globais)||c->total_registros>=P_REGISTROS_MAX){
            erro(c,"Registro repetido, reservado ou limite excedido");return false;
        }
    }else if(procurar_registro(c,r.nome)<0){erro(c,"Registro ausente na pré-análise");return false;}
    exigir(c,"{");
    while(!c->erro&&!simbolo(c,"}")){
        if(r.n>=P_CAMPOS_MAX){erro(c,"Registro excede 16 campos");return false;}
        campo_p *f=&r.campos[r.n];
        char tipo[24];if(!nome_ler(c,tipo))return false;
        f->registro=-1;f->offset=r.celulas;
        if(!strcmp(tipo,"inteiro"))f->tipo=INTEIRO;
        else if(!strcmp(tipo,"real"))f->tipo=REAL;
        else if(!strcmp(tipo,"logico")){f->tipo=INTEIRO;f->logico=true;}
        else if(!strcmp(tipo,"cadeia")||!strcmp(tipo,"texto"))f->tipo=TEXTO;
        else{
            f->registro=procurar_registro(c,tipo);
            if(f->registro<0||!strcmp(tipo,r.nome)){erro(c,"Tipo de campo deve ser escalar ou registro declarado antes");return false;}
            f->tipo=VAZIO;
        }
        unsigned tamanho=f->registro<0?1:c->registros[f->registro].celulas;
        if(!tamanho||tamanho>P_CELULAS-r.celulas){erro(c,"Registro excede 64 células");return false;}
        r.celulas+=tamanho;
        if(!nome_ler(c,f->nome))return false;
        for(unsigned i=0;i<r.n;i++)if(!strcmp(f->nome,r.campos[i].nome)){erro(c,"Campo repetido no registro");return false;}
        exigir(c,";");r.n++;
    }
    if(!r.n){erro(c,"Registro exige campos");return false;}
    (void)simbolo(c,";");
    if(primeira&&!c->erro)c->registros[c->total_registros++]=r;
    return !c->erro;
}
static void pular_bloco(compilador *c){
    exigir(c,"{");unsigned nivel=1;
    while(!c->erro&&nivel){
        espaco(c);char ch=*c->p;
        if(!ch){erro(c,"Bloco não fechado");return;}
        c->p++;
        if(ch=='"'){
            while(*c->p&&*c->p!='"'){if(*c->p=='\\'&&c->p[1])c->p++;c->p++;}
            if(!*c->p){erro(c,"Texto sem aspas de fechamento");return;}c->p++;
        }else if(ch=='{')nivel++;
        else if(ch=='}')nivel--;
    }
}
typedef struct {const char *nome;unsigned bit;} nome_efeito;
static const nome_efeito nomes_efeitos[]={
    {"io",P_EFX_IO},{"fs",P_EFX_FS},{"rede",P_EFX_REDE},{"relogio",P_EFX_RELOGIO},{"hardware",P_EFX_HARDWARE},{"aleatorio",P_EFX_ALEATORIO},{"estado",P_EFX_ESTADO},{"ipc",P_EFX_IPC}
};
static unsigned efeito_bit(const char *nome){
    for(unsigned i=0;i<sizeof nomes_efeitos/sizeof *nomes_efeitos;i++)if(!strcmp(nome,nomes_efeitos[i].nome))return nomes_efeitos[i].bit;
    return 0;
}
static bool efeitos_ler(compilador *c,bool *explicito,unsigned *mascara){
    *explicito=palavra(c,"efeitos");*mascara=0;
    if(!*explicito)return true;
    if(palavra(c,"nenhum")){if(simbolo(c,","))erro(c,"EFX002: nenhum deve ser o único efeito");return !c->erro;}
    do{
        char nome[24];if(!nome_ler(c,nome))return false;unsigned bit=efeito_bit(nome);
        if(!bit){erro(c,"EFX002: efeito desconhecido (io, fs, rede, relogio, hardware, aleatorio, estado, ipc)");return false;}
        if(*mascara&bit){erro(c,"EFX002: efeito repetido");return false;}
        *mascara|=bit;
    }while(simbolo(c,","));
    return !c->erro;
}
static unsigned efeito_instrucao(p_operacao op){
    switch(op){
    case P_EXIBIR:case P_EXIBIR_TEXTO:case P_EXIBIR_REAL:case P_LER_CONSOLE:case P_LER_CONSOLE_VETOR:case P_LER_CONSOLE_MATRIZ:case P_GRAF_ABRIR:case P_GRAF_LIMPAR:case P_GRAF_RET:case P_GRAF_TEXTO:case P_GRAF_APRES:case P_GRAF_TECLA:case P_GRAF_FECHAR:case P_GRAF_LINHA:case P_GRAF_CIRCULO:case P_GRAF_CLIQUE:case P_GRAF_PONTEIRO:return P_EFX_IO;
    case P_FS_LER:case P_FS_ESCREVER:case P_FS_EXISTE:case P_FS_LISTAR:case P_FS_REMOVER:case P_FS_RENOMEAR:case P_FS_ANEXAR:case P_FS_TAMANHO:case P_FS_TRECHO:return P_EFX_FS;
    case P_AGORA:case P_DATA_HORA:return P_EFX_RELOGIO;
    case P_ESPERAR:return P_EFX_RELOGIO|P_EFX_HARDWARE;
    case P_ALEATORIO:return P_EFX_ALEATORIO;
    case P_HTTP_GET:case P_HTTP_TRECHO:return P_EFX_REDE;
    case P_LER_GLOBAL:case P_GUARDAR_GLOBAL:case P_ZERAR_GLOBAL:case P_LER_GLOBAL_INDICE:case P_GUARDAR_GLOBAL_INDICE:case P_EMPILHAR_GLOBAL_REGISTRO:case P_GUARDAR_GLOBAL_REGISTRO:return P_EFX_ESTADO;
    case P_IPC_PUBLICAR:case P_IPC_LOCALIZAR:case P_IPC_ENVIAR:case P_IPC_ENVIAR_HEX:case P_IPC_RECEBER:case P_IPC_RECEBER_HEX:case P_IPC_STATUS:case P_IPC_ORIGEM:case P_IPC_FECHAR:return P_EFX_IPC;
    default:return 0;}
}
static bool efeitos_verificar(compilador *c,const p_unidade *unidades){
    p_codigo *cod=c->codigo;unsigned n=cod->total_funcoes;
    uint8_t chamadas[P_FUNCOES]={0},usados[P_FUNCOES]={0};
    for(unsigned i=0;i<n;i++){
        unsigned fim=i+1<n?cod->funcoes[i+1].entrada:cod->entrada;
        for(unsigned j=cod->funcoes[i].entrada;j<fim;j++){
            const p_instrucao *ins=&cod->instrucoes[j];usados[i]|=(uint8_t)efeito_instrucao(ins->op);
            if(ins->op==P_CHAMAR&&ins->arg>=0&&(unsigned)ins->arg<n)chamadas[i]|=(uint8_t)(1u<<(unsigned)ins->arg);
        }
    }
    // Ponto fixo finito sobre os oito bits: inclui chamadas mútuas e recursão.
    for(unsigned volta=0;volta<n;volta++)for(unsigned i=0;i<n;i++)for(unsigned j=0;j<n;j++)
        if(chamadas[i]&(1u<<j))usados[i]|=usados[j]|cod->funcoes[j].efeitos_declarados;
    for(unsigned i=0;i<n;i++){
        p_funcao *f=&cod->funcoes[i];f->efeitos_reais=usados[i];
        unsigned falta=usados[i]&~f->efeitos_declarados;
        if(!f->efeitos_explicitos||!falta)continue; // compatibilidade com fontes VM antigas
        copiar_texto(c->erro_efeito,"EFX001: efeito(s) não declarado(s) em ",sizeof c->erro_efeito);
        unsigned k=(unsigned)comprimento(c->erro_efeito);
        copiar_texto(c->erro_efeito+k,f->nome,sizeof c->erro_efeito-k);k=(unsigned)comprimento(c->erro_efeito);
        copiar_texto(c->erro_efeito+k,": ",sizeof c->erro_efeito-k);
        bool primeiro=true;
        for(unsigned j=0;j<sizeof nomes_efeitos/sizeof *nomes_efeitos;j++)if(falta&nomes_efeitos[j].bit){
            k=(unsigned)comprimento(c->erro_efeito);if(!primeiro&&k+2<sizeof c->erro_efeito){c->erro_efeito[k++]=',';c->erro_efeito[k++]=' ';c->erro_efeito[k]=0;}
            copiar_texto(c->erro_efeito+k,nomes_efeitos[j].nome,sizeof c->erro_efeito-k);primeiro=false;
        }
        c->unidade=c->unidades_assinatura[i];c->inicio=unidades[c->unidade].fonte;c->p=c->assinaturas[i];erro(c,c->erro_efeito);
        return false;
    }
    return true;
}
static bool ler_tipo_assinatura(compilador *c,tipo_p *tipo,bool *logico,bool aceita_vazio,int *registro){
    const char *ini=c->p;char nome[24];if(!nome_ler(c,nome))return false;
    *registro=procurar_registro(c,nome);
    if(*registro>=0){*tipo=VAZIO;*logico=false;return true;}
    c->p=ini;return ler_tipo(c,tipo,logico,aceita_vazio);
}
static bool assinatura(compilador *c,bool primeira){
    espaco(c);const char *pos_assinatura=c->p;
    tipo_p retorno;bool logico;char nome[24];int reg_retorno;
    if(!ler_tipo_assinatura(c,&retorno,&logico,true,&reg_retorno))return false;
    int ref_retorno=refinamento_ler(c,retorno,logico);if(c->erro||!nome_ler(c,nome))return false;
    p_funcao *f;
    if(primeira){
        if(reservada(nome)||nativa_procurar(nome)||procurar_registro(c,nome)>=0||procurar_funcao(c,nome)>=0||procurar_global(c,nome,c->total_globais)||c->codigo->total_funcoes>=P_FUNCOES){erro(c,"Função repetida, reservada ou limite excedido");return false;}
        unsigned i=c->codigo->total_funcoes++;c->assinaturas[i]=pos_assinatura;c->unidades_assinatura[i]=(uint8_t)c->unidade;
        f=&c->codigo->funcoes[i];
        copiar_texto(f->nome,nome,sizeof f->nome);f->retorno=(uint8_t)retorno;f->retorno_logico=logico;f->registro_retorno=(uint8_t)(reg_retorno+1);f->refinamento_retorno=(uint8_t)(ref_retorno+1);
    }else{
        int ind=procurar_funcao(c,nome);if(ind<0){erro(c,"Assinatura de função ausente");return false;}
        f=&c->codigo->funcoes[ind];f->entrada=(uint16_t)c->codigo->tamanho;
        c->total_vars=c->celulas=c->escopo=0;c->proibir_alias=false;c->retorno=retorno;c->retorno_logico=logico;c->retorno_registro=(unsigned)(reg_retorno+1);c->retorno_refinamento=ref_retorno;
    }
    unsigned n=0,celulas=0;exigir(c,"(");
    if(!simbolo(c,")")){
        do{
            if(n>=P_PARAMS){erro(c,"Parâmetros demais");return false;}
            tipo_p t;bool l;int reg;
            if(!ler_tipo_assinatura(c,&t,&l,false,&reg))return false;
            int ref=refinamento_ler(c,t,l);if(c->erro||!nome_ler(c,nome))return false;
            unsigned tam=reg>=0?c->registros[reg].celulas:1;
            if(!tam||tam>P_CELULAS-celulas){erro(c,"Parâmetros excedem 64 células");return false;}
            celulas+=tam;
            if(primeira){f->tipos[n]=(uint8_t)t;f->registro_param[n]=(uint8_t)(reg+1);f->refinamento_param[n]=(uint8_t)(ref+1);if(l)f->logicos|=(uint8_t)(1u<<n);}
            else{simbolo_p *v=declarar(c,nome,t,tam,false);if(!v)return false;v->logico=l;v->registro=reg;v->refinamento=ref;debug_iniciar_var(c,v);}
            n++;
        }while(!c->erro&&simbolo(c,","));
        exigir(c,")");
    }
    bool explicito;unsigned mascara;
    if(!efeitos_ler(c,&explicito,&mascara))return false;
    if(primeira){f->parametros=(uint16_t)n;f->argumentos_celulas=(uint8_t)celulas;f->efeitos_explicitos=explicito;f->efeitos_declarados=(uint8_t)mascara;}
    return !c->erro;
}
static int modelo_buscar(const compilador *c,const char *nome){
    for(unsigned i=0;i<c->modelos_n;i++)if(!strcmp(modelos[i].nome,nome))return (int)i;
    return -1;
}
static int estado_buscar(const modelo_p *m,const char *nome){
    for(unsigned i=0;i<m->n;i++)if(!strcmp(m->estados[i],nome))return (int)i;
    return -1;
}
static unsigned estado_ler_modelo(compilador *c,const modelo_p *m){
    char n[24];if(!nome_ler(c,n))return 0;
    int i=estado_buscar(m,n);
    if(i<0){erro(c,"MODV002: estado não declarado no modelo");return 0;}
    return (unsigned)i;
}
static uint64_t estados_todos(const modelo_p *m){return m->n==64?UINT64_MAX:(1ull<<m->n)-1ull;}
static uint64_t modelo_cond_ou(compilador *c,modelo_p *m,unsigned prof);
static uint64_t modelo_cond_atom(compilador *c,modelo_p *m,unsigned prof){
    if(c->erro)return 0;
    if(prof>32){erro(c,"MODV002: condição profunda demais");return 0;}
    if(simbolo(c,"!")||palavra(c,"nao")||palavra(c,"NAO"))return estados_todos(m)^modelo_cond_atom(c,m,prof+1);
    if(simbolo(c,"(")){uint64_t r=modelo_cond_ou(c,m,prof+1);exigir(c,")");return r;}
    if(palavra(c,"verdadeiro"))return estados_todos(m);
    if(palavra(c,"falso"))return 0;
    if(!palavra(c,"estado")){erro(c,"MODV002: condição exige estado, verdadeiro ou falso");return 0;}
    bool diferente=simbolo(c,"!=");
    if(!diferente&&!simbolo(c,"==")){erro(c,"MODV002: compare estado com == ou !=");return 0;}
    uint64_t bit=1ull<<estado_ler_modelo(c,m);
    return diferente?estados_todos(m)^bit:bit;
}
static uint64_t modelo_cond_e(compilador *c,modelo_p *m,unsigned prof){
    uint64_t r=modelo_cond_atom(c,m,prof);
    while(!c->erro&&(simbolo(c,"&&")||palavra(c,"e")||palavra(c,"E")))r&=modelo_cond_atom(c,m,prof);
    return r;
}
static uint64_t modelo_cond_ou(compilador *c,modelo_p *m,unsigned prof){
    uint64_t r=modelo_cond_e(c,m,prof);
    while(!c->erro&&(simbolo(c,"||")||palavra(c,"ou")||palavra(c,"OU")))r|=modelo_cond_e(c,m,prof);
    return r;
}
static bool modelo_definir(compilador *c){
    char nome[24];if(!nome_ler(c,nome))return false;
    if(reservada(nome)||modelo_buscar(c,nome)>=0||c->modelos_n>=P_MODELOS_MAX){erro(c,"MODV002: modelo duplicado, reservado ou limite de oito");return false;}
    modelo_p *m=&modelos[c->modelos_n++];memset(m,0,sizeof *m);copiar_texto(m->nome,nome,sizeof m->nome);m->inicial=-1;m->permitidos=UINT64_MAX;
    exigir(c,"{");bool fechou_estados=false;
    while(!c->erro&&!simbolo(c,"}")){
        if(palavra(c,"estado")){
            char e[24];if(!nome_ler(c,e))return false;
            if(fechou_estados||m->n>=P_ESTADOS_MAX||estado_buscar(m,e)>=0||reservada(e)){erro(c,"MODV002: estados primeiro, não repetidos, limite de 64");return false;}
            copiar_texto(m->estados[m->n++],e,sizeof m->estados[0]);
        }else{
            fechou_estados=true;
            if(palavra(c,"inicio")){
                if(m->inicial>=0){erro(c,"MODV002: estado inicial repetido");return false;}m->inicial=(int)estado_ler_modelo(c,m);
            }else if(palavra(c,"transicao")){
                if(m->nt>=P_TRANSICOES_MAX){erro(c,"MODV002: limite de 256 transições");return false;}
                unsigned a=estado_ler_modelo(c,m);exigir(c,"->");unsigned z=estado_ler_modelo(c,m);
                bool habilitada=true;
                if(palavra(c,"quando"))habilitada=(modelo_cond_ou(c,m,0)&(1ull<<a))!=0;
                m->transicoes[m->nt++]=(transicao_p){(uint8_t)a,(uint8_t)z,habilitada};
            }else if(palavra(c,"invariante")){m->permitidos&=modelo_cond_ou(c,m,0);m->invariante=true;}
            else {erro(c,"MODV002: esperado estado, inicio, transicao ou invariante");return false;}
        }
        exigir(c,";");
    }
    if(!m->n||m->inicial<0)erro(c,"MODV002: modelo exige estados e início");
    return !c->erro;
}
static void modelo_msg_acrescentar(compilador *c,const char *s){
    unsigned k=(unsigned)comprimento(c->erro_modelo);
    if(k+1<sizeof c->erro_modelo)copiar_texto(c->erro_modelo+k,s,sizeof c->erro_modelo-k);
}
static bool modelo_verificar(compilador *c){
    char nome[24];if(!nome_ler(c,nome))return false;exigir(c,";");
    int idx=modelo_buscar(c,nome);
    if(idx<0||!modelos[idx].invariante){erro(c,"MODV002: verificar exige modelo declarado e invariante");return false;}
    modelo_p *m=&modelos[idx];if(m->verificado)return true;
    uint8_t fila[P_ESTADOS_MAX];int8_t pai[P_ESTADOS_MAX];
    for(unsigned k=0;k<P_ESTADOS_MAX;k++)pai[k]=-2;
    unsigned ini=0,fim=0;fila[fim++]=(uint8_t)m->inicial;pai[m->inicial]=-1;
    while(ini<fim){
        unsigned e=fila[ini++];
        if(!(m->permitidos&(1ull<<e))){
            uint8_t caminho[P_ESTADOS_MAX];unsigned n=0;
            for(int a=(int)e;a>=0;a=pai[a])caminho[n++]=(uint8_t)a;
            copiar_texto(c->erro_modelo,"MODV001: ",sizeof c->erro_modelo);modelo_msg_acrescentar(c,m->nome);modelo_msg_acrescentar(c,": ");
            if(c->mostrar){brsh_escrever("MODELO [FALHOU]: ");brsh_escrever(m->nome);brsh_escrever(" | contraexemplo mínimo: ");}
            for(unsigned a=n;a>0;a--){
                const char *estado=m->estados[caminho[a-1]];modelo_msg_acrescentar(c,estado);
                if(a>1)modelo_msg_acrescentar(c," -> ");
                if(c->mostrar){brsh_escrever(estado);if(a>1)brsh_escrever(" -> ");}
            }
            if(c->mostrar)brsh_linha("");
            erro(c,c->erro_modelo);return false;
        }
        for(unsigned k=0;k<m->nt;k++){
            const transicao_p *t=&m->transicoes[k];
            if(t->habilitada&&t->origem==e&&pai[t->destino]==-2){pai[t->destino]=(int8_t)e;fila[fim++]=t->destino;}
        }
    }
    m->verificado=true;
    unsigned i=c->codigo->total_modelos++;
    copiar_texto(c->codigo->modelos[i].nome,m->nome,sizeof c->codigo->modelos[i].nome);
    c->codigo->modelos[i].alcancaveis=(uint8_t)fim;c->codigo->modelos[i].total=(uint8_t)m->n;
    return true;
}
static bool pular_modelo(compilador *c,bool definir){
    char nome[24];if(!nome_ler(c,nome))return false;
    if(definir)pular_bloco(c);else exigir(c,";");
    return !c->erro;
}
static bool compilar_teste(compilador *c){
    if(!palavra(c,"test")){erro(c,"BLOOD001: esperado test após blood");return false;}
    char nome[24];if(!nome_ler(c,nome))return false;
    if(c->codigo->total_testes>=P_TESTES_MAX){erro(c,"BLOOD001: limite de oito testes");return false;}
    for(unsigned i=0;i<c->codigo->total_testes;i++)if(!strcmp(c->codigo->testes[i].nome,nome)){erro(c,"BLOOD001: teste repetido");return false;}
    unsigned i=c->codigo->total_testes++;
    copiar_texto(c->codigo->testes[i].nome,nome,sizeof c->codigo->testes[i].nome);
    c->total_vars=c->celulas=c->escopo=0;c->proibir_alias=false;c->em_teste=true;
    emitir(c,P_TESTE_INICIO,(int32_t)i);bloco(c);
    c->em_teste=false;c->codigo->testes[i].fim=c->codigo->tamanho;emitir(c,P_TESTE_FIM,(int32_t)i);
    return !c->erro;
}
/* A resolução BRFS é feita antes da compilação. Esta etapa apenas consome
 * diretivas iniciais já validadas e compila unidades em ordem de dependência. */
static void ignorar_usos(compilador *c,bool permitir){
    while(!c->erro&&palavra(c,"usar")){
        if(!permitir){erro(c,"usar exige resolução de módulo BRFS");return;}
        exigir(c,"\"");if(c->erro)return;
        while(*c->p&&*c->p!='"'&&*c->p!='\n'&&*c->p!='\r')c->p++;
        if(*c->p!='"'){erro(c,"Caminho de módulo não fechado");return;}
        c->p++;(void)simbolo(c,";");
    }
}
static void selecionar_unidade(compilador *c,const p_unidade *u,unsigned i){
    c->p=c->inicio=u->fonte;c->unidade=i;
}
/* Escalares globais das dependências e fonte principal: pré-declaração sem código e
 * inicialização em ordem antes dos testes e de inicio(). */
static bool global_topo(compilador *c,bool primeira){
    espaco(c);const char *ini=c->p;
    if(!primeira){
        for(unsigned i=0;i<c->total_globais;i++)if(c->global_unidade[i]==c->unidade&&c->global_inicio[i]==ini){c->p=c->global_fim[i];return true;}
        return false;
    }
    bool constante=palavra(c,"constante"),logico=false;tipo_p tipo;int reg=-1;
    if(palavra(c,"inteiro"))tipo=INTEIRO;
    else if(palavra(c,"real"))tipo=REAL;
    else if(palavra(c,"cadeia")||palavra(c,"texto"))tipo=TEXTO;
    else if(palavra(c,"logico")){tipo=INTEIRO;logico=true;}
    else{
        espaco(c);const char *a=c->p;unsigned n=0;while(letra(c->p[n])||digito(c->p[n]))n++;
        char tipo_nome[24];
        if(n&&n<sizeof tipo_nome){memcpy(tipo_nome,a,n);tipo_nome[n]=0;reg=procurar_registro(c,tipo_nome);}
        if(reg<0){c->p=ini;if(constante)erro(c,"GLO001: tipo global esperado");return constante;}
        c->p=a+n;tipo=VAZIO;
        if(constante){erro(c,"GLO001: registro global constante não suportado");return true;}
    }
    int ref=reg>=0?-1:refinamento_ler(c,tipo,logico);char nome[24];if(c->erro||!nome_ler(c,nome))return true;
    bool vetor=simbolo(c,"[");unsigned n=1,colunas=0;
    if(vetor){
        n=numero(c);exigir(c,"]");
        if(simbolo(c,"[")){
            colunas=numero(c);exigir(c,"]");
            if(!n||!colunas||n>P_CELULAS||colunas>P_CELULAS/n){erro(c,"GLO001: matriz global excede 64 células");return true;}
            n*=colunas;
            if(simbolo(c,"[")){erro(c,"GLO001: matriz global de até duas dimensões");return true;}
        }
        if(!n||n>P_CELULAS||constante||ref>=0){erro(c,"GLO001: vetor global exige 1 a 64 células mutáveis sem refinamento");return true;}
    }
    if(reg>=0){unsigned passo=c->registros[reg].celulas;if(!passo||n>P_CELULAS/passo){erro(c,"GLO001: registro global excede 64 células");return true;}n*=passo;}
    if(c->total_globais>=P_GLOBAIS_MAX||reservada(nome)||nativa_procurar(nome)||procurar_registro(c,nome)>=0||procurar_funcao(c,nome)>=0||procurar_global(c,nome,c->total_globais)){
        erro(c,"GLO001: global repetida, reservada ou limite");return true;
    }
    unsigned i=c->total_globais++;simbolo_p *s=&c->globais[i];memset(s,0,sizeof *s);
    copiar_texto(s->nome,nome,sizeof s->nome);s->tipo=tipo;s->global=true;s->base=i;s->comprimento=n;s->colunas=colunas;s->vetor=vetor;
    s->registro=reg;s->refinamento=ref;s->origem_emprestimo=-1;s->constante=constante;s->logico=logico;
    c->global_inicio[i]=ini;c->global_valor[i]=0;c->global_fonte[i]=c->inicio;c->global_unidade[i]=(uint8_t)c->unidade;
    if(simbolo(c,"=")){
        if(vetor||reg>=0){erro(c,"GLO001: inicialize agregado global por campo ou índice");return true;}
        c->global_valor[i]=c->p;
        while(*c->p&&!c->erro){
            espaco(c);if(*c->p==';')break;if(!*c->p)break;
            if(*c->p=='"'){
                c->p++;while(*c->p&&*c->p!='"'){if(*c->p=='\\'&&c->p[1])c->p++;c->p++;}
                if(*c->p!='"'){erro(c,"GLO001: cadeia global não fechada");break;}c->p++;
            }else c->p++;
        }
    }else if(constante||ref>=0){erro(c,"GLO001: global constante/refinada exige inicialização");return true;}
    exigir(c,";");c->global_fim[i]=c->p;return true;
}
static void globais_inicializar(compilador *c){
    const char *retomar=c->p,*fonte=c->inicio;unsigned unidade=c->unidade;c->em_global_init=true;c->codigo->total_globais=c->total_globais;
    for(unsigned i=0;i<c->total_globais&&!c->erro;i++){
        simbolo_p *s=&c->globais[i];c->globais_visiveis=i;c->p=c->global_valor[i]?c->global_valor[i]:c->global_inicio[i];
        c->inicio=c->global_fonte[i];c->unidade=c->global_unidade[i];
        unsigned inicio=c->codigo->tamanho;
        if(s->vetor||s->registro>=0)emitir(c,P_ZERAR_GLOBAL,(int32_t)i);
        else{
            if(c->global_valor[i]){exigir_tipo(c,expressao(c),s->tipo);exigir(c,";");if(c->p!=c->global_fim[i]&&!c->erro)erro(c,"GLO001: inicializador inválido");}
            else emitir(c,P_VALOR,0);
            guardar_refinamento(c,s,inicio);if(s->logico)emitir(c,P_BOOL,0);
            emitir(c,P_GUARDAR_GLOBAL,(int32_t)i);
        }
        p_debug_var *d=&c->codigo->globais[i];copiar_texto(d->nome,s->nome,sizeof d->nome);d->base=(uint8_t)i;d->tipo=(uint8_t)s->tipo;d->n=(uint8_t)s->comprimento;d->movido=UINT16_MAX;d->colunas=(uint8_t)s->colunas;d->flags=(s->logico?P_DEP_LOGICO:0)|(s->constante?P_DEP_CONST:0)|(s->vetor?P_DEP_VETOR:0)|(s->registro>=0?P_DEP_REGISTRO:0);
        c->codigo->global_colunas[i]=(uint8_t)(s->registro>=0?0:s->colunas);
    }
    c->globais_visiveis=c->total_globais;c->em_global_init=false;if(!c->erro){c->p=retomar;c->inicio=fonte;c->unidade=unidade;}
}
bool p_compilar_unidades(p_codigo *codigo,const p_unidade *unidades,unsigned total,p_diagnostico *d,bool mostrar,bool permitir_usar){
    if(d)memset(d,0,sizeof *d);
    if(!codigo||!unidades||!total||total>P_UNIDADES_MAX)return false;
    for(unsigned i=0;i<total;i++)if(!unidades[i].fonte)return false;
    memset(codigo,0,sizeof *codigo);codigo->texto_usado=1;codigo->total_unidades=total;
    for(unsigned i=0;i<total;i++)copiar_texto(codigo->unidades[i],unidades[i].nome?unidades[i].nome:"",sizeof codigo->unidades[i]);
    compilador c={.codigo=codigo,.mostrar=mostrar};
    // Registros e assinaturas de todas as unidades são declarados antes da emissão.
    for(unsigned i=0;i<total&&!c.erro;i++){
        selecionar_unidade(&c,&unidades[i],i);ignorar_usos(&c,permitir_usar);
        while(!c.erro){
            if(palavra(&c,"modelo")){if(!pular_modelo(&c,true))break;}
            else if(palavra(&c,"verificar")){if(!pular_modelo(&c,false))break;}
            else if(palavra(&c,"registro")){if(!registro_ler(&c,true))break;}
            else if(palavra(&c,"funcao")){if(!assinatura(&c,true))break;pular_bloco(&c);}
            else if(global_topo(&c,true)){}
            else break;
        }
        if(i+1<total&&!c.erro){espaco(&c);if(*c.p)erro(&c,"Módulo deve conter declarações, registros e funções (sem inicio ou blood test)");}
    }
    c.globais_visiveis=c.total_globais;
    for(unsigned i=0;i<total&&!c.erro;i++){
        selecionar_unidade(&c,&unidades[i],i);ignorar_usos(&c,permitir_usar);
        while(!c.erro){
            if(palavra(&c,"modelo")){if(!modelo_definir(&c))break;}
            else if(palavra(&c,"verificar")){if(!modelo_verificar(&c))break;}
            else if(palavra(&c,"registro")){if(!registro_ler(&c,false))break;}
            else if(palavra(&c,"funcao")){if(!assinatura(&c,false))break;bloco(&c);if(c.retorno_registro)emitir(&c,P_FALHA_RETORNO,0);else if(c.retorno_refinamento>=0)emitir(&c,P_FALHA_RETORNO_REFINADO,0);else{emitir(&c,P_VALOR,0);emitir(&c,P_RETORNAR,0);}debug_fechar_vars(&c,0);}
            else if(global_topo(&c,false)){}
            else break;
        }
        if(i+1<total){if(!c.erro){espaco(&c);if(*c.p)erro(&c,"Módulo deve conter declarações, registros e funções (sem inicio ou blood test)");}continue;}
        c.total_vars=c.celulas=c.escopo=0;c.proibir_alias=false;c.retorno=INTEIRO;c.retorno_logico=false;c.retorno_registro=0;c.retorno_refinamento=-1;
        codigo->entrada=codigo->tamanho;
        globais_inicializar(&c);
        for(unsigned m=0;m<codigo->total_modelos;m++)emitir(&c,P_MODELO_RELATORIO,(int32_t)m);
        while(!c.erro&&palavra(&c,"blood"))if(!compilar_teste(&c))break;
        if(codigo->total_testes)emitir(&c,P_TESTE_RESUMO,0);
        c.total_vars=c.celulas=0;
        if(!c.erro&&!palavra(&c,"inicio"))erro(&c,"Esperado inicio()");
        if(!c.erro){exigir(&c,"(");exigir(&c,")");bloco(&c);
            espaco(&c);if(*c.p)erro(&c,"Conteúdo após o programa");
            emitir(&c,P_VALOR,0);emitir(&c,P_RETORNAR,0);}
    }
    if(!c.erro)efeitos_verificar(&c,unidades);
    if(d)d->verificado=true;
    if(c.erro){
        uint16_t l,k;posicao(&c,c.pos_erro,&l,&k);
        const char *arquivo=codigo->unidades[c.unidade];
        if(d){
            d->erro=true;d->linha=l;d->coluna=k;d->pos=(uint32_t)(c.pos_erro-c.inicio);
            copiar_texto(d->arquivo,arquivo,sizeof d->arquivo);
            copiar_texto(d->mensagem,c.erro,sizeof d->mensagem);
            if(c.esperado){unsigned n=(unsigned)comprimento(d->mensagem);if(n+3<sizeof d->mensagem){
                d->mensagem[n++]=' ';d->mensagem[n++]='\'';copiar_texto(d->mensagem+n,c.esperado,sizeof d->mensagem-n-1);
                n=(unsigned)comprimento(d->mensagem);d->mensagem[n++]='\'';d->mensagem[n]=0;
            }}
        }
        if(mostrar){
            brsh_escrever("Compilação P: ");brsh_escrever(c.erro);
            if(c.esperado){brsh_escrever(" '");brsh_escrever(c.esperado);brsh_escrever("'");}
            brsh_escrever(" (linha ");brsh_numero(l);brsh_escrever(", coluna ");brsh_numero(k);
            if(total>1&&*arquivo){brsh_escrever(", arquivo ");brsh_escrever(arquivo);}
            brsh_linha(")");
        }
        return false;
    }
    if(d)copiar_texto(d->mensagem,"Sem erros na compilação P (VM nativa)",sizeof d->mensagem);
    return true;
}
bool p_compilar_detalhado(p_codigo *codigo,const char *fonte,p_diagnostico *d,bool mostrar){
    p_unidade u={"",fonte};return p_compilar_unidades(codigo,&u,1,d,mostrar,false);
}
bool p_compilar(p_codigo *codigo,const char *fonte){return p_compilar_detalhado(codigo,fonte,0,true);}
