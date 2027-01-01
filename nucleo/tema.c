#include "tema.h"
#include "marca.h"
#include "arquivos.h"
#include "aplicativos.h"
static const char *nomes[]={"furya","nebula","ambar"};
static const char config[]="/furya-tema.txt";
static const uint32_t paletas[][10]={
    {MARCA_FUNDO,RGB(14,21,19),RGB(22,32,28),MARCA_PRINCIPAL,RGB(145,164,151),MARCA_ACENTO,RGB(116,162,255),RGB(43,63,48),RGB(37,57,28),RGB(255,77,105)},
    {RGB(16,15,29),RGB(27,25,43),RGB(39,32,57),RGB(244,241,255),RGB(177,166,196),RGB(195,158,255),RGB(129,190,255),RGB(68,57,89),RGB(56,43,80),RGB(248,125,136)},
    {RGB(20,17,12),RGB(32,26,18),RGB(43,34,22),RGB(255,248,235),RGB(191,177,145),RGB(255,204,99),RGB(153,196,216),RGB(78,65,45),RGB(63,48,23),RGB(248,125,136)}
};
static unsigned atual;
static const char *papeis[]={"aurora","grade","minimal"};
static const char config_papel[]="/furya-papel.txt";
static unsigned papel_atual;
const char *papel_nome(void){return papeis[papel_atual];}
unsigned papel_indice(void){return papel_atual;}
int papel_definir(const char *nome){
    unsigned i=0;while(i<3&&!iguais_sem_caixa(nome,papeis[i]))i++;
    if(i==3)return 0;
    papel_atual=i;area_sujar();
    if(!editor_pode_mover(0,config_papel)||!arquivos_gravar(config_papel,papeis[i],comprimento(papeis[i])))return 1;
    return arquivos_persistentes()?2:1;
}
static int identificar(const char *n){for(unsigned i=0;i<sizeof nomes/sizeof *nomes;i++)if(iguais_sem_caixa(n,nomes[i]))return (int)i;return -1;}
uint32_t tema_cor(tema_indice i){return paletas[atual][(unsigned)i<10?(unsigned)i:0];}
const char *tema_nome(void){return nomes[atual];}
static unsigned limitar(int v){return v<0?0:v>255?255:(unsigned)v;}
uint32_t tema_variar(uint32_t cor){
    int r=(cor>>16)&255,g=(cor>>8)&255,b=cor&255;
    /* Só tons escuros de elementos de interface explicitamente marcados.
       Iconografia semântica e conteúdo raster permanecem intactos. */
    if(r>128||g>128||b>128)return cor;
    int lum=(2*r+5*g+3*b)/10;
    if(!atual)return RGB(limitar(lum*3/5),limitar(lum*4/5+3),limitar(lum*3/4+2));
    return atual==1?RGB(limitar(lum+6),limitar(lum-3),limitar(lum+17)):RGB(limitar(lum+10),limitar(lum+4),limitar(lum-10));
}
void tema_carregar(void){
    const entrada_arquivo *p=arquivos_obter(config_papel);
    if(p&&p->tipo==1&&p->tamanho&&p->tamanho<=7&&comprimento(p->dados)==p->tamanho)
        for(unsigned i=0;i<3;i++)if(iguais_sem_caixa(p->dados,papeis[i]))papel_atual=i;
    const entrada_arquivo *e=arquivos_obter(config);
    if(!e||e->tipo!=1||!e->tamanho||e->tamanho>6||comprimento(e->dados)!=e->tamanho)return;
    int i=identificar(e->dados);if(i>=0)atual=(unsigned)i;
}
int tema_definir(const char *n){
    int i=identificar(n);if(i<0)return 0;
    atual=(unsigned)i;area_sujar();
    if(!editor_pode_mover(0,config)||!arquivos_gravar(config,nomes[atual],comprimento(nomes[atual])))return 1;
    return arquivos_persistentes()?2:1;
}
