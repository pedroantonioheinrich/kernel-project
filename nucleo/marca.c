#include "marca.h"
#include "video.h"
typedef struct {int x,y;} ponto;
/* Duas peças angulares, formando um F em aceleração e uma centelha. */
static const ponto corpo[]={{12,7},{58,7},{48,19},{29,19},{24,30},{43,30},{33,42},{19,42},{12,57},{4,57}};
static const ponto centelha[]={{35,45},{59,23},{49,50},{29,57}};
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
    poligono(x,y,tamanho,corpo,sizeof corpo/sizeof corpo[0],principal);
    poligono(x,y,tamanho,centelha,sizeof centelha/sizeof centelha[0],acento);
}
void marca_fundo(int x,int y,int tamanho){
    retangulo_arredondado(x,y,tamanho,tamanho,tamanho/5,RGB(13,27,38));
    marca_furya(x+tamanho/10,y+tamanho/10,tamanho*8/10,RGB(239,248,250),RGB(95,241,190));
}
