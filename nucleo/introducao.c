#include "introducao.h"
#include "marca.h"
#include "identidade.h"
#include "video.h"
#include "arquitetura.h"
#include "entrada.h"
#include "rede.h"
#include "driver.h"
static void central(int x,int y,int largura,const char *s,uint32_t cor,bool grande){
    int w=ui_medida(s,grande?1:0);
    ui_texto(x+(largura-w)/2,y,s,cor,largura,grande?1:0);
}
static void painel(unsigned etapa,const char *texto,bool pronto){
    int l=video_largura(),a=video_altura(),w=l<560?l-48:448,x=(l-w)/2,y=(a-420)/2;
    uint32_t branco=MARCA_PRINCIPAL,menta=MARCA_ACENTO,suave=RGB(135,157,142);
    gradiente_vertical(0,0,l,a,RGB(4,7,6),RGB(9,19,13));
    /* Traços diagonais de baixa intensidade, com geometria de circuito. */
    for(int yy=0;yy<a;yy++){
        for(int k=0;k<6;k++){
            int xx=l*3/4+24*k-yy/2;
            retangulo(xx,yy,k==1?2:1,1,k==1?RGB(27,48,26):RGB(15,28,18));
        }
    }
    for(int yy=16;yy<a;yy+=32)for(int xx=16;xx<l;xx+=32)pixel(xx,yy,RGB(25,39,28));
    retangulo(0,0,l,3,RGB(24,40,24));retangulo(0,0,l/5,3,menta);
    retangulo(0,a-2,l,2,RGB(33,56,32));
    marca_furya(l/2-49,y+8,98,branco,menta);
    central(0,y+114,l,"FURYA OS",branco,true);
    central(0,y+153,l,"NÚCLEO INDEPENDENTE // x86",suave,false);
    retangulo_arredondado(x,y+191,w,128,5,RGB(13,22,17));
    moldura(x,y+191,w,128,RGB(43,63,48));retangulo(x,y+191,3,128,menta);retangulo(x+w-33,y+191,33,3,menta);
    ui_texto(x+18,y+203,pronto?"PRONTO PARA INICIAR":"INICIALIZANDO",menta,w-36,0);
    ui_texto(x+18,y+228,texto,branco,w-36,0);
    int bar=w-36;
    retangulo_arredondado(x+18,y+270,bar,6,2,RGB(31,47,33));
    retangulo_arredondado(x+18,y+270,bar*(int)etapa/5,6,3,menta);
    char b[12];numero_texto(etapa*20,b);ui_texto(x+18,y+285,b,suave,48,0);ui_texto(x+20+ui_medida(b,0),y+285,"%",suave,16,0);
    if(pronto){
        central(0,y+337,l,"F1 Terminal   |   F8 Arquivos   |   F11 Web",branco,false);
        central(0,y+365,l,"ENTER para começar · abertura automática",menta,false);
    }else central(0,y+350,l,"NÚCLEO x86  /  C + ASSEMBLY",suave,false);
    central(0,a-30,l,"DESENVOLVIDO EM PORTUGUÊS",suave,false);
    video_apresentar();
}
void introducao_etapa(unsigned etapa,const char *texto){if(etapa>5)etapa=5;painel(etapa,texto,false);}
uint16_t introducao_final(void){
    painel(5,"Sistema pronto. Bem-vindo ao Furya.",true);
    serial_linha("INTRODUCAO: Furya OS pronto para começar.");
    uint32_t limite=relogio_pulsos()+120;
    while((int32_t)(relogio_pulsos()-limite)<0){
        uint16_t t=teclado_ler();if(t)return t;
        drivers_atualizar();rede_atualizar();
        __asm__ volatile("hlt":::"memory");
    }
    return 0;
}
