#include "p_interno.h"
#include "brsh.h"

// Compilador de descida recursiva: produz bytecode e resolve chamadas no fim.
typedef enum {INTEIRO,TEXTO} tipo_p;
typedef struct {char nome[24];tipo_p tipo;unsigned base,comprimento;bool vetor,constante,logico;} simbolo_p;
typedef struct {char nome[24];unsigned instrucao,argumentos;} chamada_p;
typedef struct {unsigned inicio,primeiro_pare;} laco_p;
typedef struct {
    p_codigo *codigo;const char *p,*inicio,*pos_erro,*erro,*esperado;
    simbolo_p vars[P_VARS];unsigned total_vars,celulas,prof;
    chamada_p chamadas[64];unsigned total_chamadas;
    laco_p lacos[8];unsigned total_lacos;
    unsigned pares[64],total_pares;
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
    const char *palavras[]={"inicio","funcao","inteiro","texto","cadeia","logico","constante","exibir","retorne","retorno","se","senao","enquanto","sempre","para","de","ate","pare","continue","verdadeiro","falso","e","ou","nao"};
    for(unsigned i=0;i<sizeof palavras/sizeof palavras[0];i++)if(!strcmp(n,palavras[i]))return true;
    return false;
}
static bool nome_ler(compilador *c,char *nome){
    espaco(c);unsigned n=0;if(!letra(*c->p)){erro(c,"Identificador esperado");return false;}
    while(letra(*c->p)||digito(*c->p)){if(n>=23){erro(c,"Identificador longo");return false;}nome[n++]=*c->p++;}nome[n]=0;return true;
}
static simbolo_p *procurar(compilador *c,const char *nome){for(unsigned i=c->total_vars;i>0;i--)if(!strcmp(c->vars[i-1].nome,nome))return &c->vars[i-1];return 0;}
static int procurar_funcao(compilador *c,const char *nome){
    for(unsigned i=0;i<c->codigo->total_funcoes;i++)if(!strcmp(c->codigo->funcoes[i].nome,nome))return (int)i;
    return -1;
}
static simbolo_p *declarar(compilador *c,const char *nome,tipo_p tipo,unsigned n,bool vetor){
    if(reservada(nome)){erro(c,"Identificador reservado");return 0;}
    if(procurar(c,nome)){erro(c,"Variável repetida");return 0;}
    if(!n||n>P_CELULAS-c->celulas||c->total_vars>=P_VARS){erro(c,"Limite de variáveis locais excedido");return 0;}
    simbolo_p *s=&c->vars[c->total_vars++];copiar_texto(s->nome,nome,sizeof s->nome);
    s->tipo=tipo;s->base=c->celulas;s->comprimento=n;s->vetor=vetor;s->constante=s->logico=false;c->celulas+=n;return s;
}
static uint32_t emitir(compilador *c,p_operacao op,int32_t a){
    if(c->erro)return 0;
    if(c->codigo->tamanho>=P_COD_MAX){erro(c,"Programa grande demais");return 0;}
    unsigned i=c->codigo->tamanho++;p_instrucao *b=&c->codigo->instrucoes[i];b->op=op;b->arg=a;
    posicao(c,c->p,&b->linha,&b->coluna);return i;
}
static void corrigir(compilador *c,unsigned i,unsigned alvo){if(!c->erro&&i<c->codigo->tamanho)c->codigo->instrucoes[i].arg=(int32_t)alvo;}
static uint32_t numero(compilador *c){
    espaco(c);uint32_t n=0;if(!digito(*c->p)){erro(c,"Número inteiro esperado");return 0;}
    while(digito(*c->p)){uint32_t d=(uint32_t)(*c->p++-'0');if(n>(2147483647u-d)/10){erro(c,"Inteiro fora do limite");break;}n=n*10+d;}return n;
}
static void exigir_tipo(compilador *c,tipo_p recebido,tipo_p esperado){
    if(recebido!=esperado)erro(c,esperado==INTEIRO?"Expressão inteira esperada":"Expressão de texto esperada");
}
static int32_t vetor_arg(const simbolo_p *s){return (int32_t)((s->base<<8)|s->comprimento);}
static tipo_p expressao(compilador *c);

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
static void chamada(compilador *c,const char *nome){
    unsigned n=0;
    if(!simbolo(c,")")){
        do{
            if(n==P_PARAMS){erro(c,"Argumentos demais");return;}
            exigir_tipo(c,expressao(c),INTEIRO);n++;
        }while(!c->erro&&simbolo(c,","));
        exigir(c,")");
    }
    if(c->erro)return;
    if(c->total_chamadas>=sizeof c->chamadas/sizeof c->chamadas[0]){erro(c,"Limite de chamadas no código");return;}
    chamada_p *fix=&c->chamadas[c->total_chamadas++];copiar_texto(fix->nome,nome,sizeof fix->nome);fix->argumentos=n;fix->instrucao=emitir(c,P_CHAMAR,0);
}
static tipo_p fator(compilador *c){
    if(c->erro)return INTEIRO;
    if(++c->prof>16){erro(c,"Expressão profunda demais");c->prof--;return INTEIRO;}
    tipo_p t=INTEIRO;espaco(c);
    if(simbolo(c,"-")){exigir_tipo(c,fator(c),INTEIRO);emitir(c,P_NEGAR,0);}
    else if(simbolo(c,"!")||palavra(c,"nao")||palavra(c,"NAO")){exigir_tipo(c,fator(c),INTEIRO);emitir(c,P_NAO,0);}
    else if(simbolo(c,"(")){t=expressao(c);exigir(c,")");}
    else if(simbolo(c,"\"")){unsigned i=literal_texto(c);emitir(c,P_VALOR,(int32_t)i);t=TEXTO;}
    else if(digito(*c->p))emitir(c,P_VALOR,(int32_t)numero(c));
    else if(palavra(c,"verdadeiro"))emitir(c,P_VALOR,1);
    else if(palavra(c,"falso"))emitir(c,P_VALOR,0);
    else{
        char nome[24];
        if(nome_ler(c,nome)){
            if(simbolo(c,"("))chamada(c,nome);
            else{
                simbolo_p *s=procurar(c,nome);
                if(!s)erro(c,"Variável não declarada");
                else if(s->vetor){
                    exigir(c,"[");exigir_tipo(c,expressao(c),INTEIRO);exigir(c,"]");emitir(c,P_LER_VETOR,vetor_arg(s));
                }else{t=s->tipo;emitir(c,P_LER,(int32_t)s->base);}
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
        exigir_tipo(c,t,INTEIRO);exigir_tipo(c,fator(c),INTEIRO);emitir(c,op,0);t=INTEIRO;
    }return t;
}
static tipo_p soma(compilador *c){
    tipo_p t=termo(c);
    while(!c->erro){
        p_operacao op;if(simbolo(c,"+"))op=P_SOMAR;else if(simbolo(c,"-"))op=P_SUBTRAIR;else break;
        exigir_tipo(c,t,INTEIRO);exigir_tipo(c,termo(c),INTEIRO);emitir(c,op,0);t=INTEIRO;
    }return t;
}
static tipo_p comparacao(compilador *c){
    tipo_p t=soma(c);p_operacao op;
    if(simbolo(c,"=="))op=P_IGUAL;else if(simbolo(c,"!="))op=P_DIFERENTE;else if(simbolo(c,"<="))op=P_MENOR_IGUAL;else if(simbolo(c,">="))op=P_MAIOR_IGUAL;else if(simbolo(c,"<"))op=P_MENOR;else if(simbolo(c,">"))op=P_MAIOR;else return t;
    tipo_p b=soma(c);
    if(t==TEXTO&&(op==P_IGUAL||op==P_DIFERENTE)){exigir_tipo(c,b,TEXTO);op=op==P_IGUAL?P_TEXTO_IGUAL:P_TEXTO_DIFERENTE;}
    else{exigir_tipo(c,t,INTEIRO);exigir_tipo(c,b,INTEIRO);}
    emitir(c,op,0);return INTEIRO;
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
static void declarar_comando(compilador *c,tipo_p tipo,bool constante,bool logico){
    char nome[24];if(!nome_ler(c,nome))return;
    bool vetor=simbolo(c,"[");unsigned n=1;
    if(vetor){if(tipo!=INTEIRO){erro(c,"Vetor deve ser de inteiros");return;}n=numero(c);exigir(c,"]");}
    simbolo_p *s=declarar(c,nome,tipo,n,vetor);if(!s||c->erro)return;
    s->constante=constante;s->logico=logico;
    if(constante&&vetor){erro(c,"Constante vetorial ainda não suportada");return;}
    if(vetor){
        emitir(c,P_ZERAR,vetor_arg(s));
        if(simbolo(c,"=")){erro(c,"Inicialize o vetor por índices");return;}
    }else{
        if(simbolo(c,"=")){
            // O próprio nome ainda não está disponível no inicializador.
            c->total_vars--;
            tipo_p recebido=expressao(c);
            c->total_vars++;
            exigir_tipo(c,recebido,tipo);
        }else if(constante){erro(c,"Constante exige inicialização");return;}else emitir(c,P_VALOR,0);
        if(logico)emitir(c,P_BOOL,0);
        emitir(c,P_GUARDAR,(int32_t)s->base);
    }
    exigir(c,";");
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
    if(s->constante){erro(c,"Constante não pode ser alterada");return;}
    if(s->vetor){exigir(c,"[");exigir_tipo(c,expressao(c),INTEIRO);exigir(c,"]");exigir(c,"=");
        exigir_tipo(c,expressao(c),s->tipo);if(s->logico)emitir(c,P_BOOL,0);emitir(c,P_GUARDAR_VETOR,vetor_arg(s));return;}
    p_operacao op=P_VALOR;bool uni=false;
    if(simbolo(c,"++")){op=P_SOMAR;uni=true;}else if(simbolo(c,"--")){op=P_SUBTRAIR;uni=true;}
    else if(simbolo(c,"+="))op=P_SOMAR;else if(simbolo(c,"-="))op=P_SUBTRAIR;
    else if(simbolo(c,"*="))op=P_MULTIPLICAR;else if(simbolo(c,"/="))op=P_DIVIDIR;
    else if(simbolo(c,"%="))op=P_RESTO;
    else exigir(c,"=");
    if(op!=P_VALOR){exigir_tipo(c,s->tipo,INTEIRO);emitir(c,P_LER,(int32_t)s->base);}
    if(uni)emitir(c,P_VALOR,1);else exigir_tipo(c,expressao(c),s->tipo);
    if(op!=P_VALOR)emitir(c,op,0);
    if(s->logico)emitir(c,P_BOOL,0);
    emitir(c,P_GUARDAR,(int32_t)s->base);
}
static void para(compilador *c){
    if(c->total_lacos>=sizeof c->lacos/sizeof c->lacos[0]){erro(c,"Laços profundos demais");return;}
    unsigned vars=c->total_vars,celulas=c->celulas,primeiro=c->total_pares;
    exigir(c,"(");bool nova=palavra(c,"inteiro");char nome[24];
    if(!nome_ler(c,nome))return;
    simbolo_p *v=nova?declarar(c,nome,INTEIRO,1,false):procurar(c,nome);
    if(!v||v->constante||v->vetor||v->logico||v->tipo!=INTEIRO){erro(c,"PARA exige variável inteira mutável");return;}
    unsigned inicio,teste,corpo,incremento;
    if(palavra(c,"de")||palavra(c,"DE")){
        exigir_tipo(c,expressao(c),INTEIRO);emitir(c,P_GUARDAR,(int32_t)v->base);
        if(!palavra(c,"ate")&&!palavra(c,"ATE")){erro(c,"Esperado ate");return;}
        if(c->celulas>=P_CELULAS){erro(c,"Limite de variáveis locais excedido");return;}
        unsigned limite=c->celulas++;
        exigir_tipo(c,expressao(c),INTEIRO);emitir(c,P_GUARDAR,(int32_t)limite);exigir(c,")");
        inicio=c->codigo->tamanho;emitir(c,P_LER,(int32_t)v->base);emitir(c,P_LER,(int32_t)limite);
        emitir(c,P_MENOR_IGUAL,0);teste=emitir(c,P_SALTO_FALSO,0);corpo=emitir(c,P_SALTO,0);
        incremento=c->codigo->tamanho;emitir(c,P_LER,(int32_t)v->base);emitir(c,P_LER,(int32_t)limite);
        emitir(c,P_MAIOR_IGUAL,0);unsigned fim_inc=emitir(c,P_SALTO_VERDADE,0);
        emitir(c,P_LER,(int32_t)v->base);emitir(c,P_VALOR,1);emitir(c,P_SOMAR,0);emitir(c,P_GUARDAR,(int32_t)v->base);emitir(c,P_SALTO,(int32_t)inicio);
        corrigir(c,corpo,c->codigo->tamanho);c->lacos[c->total_lacos++]=(laco_p){incremento,primeiro};
        bloco(c);emitir(c,P_SALTO,(int32_t)incremento);unsigned fim=c->codigo->tamanho;
        corrigir(c,teste,fim);corrigir(c,fim_inc,fim);finalizar_laco(c,primeiro,fim);
    }else{
        exigir(c,"=");exigir_tipo(c,expressao(c),INTEIRO);emitir(c,P_GUARDAR,(int32_t)v->base);exigir(c,";");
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
    c->total_vars=vars;c->celulas=celulas;
}
static void comando(compilador *c){
    if(palavra(c,"constante")){
        if(palavra(c,"inteiro"))declarar_comando(c,INTEIRO,true,false);
        else if(palavra(c,"logico"))declarar_comando(c,INTEIRO,true,true);
        else if(palavra(c,"texto")||palavra(c,"cadeia"))declarar_comando(c,TEXTO,true,false);
        else erro(c,"Tipo de constante não suportado");
    }
    else if(palavra(c,"inteiro"))declarar_comando(c,INTEIRO,false,false);
    else if(palavra(c,"logico"))declarar_comando(c,INTEIRO,false,true);
    else if(palavra(c,"texto")||palavra(c,"cadeia"))declarar_comando(c,TEXTO,false,false);
    else if(palavra(c,"exibir")){
        exigir(c,"(");tipo_p t=expressao(c);emitir(c,t==TEXTO?P_EXIBIR_TEXTO:P_EXIBIR,0);exigir(c,")");exigir(c,";");
    }else if(palavra(c,"retorne")||palavra(c,"retorno")){
        exigir_tipo(c,expressao(c),INTEIRO);emitir(c,P_RETORNAR,0);exigir(c,";");
    }else if(palavra(c,"enquanto"))enquanto(c);
    else if(palavra(c,"sempre"))sempre(c);
    else if(palavra(c,"para"))para(c);
    else if(palavra(c,"se"))condicional(c);
    else if(palavra(c,"pare")){
        if(!c->total_lacos||c->total_pares==64){erro(c,"Pare fora de um laço ou limite excedido");return;}
        c->pares[c->total_pares++]=emitir(c,P_SALTO,0);exigir(c,";");
    }else if(palavra(c,"continue")){
        if(!c->total_lacos){erro(c,"Continue fora de um laço");return;}
        emitir(c,P_SALTO,(int32_t)c->lacos[c->total_lacos-1].inicio);exigir(c,";");
    }else{
        char nome[24];if(!nome_ler(c,nome))return;
        if(simbolo(c,"(")){chamada(c,nome);emitir(c,P_DESCARTAR,0);exigir(c,";");return;}
        simbolo_p *s=procurar(c,nome);if(!s){erro(c,"Comando ou variável desconhecida");return;}
        atribuicao(c,s);exigir(c,";");
    }
}
static void bloco(compilador *c){
    if(++c->prof>16){erro(c,"Bloco profundo demais");c->prof--;return;}
    unsigned vars=c->total_vars,celulas=c->celulas;
    exigir(c,"{");
    while(!c->erro&&!simbolo(c,"}")){espaco(c);if(!*c->p){erro(c,"Bloco não fechado");break;}comando(c);}
    c->total_vars=vars;c->celulas=celulas;c->prof--;
}
static void funcao(compilador *c){
    if(!palavra(c,"inteiro")){erro(c,"Esperado tipo de retorno inteiro");return;}
    char nome[24];if(!nome_ler(c,nome))return;
    if(reservada(nome)||procurar_funcao(c,nome)>=0||c->codigo->total_funcoes>=P_FUNCOES){erro(c,"Função repetida, reservada ou limite excedido");return;}
    p_funcao *f=&c->codigo->funcoes[c->codigo->total_funcoes++];
    copiar_texto(f->nome,nome,sizeof f->nome);f->entrada=(uint16_t)c->codigo->tamanho;f->parametros=0;
    c->total_vars=c->celulas=0;exigir(c,"(");
    if(!simbolo(c,")")){
        do{
            if(f->parametros>=P_PARAMS){erro(c,"Parâmetros demais");return;}
            if(!palavra(c,"inteiro")){erro(c,"Parâmetro deve ser inteiro");return;}
            if(!nome_ler(c,nome)||!declarar(c,nome,INTEIRO,1,false))return;
            f->parametros++;
        }while(!c->erro&&simbolo(c,","));
        exigir(c,")");
    }
    bloco(c);emitir(c,P_VALOR,0);emitir(c,P_RETORNAR,0);
}
bool p_compilar(p_codigo *codigo,const char *fonte){
    if(!codigo||!fonte)return false;
    memset(codigo,0,sizeof *codigo);codigo->texto_usado=1; // índice 0: texto vazio
    compilador c={.codigo=codigo,.p=fonte,.inicio=fonte};
    while(!c.erro&&palavra(&c,"funcao"))funcao(&c);
    c.total_vars=c.celulas=0;
    if(!c.erro&&!palavra(&c,"inicio"))erro(&c,"Esperado inicio()");
    codigo->entrada=codigo->tamanho;exigir(&c,"(");exigir(&c,")");bloco(&c);
    espaco(&c);if(*c.p)erro(&c,"Conteúdo após o programa");
    emitir(&c,P_VALOR,0);emitir(&c,P_RETORNAR,0);
    for(unsigned i=0;i<c.total_chamadas&&!c.erro;i++){
        chamada_p *fix=&c.chamadas[i];int f=procurar_funcao(&c,fix->nome);p_instrucao *b=&codigo->instrucoes[fix->instrucao];
        if(f<0||fix->argumentos!=codigo->funcoes[f].parametros){
            brsh_escrever("Compilação P: ");brsh_escrever(f<0?"Função não declarada: ":"Quantidade de argumentos inválida: ");brsh_escrever(fix->nome);
            brsh_escrever(" (linha ");brsh_numero(b->linha);brsh_escrever(", coluna ");brsh_numero(b->coluna);brsh_linha(")");return false;
        }
        b->arg=f;
    }
    if(c.erro){
        uint16_t l,k;posicao(&c,c.pos_erro,&l,&k);
        brsh_escrever("Compilação P: ");brsh_escrever(c.erro);
        if(c.esperado){brsh_escrever(" '");brsh_escrever(c.esperado);brsh_escrever("'");}
        brsh_escrever(" (linha ");brsh_numero(l);brsh_escrever(", coluna ");brsh_numero(k);brsh_linha(")");return false;
    }return true;
}
