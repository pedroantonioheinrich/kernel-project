#include "video.h"
#include "paginacao.h"
#include "imagem.h"
#include "fonte.inc"
#include "fonte_ui.inc"
#define MAX_L 1920
#define MAX_A 1080
#define PIXELS_PADRAO (800u*600u) /* modo padrão; maiores usam RAM validada */
static uint32_t quadro_padrao[PIXELS_PADRAO];
static uint32_t *quadro=quadro_padrao;
static volatile uint32_t *fb;
static uint32_t pitch;
static int largura,altura;
static int cursor_x,cursor_y;
static bool cursor_visivel;
static uint8_t rp,gp,bp;
static bool formato_rgb_valido(const uint8_t *c) {
    return c[1]==8&&c[3]==8&&c[5]==8&&c[0]<=24&&c[2]<=24&&c[4]<=24&&
        c[0]%8==0&&c[2]%8==0&&c[4]%8==0&&c[0]!=c[2]&&c[0]!=c[4]&&c[2]!=c[4];
}
bool video_iniciar(const informacao_multiboot *mb){
    if(!mb||!(mb->flags&(1u<<12))||mb->framebuffer_type!=1||mb->framebuffer_bpp!=32||
        mb->framebuffer_width<640||mb->framebuffer_width>MAX_L||mb->framebuffer_height<480||mb->framebuffer_height>MAX_A||
        mb->framebuffer_pitch<mb->framebuffer_width*4||mb->framebuffer_pitch%4||mb->framebuffer_addr>UINT32_MAX||
        !mb->framebuffer_addr||mb->framebuffer_pitch>16384)return false;
    uint64_t fim=mb->framebuffer_addr+(uint64_t)mb->framebuffer_pitch*mb->framebuffer_height;
    if(fim>0x100000000ULL)return false;
    const uint8_t *cores=mb->cor_rgb;
    /* O GRUB pode fornecer o formato RGB após dois bytes de alinhamento. */
    if(!formato_rgb_valido(cores)){cores+=2;if(!formato_rgb_valido(cores))return false;}
    uint32_t pixels=mb->framebuffer_width*mb->framebuffer_height;
    if(pixels>PIXELS_PADRAO){
        quadro=paginacao_reservar_video(mb,pixels*4u);
        if(!quadro)return false;
    }else quadro=quadro_padrao;
    fb=(volatile uint32_t*)(uintptr_t)mb->framebuffer_addr;pitch=mb->framebuffer_pitch/4;
    largura=(int)mb->framebuffer_width;altura=(int)mb->framebuffer_height;rp=cores[0];gp=cores[2];bp=cores[4];
    return true;
}
int video_largura(void){return largura;}
int video_altura(void){return altura;}
void pixel(int x,int y,uint32_t c){if(x>=0&&y>=0&&x<largura&&y<altura)quadro[y*largura+x]=c;}
void retangulo(int x,int y,int l,int a,uint32_t c){
    int x2=x+l,y2=y+a;if(x<0)x=0;if(y<0)y=0;if(x2>largura)x2=largura;if(y2>altura)y2=altura;
    if(x>=x2||y>=y2)return;
    for(int linha=y;linha<y2;linha++){
        uint32_t *dest=quadro+linha*largura+x;unsigned n=(unsigned)(x2-x);
        if(n<16){for(unsigned i=0;i<n;i++)dest[i]=c;}
        else __asm__ volatile("cld; rep stosl":"+D"(dest),"+c"(n):"a"(c):"memory","cc");
    }
}
void moldura(int x,int y,int l,int a,uint32_t c){retangulo(x,y,l,1,c);retangulo(x,y+a-1,l,1,c);retangulo(x,y,1,a,c);retangulo(x+l-1,y,1,a,c);}
uint8_t ler_grafema(const char **s){
    uint8_t c=(uint8_t)*(*s)++;
    if((c==0xc2||c==0xc3)&&((uint8_t)**s&0xc0)==0x80){uint8_t segundo=(uint8_t)*(*s)++;return (uint8_t)(((c&0x1f)<<6)|(segundo&0x3f));}
    if(c==0xe2&&((uint8_t)**s&0xc0)==0x80&&(*s)[1]&&((uint8_t)(*s)[1]&0xc0)==0x80){*s+=2;return '-';}
    return c;
}
void caractere_grafico(int x,int y,uint8_t c,uint32_t cor){
    if(c<32)c='?';
    for(int linha=0;linha<ALTURA_FONTE;linha++){uint8_t bits=fonte_bitmap[c-32][linha];for(int i=0;i<LARGURA_FONTE;i++)if(bits&(0x80u>>i))pixel(x+i,y+linha,cor);}
}
void texto_grafico(int x,int y,const char *s,uint32_t cor){while(*s){caractere_grafico(x,y,ler_grafema(&s),cor);x+=LARGURA_FONTE;}}
void texto_limitado(int x,int y,const char *s,uint32_t cor,int colunas){while(*s&&colunas-->0){caractere_grafico(x,y,ler_grafema(&s),cor);x+=LARGURA_FONTE;}}
uint8_t video_fonte_bits(uint8_t c,unsigned linha){if(c<32)c='?';return linha<ALTURA_FONTE?fonte_bitmap[c-32][linha]:0;}
void video_imagem_rgb(int x,int y,int l,int a,const uint32_t *dados,unsigned escala){
    if(!dados||l<=0||a<=0||escala<1||escala>4)return;
    /* Caso completamente visível: expande uma linha e replica as outras
       diretamente na memória; evita uma chamada/limite por pixel. */
    if(x>=0&&y>=0&&l<=(largura-x)/(int)escala&&a<=(altura-y)/(int)escala){
        for(int j=0;j<a;j++){
            uint32_t *linha=quadro+(y+j*(int)escala)*largura+x;
            const uint32_t *src=dados+j*l;
            if(escala==1){uint32_t *dest=linha;unsigned n=(unsigned)l;__asm__ volatile("cld; rep movsl":"+S"(src),"+D"(dest),"+c"(n)::"memory","cc");}
            else{
                for(int i=0;i<l;i++)for(unsigned dx=0;dx<escala;dx++)linha[i*escala+dx]=src[i];
                for(unsigned dy=1;dy<escala;dy++){const uint32_t *orig=linha;uint32_t *dest=linha+dy*largura;unsigned n=(unsigned)l*escala;__asm__ volatile("cld; rep movsl":"+S"(orig),"+D"(dest),"+c"(n)::"memory","cc");}
            }
        }
        return;
    }
    for(int j=0;j<a;j++)for(unsigned dy=0;dy<escala;dy++){
        int yy=y+j*(int)escala+(int)dy;if(yy<0||yy>=altura)continue;
        uint32_t *dest=quadro+yy*largura;
        for(int i=0;i<l;i++){
            uint32_t cor=dados[j*l+i];int xx=x+i*(int)escala;
            for(unsigned dx=0;dx<escala;dx++)if(xx+(int)dx>=0&&xx+(int)dx<largura)dest[xx+dx]=cor;
        }
    }
}
/* Redimensionamento bilinear com aritmética inteira; somente imagens,
 * nunca texto, superfícies P/ELF ou bytes exportados. A linha x é pré-calculada. */
