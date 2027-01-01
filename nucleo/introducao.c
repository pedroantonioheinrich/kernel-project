#include "introducao.h"
#include "marca.h"
#include "identidade.h"
#include "video.h"
#include "arquitetura.h"
#include "entrada.h"
#include "rede.h"
#include "driver.h"
static void central(int x,int y,int largura,const char *s,uint32_t cor,bool grande){
    int w=(int)comprimento(s)*(grande?16:8);
    if(grande)texto_grande(x+(largura-w)/2,y,s,cor);else texto_grafico(x+(largura-w)/2,y,s,cor);
}
static void painel(unsigned etapa,const char *texto,bool pronto){
    int l=video_largura(),a=video_altura(),w=l<560?l-48:448,x=(l-w)/2,y=(a-420)/2;
    uint32_t branco=RGB(238,247,248),menta=RGB(95,241,190),suave=RGB(139,162,176);
    gradiente_vertical(0,0,l,a,RGB(8,14,24),RGB(11,30,37));
    // Um horizonte discreto e pontos de referência, sem poluição visual.
    for(int yy=16;yy<a;yy+=28)for(int xx=16;xx<l;xx+=28)pixel(xx,yy,RGB(24,41,49));
    retangulo(0,a-1,l,1,RGB(46,89,82));
    marca_furya(l/2-49,y+8,98,branco,menta);
    central(0,y+114,l,"FURYA OS",branco,true);
    central(0,y+153,l,"SISTEMA OPERACIONAL INDEPENDENTE",suave,false);
    retangulo_arredondado(x,y+191,w,128,12,RGB(17,29,39));
    texto_grafico(x+18,y+204,pronto?"PRONTO PARA INICIAR":"INICIALIZANDO",menta);
    texto_limitado(x+18,y+231,texto,branco,(w-36)/8);
    int bar=w-36;
    retangulo_arredondado(x+18,y+270,bar,6,3,RGB(36,54,63));
    retangulo_arredondado(x+18,y+270,bar*(int)etapa/5,6,3,menta);
    char b[12];numero_texto(etapa*20,b);texto_grafico(x+18,y+287,b,suave);texto_grafico(x+42,y+287,"%",suave);
    if(pronto){
        central(0,y+337,l,"F1 Terminal   |   F8 Arquivos   |   F11 Web",branco,false);
        central(0,y+365,l,"ENTER para começar · abertura automática",menta,false);
    }else central(0,y+350,l,"NÚCLEO x86  /  C + ASSEMBLY",suave,false);
    central(0,a-30,l,"DESENVOLVIDO EM PORTUGUÊS",suave,false);
    video_apresentar();
}
void introducao_etapa(unsigned etapa,const char *texto){if(etapa>5)etapa=5;painel(etapa,texto,false);}
uint16_t introducao_final(void){
    painel(5,"Bem-vindo ao seu espaço de trabalho.",true);
    serial_linha("INTRODUCAO: Furya OS pronto para começar.");
    uint32_t limite=relogio_pulsos()+120;
    while((int32_t)(relogio_pulsos()-limite)<0){
        uint16_t t=teclado_ler();if(t)return t;
        drivers_atualizar();rede_atualizar();
        __asm__ volatile("hlt":::"memory");
    }
    return 0;
}
