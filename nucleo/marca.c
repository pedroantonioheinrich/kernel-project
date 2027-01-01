#include "marca.h"
#include "video.h"
typedef struct {int x,y;} ponto;
/* Emblema FANG: duas lâminas angulares, olhos em diagonal e ponta
 * central. Silhueta original, legível em 23 px e em grande formato. */
static const ponto esquerda[]={{3,3},{25,12},{31,22},{20,21},{24,32},{14,38},{22,47},{25,60},{9,49},{5,33},{10,19}};
static const ponto direita[]={{61,3},{39,12},{33,22},{44,21},{40,32},{50,38},{42,47},{39,60},{55,49},{59,33},{54,19}};
static const ponto olho_e[]={{11,28},{27,31},{23,36},{14,33}};
static const ponto olho_d[]={{53,28},{37,31},{41,36},{50,33}};
static const ponto ponta[]={{32,39},{39,48},{32,62},{25,48}};
static void poligono(int x,int y,int t,const ponto *p,unsigned n,uint32_t cor){
    if(t<=0)return;
    for(int yy=0;yy<t;yy++){
        int xs[12];unsigned total=0;
        for(unsigned i=0,j=n-1;i<n;j=i++){
            int ax=p[j].x*t/64,ay=p[j].y*t/64,bx=p[i].x*t/64,by=p[i].y*t/64;
            if((ay<=yy&&by>yy)||(by<=yy&&ay>yy))xs[total++]=ax+(yy-ay)*(bx-ax)/(by-ay);
        }
        for(unsigned i=1;i<total;i++){int v=xs[i];unsigned j=i;while(j&&xs[j-1]>v){xs[j]=xs[j-1];j--;}xs[j]=v;}
        for(unsigned i=0;i+1<total;i+=2)if(xs[i+1]>xs[i])retangulo(x+xs[i],y+yy,xs[i+1]-xs[i],1,cor);
    }
}
void marca_furya(int x,int y,int tamanho,uint32_t principal,uint32_t acento){
    poligono(x,y,tamanho,esquerda,sizeof esquerda/sizeof esquerda[0],principal);
    poligono(x,y,tamanho,direita,sizeof direita/sizeof direita[0],principal);
    poligono(x,y,tamanho,olho_e,sizeof olho_e/sizeof olho_e[0],acento);
    poligono(x,y,tamanho,olho_d,sizeof olho_d/sizeof olho_d[0],acento);
    poligono(x,y,tamanho,ponta,sizeof ponta/sizeof ponta[0],acento);
}
void marca_fundo(int x,int y,int tamanho){
    retangulo_arredondado(x,y,tamanho,tamanho,tamanho/8,MARCA_FUNDO);
    marca_furya(x+tamanho/10,y+tamanho/10,tamanho*8/10,MARCA_PRINCIPAL,MARCA_ACENTO);
}
