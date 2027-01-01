#include "p_interno.h"
#include "arquivos.h"
#include "brsh.h"

/* Resolve apenas arquivos BRFS, dentro da árvore do fonte principal.
 * O compilador recebe fontes estáveis, não concatenação de diagnósticos. */
typedef struct {
    char raiz[CAMINHO_MAX],nomes[P_UNIDADES_MAX][CAMINHO_MAX];
    const char *fontes[P_UNIDADES_MAX];
    uint8_t estado[P_UNIDADES_MAX];
    p_unidade ordem[P_UNIDADES_MAX];
    unsigned n,ordenadas,bytes;
    p_diagnostico *d;
    bool mostrar;
} contexto_modulos;
static bool letra(char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_';}
static bool digito(char c){return c>='0'&&c<='9';}
static bool palavra_usar(const char *p){const char *s="usar";while(*s&&*p==*s){p++;s++;}return !*s&&!letra(*p)&&!digito(*p);}
static bool erro_modulo(contexto_modulos *c,unsigned i,const char *pos,const char *msg){
    unsigned linha=1,coluna=1;
    for(const char *p=c->fontes[i];p<pos&&*p;p++){if(*p=='\n'){linha++;coluna=1;}else coluna++;}
    if(c->d){
        p_diagnostico *d=c->d;memset(d,0,sizeof *d);d->verificado=d->erro=true;d->linha=(uint16_t)linha;d->coluna=(uint16_t)coluna;
        d->pos=(uint32_t)(pos-c->fontes[i]);copiar_texto(d->arquivo,c->nomes[i],sizeof d->arquivo);
        copiar_texto(d->mensagem,msg,sizeof d->mensagem);
    }
    if(c->mostrar){
        brsh_escrever("Compilação P: ");brsh_escrever(msg);brsh_escrever(" (linha ");brsh_numero(linha);
        brsh_escrever(", coluna ");brsh_numero(coluna);brsh_escrever(", arquivo ");brsh_escrever(c->nomes[i]);brsh_linha(")");
    }
    return false;
}
static bool pular(const char **atual){
    const char *p=*atual;
    for(;;){
        while(*p==' '||*p=='\t'||*p=='\r'||*p=='\n')p++;
        if(*p=='#'||(*p=='/'&&p[1]=='/')){while(*p&&*p!='\n')p++;continue;}
        if(*p=='/'&&p[1]=='*'){
            p+=2;while(*p&&!(p[0]=='*'&&p[1]=='/'))p++;
            if(!*p){*atual=p;return false;}p+=2;continue;
        }
        *atual=p;return true;
    }
}
static bool caminho_modulo(const char *s){
    if(!*s||*s=='/')return false;
    const char *p=s;unsigned n=0;
    while(*p){
        if(!(letra(*p)||digito(*p)||*p=='/'||*p=='.'||*p=='-'))return false;
        p++;n++;
    }
    if(n<4||!iguais_sem_caixa(s+n-3,".lp"))return false;
    for(p=s;*p;){
        const char *ini=p;while(*p&&*p!='/')p++;
        if(p-ini==2&&ini[0]=='.'&&ini[1]=='.')return false;
        if(*p)p++;
    }
    return true;
}
bool programa_resolver_modulo(const char *pasta,const char *raiz,const char *relativo,char *saida){
    return pasta&&raiz&&relativo&&saida&&caminho_modulo(relativo)&&caminho_resolver(pasta,relativo,saida)&&arquivos_subarvore(raiz,saida);
}
static int buscar(const contexto_modulos *c,const char *nome){
    for(unsigned i=0;i<c->n;i++)if(!strcmp(c->nomes[i],nome))return (int)i;
    return -1;
}
static bool visitar(contexto_modulos *c,unsigned i){
    if(c->estado[i]==2)return true;
    c->estado[i]=1;
    char dir[CAMINHO_MAX];if(!caminho_resolver(c->nomes[i],"..",dir))return erro_modulo(c,i,c->fontes[i],"Pasta de módulo inválida");
    const char *p=c->fontes[i];
    for(;;){
        if(!pular(&p))return erro_modulo(c,i,p,"Comentário de módulo não fechado");
        if(!palavra_usar(p))break;
        const char *pos=p;p+=4;if(!pular(&p)||*p!='"')return erro_modulo(c,i,pos,"usar exige caminho entre aspas");
        p++;char relativo[CAMINHO_MAX],nome[CAMINHO_MAX];unsigned n=0;
        while(*p&&*p!='"'&&*p!='\n'&&*p!='\r'){
            if(n+1>=sizeof relativo)return erro_modulo(c,i,pos,"Caminho de módulo longo demais");
            relativo[n++]=*p++;
        }
        if(*p!='"')return erro_modulo(c,i,pos,"Caminho de módulo não fechado");
        relativo[n]=0;p++;
        if(!programa_resolver_modulo(dir,c->raiz,relativo,nome))
            return erro_modulo(c,i,pos,"Módulo fora da área autorizada do BRFS");
        int ind=buscar(c,nome);
        if(ind<0){
            const entrada_arquivo *e=arquivos_obter(nome);if(!e||e->tipo!=1)return erro_modulo(c,i,pos,"Módulo não encontrado no BRFS");
            if(c->n>=P_UNIDADES_MAX||e->tamanho>65535u-c->bytes||comprimento(e->dados)!=e->tamanho)
                return erro_modulo(c,i,pos,"Módulos excedem 8 fontes ou 64 KiB, ou não são texto");
            ind=(int)c->n++;copiar_texto(c->nomes[ind],nome,CAMINHO_MAX);c->fontes[ind]=e->dados;c->bytes+=e->tamanho;
        }
        if(c->estado[ind]==1)return erro_modulo(c,i,pos,"Dependência circular entre módulos P");
        if(!visitar(c,(unsigned)ind))return false;
        if(!pular(&p))return erro_modulo(c,i,p,"Comentário de módulo não fechado");
        if(*p==';')p++;
    }
    c->estado[i]=2;c->ordem[c->ordenadas++]=(p_unidade){c->nomes[i],c->fontes[i]};return true;
}
bool p_compilar_arquivo(p_codigo *codigo,const char *caminho,const char *fonte,p_diagnostico *d,bool mostrar){
    if(!fonte||!caminho)return false;
    contexto_modulos c;memset(&c,0,sizeof c);c.d=d;c.mostrar=mostrar;c.n=1;c.fontes[0]=fonte;
    if(!caminho_resolver("/",caminho,c.nomes[0])||!caminho_resolver(c.nomes[0],"..",c.raiz))
        return erro_modulo(&c,0,fonte,"Caminho de fonte P inválido");
    size_t n=comprimento(fonte);if(n>65535u)return erro_modulo(&c,0,fonte,"Fonte P excede 64 KiB");
    c.bytes=(unsigned)n;
    if(!visitar(&c,0))return false;
    return p_compilar_unidades(codigo,c.ordem,c.ordenadas,d,mostrar,true);
}
