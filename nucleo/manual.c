#include "manual.h"
#include "entrada.h"
#include "video.h"
#include "tema.h"
#include "area_trabalho.h"
typedef struct {uint8_t tipo;const char *texto;} linha_manual;
typedef struct {const char *titulo;const linha_manual *linhas;unsigned total;} capitulo_manual;
#include "manual_dados.h"
#define NUM_CAP ((unsigned)(sizeof capitulos/sizeof capitulos[0]))
#define LADO 190
static unsigned capitulo,rolagem,indice_topo,linhas_visiveis=18,cap_visiveis=19;
static bool busca_aberta,busca_feita;
static char consulta[48];static unsigned consulta_n;
static int achado_cap=-1,achado_linha=-1;
#define fundo (TEMA_FUNDO)
#define painel (TEMA_SUPERFICIE)
#define tinta (TEMA_TEXTO)
#define verde (TEMA_ACENTO)
#define azul (TEMA_AZUL)
#define suave (TEMA_SUAVE)
#define borda (TEMA_BORDA)
static unsigned minimo(unsigned a,unsigned b){return a<b?a:b;}
static unsigned maximo_rolagem(void){unsigned n=capitulos[capitulo].total;return n>linhas_visiveis?n-linhas_visiveis:0;}
static void ajustar(void){
    if(rolagem>maximo_rolagem())rolagem=maximo_rolagem();
    if(capitulo<indice_topo)indice_topo=capitulo;
    if(capitulo>=indice_topo+cap_visiveis)indice_topo=capitulo-cap_visiveis+1;
    unsigned max_topo=NUM_CAP>cap_visiveis?NUM_CAP-cap_visiveis:0;
    if(indice_topo>max_topo)indice_topo=max_topo;
}
static void selecionar(unsigned n){
    if(n>=NUM_CAP)return;
    capitulo=n;rolagem=0;ajustar();area_sujar();
    serial_texto("MANUAL: ");serial_linha(capitulos[n].titulo);
}
static void mover(int delta){
    int novo=(int)rolagem+delta;
    rolagem=novo<0?0:minimo((unsigned)novo,maximo_rolagem());area_sujar();
}
void manual_rolar(int passos){
    mover(passos*3);serial_texto("MANUAL: rolagem ");serial_numero(rolagem);serial_linha("");
}
static uint8_t normalizar(uint8_t c){
    if(c>='A'&&c<='Z')return c+32;
    if(c>=192&&c<=222&&c!=215)c+=32;
    if(c>=224&&c<=229)return 'a';
    if(c==231)return 'c';
    if(c>=232&&c<=235)return 'e';
    if(c>=236&&c<=239)return 'i';
    if(c>=242&&c<=246)return 'o';
    if(c>=249&&c<=252)return 'u';
    return c;
}
static bool contem(const char *texto){
    if(!consulta_n)return false;
    while(*texto){
        const char *p=texto;unsigned i=0;
        while(i<consulta_n&&*p&&normalizar(ler_grafema(&p))==normalizar((uint8_t)consulta[i]))i++;
        if(i==consulta_n)return true;
        (void)ler_grafema(&texto);
    }return false;
}
static void buscar(void){
    busca_feita=true;
    if(!consulta_n){achado_cap=achado_linha=-1;area_sujar();return;}
    unsigned c=capitulo,linha=rolagem;
    if(achado_cap>=0&&achado_linha>=0){c=(unsigned)achado_cap;linha=(unsigned)achado_linha+1;}
    unsigned total=0;for(unsigned i=0;i<NUM_CAP;i++)total+=capitulos[i].total;
    for(unsigned i=0;i<total;i++){
        if(linha>=capitulos[c].total){c=(c+1)%NUM_CAP;linha=0;}
        if(contem(capitulos[c].linhas[linha].texto)){
            achado_cap=(int)c;achado_linha=(int)linha;selecionar(c);rolagem=minimo(linha,maximo_rolagem());
            serial_linha("MANUAL: busca encontrada");area_sujar();return;
        }
        linha++;
    }
    achado_cap=achado_linha=-1;serial_linha("MANUAL: busca sem ocorrência");area_sujar();
}
void manual_consultar(const char *termo){
    area_abrir(APP_MANUAL);
    if(!termo||!*termo)return;
    copiar_texto(consulta,termo,sizeof consulta);consulta_n=comprimento(consulta);
    busca_aberta=true;achado_cap=achado_linha=-1;buscar();
}
void manual_tecla(uint16_t t){
    if(t==TECLA_ESC){busca_aberta=false;area_sujar();return;}
    if(busca_aberta){
        if(t==10){buscar();return;}
        if(t==8){if(consulta_n)consulta[--consulta_n]=0;busca_feita=false;achado_cap=achado_linha=-1;area_sujar();return;}
        if(t>=32&&t<256&&consulta_n+1<sizeof consulta){consulta[consulta_n++]=(char)t;consulta[consulta_n]=0;busca_feita=false;achado_cap=achado_linha=-1;area_sujar();return;}
    }else if(t=='/'){busca_aberta=true;consulta_n=0;consulta[0]=0;busca_feita=false;achado_cap=achado_linha=-1;area_sujar();return;}
    if(t==TECLA_ESQUERDA&&capitulo)selecionar(capitulo-1);
    else if(t==TECLA_DIREITA&&capitulo+1<NUM_CAP)selecionar(capitulo+1);
    else if(t==TECLA_CIMA)mover(-1);
    else if(t==TECLA_BAIXO)mover(1);
    else if(t==TECLA_PGUP)mover(-(int)linhas_visiveis);
    else if(t==TECLA_PGDN)mover((int)linhas_visiveis);
    else if(t==TECLA_HOME){rolagem=0;area_sujar();}
    else if(t==TECLA_END){rolagem=maximo_rolagem();area_sujar();}
}
static void botao_manual(int x,int y,int l,int a,const char *s,bool realce){
    retangulo(x,y,l,a,realce?TEMA_DESTAQUE:TEMA_SUPERFICIE2);moldura(x,y,l,a,borda);
    texto_limitado(x+7,y+(a-ALTURA_FONTE)/2,s,realce?RGB(255,255,255):tinta,(l-14)/8);
}
static void texto_num(int x,int y,unsigned n,uint32_t cor){char s[12];numero_texto(n,s);texto_grafico(x,y,s,cor);}
void manual_desenhar(int x,int y,int l,int a){
    int lado=l<700?166:LADO,corpo=x+lado+14,largura=l-lado-28;
    linhas_visiveis=(unsigned)((a-96)/ALTURA_FONTE);if(!linhas_visiveis)linhas_visiveis=1;
    cap_visiveis=(unsigned)((a-70)/20);if(!cap_visiveis)cap_visiveis=1;
    ajustar();
    retangulo(x,y,l,a,fundo);retangulo(x,y,lado,a,painel);retangulo(x+lado,y,1,a,borda);
    texto_grafico(x+10,y+12,"CAPÍTULOS",verde);
    for(unsigned i=indice_topo;i<NUM_CAP&&i<indice_topo+cap_visiveis;i++){
        int yy=y+36+(int)(i-indice_topo)*20;
        if(i==capitulo)retangulo(x+5,yy,lado-10,20,TEMA_DESTAQUE);
        texto_limitado(x+11,yy+1,capitulos[i].titulo,i==capitulo?RGB(255,255,255):tinta,(lado-20)/8);
    }
    texto_grafico(x+8,y+a-23,"< >  capítulo",suave);
    texto_limitado(corpo,y+9,capitulos[capitulo].titulo,verde,(largura-110)/8);
    if(busca_aberta){
        retangulo(corpo,y+31,largura-100,24,TEMA_SUPERFICIE2);moldura(corpo,y+31,largura-100,24,borda);
        texto_limitado(corpo+5,y+34,consulta_n?consulta:"Digite a busca...",consulta_n?tinta:suave,(largura-110)/8);
        botao_manual(corpo+largura-94,y+31,94,24,"Próxima",true);
    }else{
        botao_manual(corpo+largura-100,y+4,100,27,"Buscar /",false);
        texto_limitado(corpo,y+31,"Referência offline | Kernel, SO e LinguagemP",suave,largura/8);
    }
    retangulo(corpo,y+58,largura,1,borda);
    const capitulo_manual *c=&capitulos[capitulo];
    for(unsigned i=0;i<linhas_visiveis&&rolagem+i<c->total;i++){
        unsigned n=rolagem+i;const linha_manual *linha=&c->linhas[n];int yy=y+62+(int)i*ALTURA_FONTE;
        bool encontrado=achado_cap==(int)capitulo&&achado_linha==(int)n;
        if(encontrado)retangulo(corpo-3,yy,largura+2,ALTURA_FONTE,RGB(71,56,28));
        else if(linha->tipo==2)retangulo(corpo-3,yy,largura+2,ALTURA_FONTE,TEMA_SUPERFICIE2);
        texto_limitado(corpo,yy,linha->texto,linha->tipo==1?verde:linha->tipo==2?azul:tinta,(largura-7)/8);
    }
    int barra_x=x+l-10,barra_y=y+62,barra_a=(int)linhas_visiveis*ALTURA_FONTE;
    retangulo(barra_x,barra_y,5,barra_a,TEMA_SUPERFICIE2);
    if(c->total>linhas_visiveis){
        int h=(int)(linhas_visiveis*(unsigned)barra_a/c->total);if(h<12)h=12;
        int pos=(int)(rolagem*(unsigned)(barra_a-h)/maximo_rolagem());retangulo(barra_x,barra_y+pos,5,h,verde);
    }else retangulo(barra_x,barra_y,5,barra_a,verde);
    retangulo(x+lado+1,y+a-34,l-lado-1,34,painel);
    botao_manual(corpo,y+a-29,86,25,"< Ant.",false);
    botao_manual(corpo+92,y+a-29,86,25,"Próx. >",false);
    if(busca_aberta&&busca_feita&&achado_cap<0)texto_limitado(corpo+190,y+a-25,"Sem ocorrência",suave,(largura-194)/8);
    else{
        texto_grafico(corpo+190,y+a-25,"Linhas",suave);
        texto_num(corpo+247,y+a-25,rolagem+1,tinta);
        texto_grafico(corpo+283,y+a-25,"/",suave);texto_num(corpo+296,y+a-25,c->total,tinta);
    }
}
void manual_clicar(int x,int y,int l,int a){
    int lado=l<700?166:LADO,corpo=lado+14,largura=l-lado-28;
    if(x<lado&&y>=36&&y<36+(int)cap_visiveis*20){
        selecionar(indice_topo+(unsigned)(y-36)/20);return;
    }
    if(x>=corpo+largura-100&&y<58){
        if(busca_aberta)buscar();else{busca_aberta=true;busca_feita=false;consulta_n=0;consulta[0]=0;achado_cap=achado_linha=-1;area_sujar();}return;
    }
    if(x>=l-13&&y>=62&&y<62+(int)linhas_visiveis*ALTURA_FONTE){
        rolagem=(unsigned)(y-62)*maximo_rolagem()/(linhas_visiveis*ALTURA_FONTE);area_sujar();return;
    }
    if(y>=a-34){
        if(x>=corpo&&x<corpo+86&&capitulo)selecionar(capitulo-1);
        else if(x>=corpo+92&&x<corpo+178&&capitulo+1<NUM_CAP)selecionar(capitulo+1);
    }
}