static uint32_t imagem_x[MAX_L];
void video_imagem_suave(int x,int y,int dl,int da,const uint32_t *dados,unsigned sl,unsigned sa){
    if(!dados||!sl||!sa||sl>IMAGEM_MAX_LARGURA||sa>IMAGEM_MAX_ALTURA||dl<=0||da<=0||dl>MAX_L||da>MAX_A)return;
    if(x<=-dl||y<=-da||x>=largura||y>=altura)return;
    int ini_x=x<0?-x:0,fim_x=x+dl>largura?largura-x:dl;
    int ini_y=y<0?-y:0,fim_y=y+da>altura?altura-y:da;
    if(ini_x>=fim_x||ini_y>=fim_y)return;
    if(dl==(int)sl&&da==(int)sa){video_imagem_rgb(x,y,dl,da,dados,1);return;}
    unsigned denx=dl>1?(unsigned)(dl-1):1u,deny=da>1?(unsigned)(da-1):1u;
    for(int i=ini_x;i<fim_x;i++)imagem_x[i]=(unsigned)i*(sl-1)*256u/denx;
    for(int j=ini_y;j<fim_y;j++){
        unsigned fy=(unsigned)j*(sa-1)*256u/deny,sy=fy>>8,by=fy&255u,sy1=sy+1<sa?sy+1:sy;
        const uint32_t *a=dados+sy*sl,*b=dados+sy1*sl;uint32_t *dest=quadro+(y+j)*largura+x+ini_x;
        for(int i=ini_x;i<fim_x;i++){
            unsigned fx=imagem_x[i],sx=fx>>8,bx=fx&255u,sx1=sx+1<sl?sx+1:sx;
            uint32_t c0=imagem_mistura(a[sx],a[sx1],bx),c1=imagem_mistura(b[sx],b[sx1],bx);
            *dest++=imagem_mistura(c0,c1,by);
        }
    }
}
void video_apresentar(void){
    if(!fb)return;
    cursor_visivel=false; /* copia integral restaura qualquer cursor anterior */
    if(rp==16&&gp==8&&bp==0){
        if(pitch==(uint32_t)largura){
            const uint32_t *src=quadro;volatile uint32_t *dst=fb;unsigned n=(unsigned)largura*(unsigned)altura;
            __asm__ volatile("cld; rep movsl":"+S"(src),"+D"(dst),"+c"(n)::"memory","cc");
        }else for(int y=0;y<altura;y++){
            const uint32_t *src=quadro+y*largura;volatile uint32_t *dst=fb+y*pitch;unsigned n=(unsigned)largura;
            __asm__ volatile("cld; rep movsl":"+S"(src),"+D"(dst),"+c"(n)::"memory","cc");
        }
    }
    else for(int y=0;y<altura;y++)for(int x=0;x<largura;x++){uint32_t c=quadro[y*largura+x];fb[y*pitch+x]=((c>>16)&255u)<<rp|((c>>8)&255u)<<gp|(c&255u)<<bp;}
}
/* Cursor é uma camada de software no framebuffer: nunca contamina o quadro
 * composto. Restaurar somente a área antiga permite até um update por loop
 * sem rasterizar texto, gradiente, imagens e janelas em toda movimentação. */
