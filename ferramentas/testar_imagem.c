#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "imagem.h"
size_t comprimento(const char *s){return strlen(s);}
static void por32(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(8*i));}
int main(void){
    assert(imagem_mistura(0xff0000,0x0000ff,128)==0x7f007f);
    assert(imagem_mistura(0xffffff,0,0)==0xffffff&&imagem_mistura(0xffffff,0,256)==0);
    assert(imagem_mistura(0,0xffffff,128)==0x7f7f7f&&imagem_mistura(0,0xffffff,999)==0xffffff);
    uint32_t px[6]={0};imagem_info i;
    const uint8_t ppm[]="P6\n# comentário\n2 1\n255\n\x20\x00\xff\x01\x02\x03";
    assert(imagem_decodificar(ppm,sizeof ppm-1,px,6,&i)&&i.tipo==IMAGEM_PPM&&i.largura==2&&i.altura==1);
    assert(px[0]==0x2000ff&&px[1]==0x010203);
    assert(!imagem_decodificar(ppm,sizeof ppm-2,px,6,&i)&&i.tipo==IMAGEM_NENHUMA);
    const uint8_t ppm2[]="P6\r\n1 1\r\n15\r\n\x0f\x00\x0a";
    assert(imagem_decodificar(ppm2,sizeof ppm2-1,px,6,&i)&&px[0]==0xff00aa);
    const uint8_t enorme[]="P6\n9999 9999\n255\n1";
    assert(!imagem_decodificar(enorme,sizeof enorme-1,px,6,&i));
    uint8_t bmp[70]={0};bmp[0]='B';bmp[1]='M';por32(bmp+2,sizeof bmp);por32(bmp+10,54);
    por32(bmp+14,40);por32(bmp+18,2);por32(bmp+22,2);bmp[26]=1;bmp[28]=24;por32(bmp+34,16);
    // BMP bottom-up e preenchimento de linhas. Azul e branco embaixo, vermelho e verde em cima.
    bmp[54]=255;bmp[57]=255;bmp[58]=255;bmp[59]=255;bmp[64]=255;bmp[66]=255;
    assert(imagem_decodificar(bmp,sizeof bmp,px,6,&i)&&i.tipo==IMAGEM_BMP&&i.altura==2);
    assert(px[0]==0xff0000&&px[1]==0x00ff00&&px[2]==0x0000ff&&px[3]==0xffffff);
    por32(bmp+22,0xfffffffe);assert(imagem_decodificar(bmp,sizeof bmp,px,6,&i)&&px[0]==0x0000ff&&px[2]==0xff0000);
    bmp[28]=32;assert(imagem_decodificar(bmp,sizeof bmp,px,6,&i));
    bmp[30]=1;assert(!imagem_decodificar(bmp,sizeof bmp,px,6,&i));bmp[30]=0;
    por32(bmp+10,0xffffffff);assert(!imagem_decodificar(bmp,sizeof bmp,px,6,&i));por32(bmp+10,54);
    assert(!imagem_decodificar(bmp,sizeof bmp,px,3,&i));
    uint8_t pal[66]={0};pal[0]='B';pal[1]='M';por32(pal+2,sizeof pal);por32(pal+10,62);
    por32(pal+14,40);por32(pal+18,2);por32(pal+22,1);pal[26]=1;pal[28]=8;por32(pal+34,4);por32(pal+46,2);
    pal[56]=255;pal[59]=255;pal[62]=0;pal[63]=1;
    assert(imagem_decodificar(pal,sizeof pal,px,6,&i)&&i.tipo==IMAGEM_BMP&&i.bits==8&&px[0]==0xff0000&&px[1]==0x00ff00);
    pal[63]=2;assert(!imagem_decodificar(pal,sizeof pal,px,6,&i));pal[63]=1;
    por32(pal+46,3);assert(!imagem_decodificar(pal,sizeof pal,px,6,&i));
    assert(imagem_extensao("ABCD.BMP")&&imagem_extensao("/docs/demo.ppm")&&!imagem_extensao("demo.png"));
    puts("OK imagens: BMP 8/24/32-bit, orientação, padding, PPM binário, limites e entradas malformadas.");
    return 0;
}