static void pixel_framebuffer(int x,int y,uint32_t c){
    if(x<0||y<0||x>=largura||y>=altura)return;
    fb[y*pitch+x]=((c>>16)&255u)<<rp|((c>>8)&255u)<<gp|(c&255u)<<bp;
}
void video_cursor(int x,int y,bool visivel){
    if(!fb)return;
    if(cursor_visivel&&visivel&&x==cursor_x&&y==cursor_y)return;
    if(cursor_visivel){
        for(int dy=0;dy<16;dy++)for(int dx=0;dx<=dy/2;dx++){
            int xx=cursor_x+dx,yy=cursor_y+dy;
            if(xx>=0&&yy>=0&&xx<largura&&yy<altura)
                pixel_framebuffer(xx,yy,quadro[yy*largura+xx]);
        }
    }
    cursor_visivel=visivel;cursor_x=x;cursor_y=y;
    if(visivel)for(int dy=0;dy<16;dy++)for(int dx=0;dx<=dy/2;dx++)
        pixel_framebuffer(x+dx,y+dy,(dx==0||dx==dy/2||dy==15)?RGB(0,0,0):RGB(255,255,255));
}
void retangulo_arredondado(int x,int y,int l,int a,int r,uint32_t cor){
    if(l<=0||a<=0)return;
    if(r<0)r=0;
    if(r>l/2)r=l/2;
    if(r>a/2)r=a/2;
    for(int j=0;j<a;j++){
        int d=j<r?r-j-1:j>=a-r?j-(a-r):0, corte=0;
        while(corte<r&&(r-corte)*(r-corte)+d*d>r*r)corte++;
        if(d==0)corte=0;
        retangulo(x+corte,y+j,l-2*corte,1,cor);
    }
}
void gradiente_vertical(int x,int y,int l,int a,uint32_t c1,uint32_t c2){
    if(a<=0)return;
    unsigned den=(unsigned)(a>1?a-1:1);
    for(int j=0;j<a;j++){
        unsigned t=(unsigned)j,inv=den-t;
        uint32_t r=(((c1>>16)&255u)*inv+((c2>>16)&255u)*t)/den;
        uint32_t g=(((c1>>8)&255u)*inv+((c2>>8)&255u)*t)/den;
        uint32_t b=((c1&255u)*inv+(c2&255u)*t)/den;
        retangulo(x,y+j,l,1,RGB(r,g,b));
    }
}
void circulo(int x,int y,int r,uint32_t cor){
    if(r<=0||r>1024)return;
    int dx=r;
    for(int j=0;j<=r;j++){
        while(dx>0&&dx*dx+j*j>r*r)dx--;
        retangulo(x-dx,y+j,2*dx+1,1,cor);if(j)retangulo(x-dx,y-j,2*dx+1,1,cor);
    }
}
void texto_grande(int x,int y,const char *s,uint32_t cor){
    while(*s){uint8_t c=ler_grafema(&s);for(unsigned j=0;j<ALTURA_FONTE;j++){
        uint8_t b=video_fonte_bits(c,j);for(unsigned i=0;i<LARGURA_FONTE;i++)if(b&(0x80u>>i))retangulo(x+2*(int)i,y+2*(int)j,2,2,cor);
    }x+=16;}
}

/* Tipografia proporcional da interface. Editor e terminal mantêm fonte mono. */
static const glifo_ui *ui_glifo(uint8_t c,unsigned estilo){
    if(c<32||(c>=127&&c<160))c='?';
    return &fonte_ui_glifos[estilo>1?0:estilo][c-32];
}
int ui_avanco(uint8_t c,unsigned estilo){return ui_glifo(c,estilo)->av;}
int ui_medida(const char *s,unsigned estilo){
    int n=0;while(*s){const glifo_ui *g=ui_glifo(ler_grafema(&s),estilo);n+=g->av;}return n;
}
static void ui_pixel(int x,int y,uint32_t cor,unsigned alfa){
    if(x<0||y<0||x>=largura||y>=altura||!alfa)return;
    uint32_t *p=&quadro[y*largura+x];if(alfa==15){*p=cor;return;}
    uint32_t b=*p,inv=15-alfa;
    unsigned r=(((cor>>16)&255u)*alfa+((b>>16)&255u)*inv+7)/15;
    unsigned g=(((cor>>8)&255u)*alfa+((b>>8)&255u)*inv+7)/15;
    unsigned a=((cor&255u)*alfa+(b&255u)*inv+7)/15;
    *p=RGB(r,g,a);
}
void ui_texto(int x,int y,const char *s,uint32_t cor,int maximo,unsigned estilo){
    if(estilo>1)estilo=0;
    int w=0;
    while(*s){
        const glifo_ui *g=ui_glifo(ler_grafema(&s),estilo);
        if(w+g->av>maximo)break;
        unsigned total=(unsigned)g->w*g->h,pos=0,off=g->inicio;
        while(pos<total){
            unsigned c=fonte_ui_rle[off++],rep=(c>>4)+1,alfa=c&15;
            for(unsigned i=0;i<rep&&pos<total;i++,pos++)if(alfa)
                ui_pixel(x+w+g->x+(int)(pos%g->w),y+fonte_ui_ascent[estilo]+g->y+(int)(pos/g->w),cor,alfa);
        }
        w+=g->av;
    }
}
