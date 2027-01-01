#include "imagem.h"
static uint32_t rgb(unsigned r,unsigned g,unsigned b){return (r<<16)|(g<<8)|b;}
static unsigned ler16(const uint8_t *p){return (unsigned)p[0]|((unsigned)p[1]<<8);}
static uint32_t ler32(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static char minusculo(char c){return c>='A'&&c<='Z'?(char)(c+32):c;}
bool imagem_extensao(const char *nome){
    if(!nome)return false;
    unsigned n=(unsigned)comprimento(nome);if(n<4||nome[n-4]!='.')return false;
    const char *p=nome+n-3;
    return (minusculo(p[0])=='b'&&minusculo(p[1])=='m'&&minusculo(p[2])=='p')||
           (minusculo(p[0])=='p'&&minusculo(p[1])=='p'&&minusculo(p[2])=='m');
}
static bool dimensoes(unsigned w,unsigned h,unsigned cap){
    return w&&h&&w<=IMAGEM_MAX_LARGURA&&h<=IMAGEM_MAX_ALTURA&&w*h<=cap;
}
static bool bmp(const uint8_t *d,unsigned n,uint32_t *px,unsigned cap,imagem_info *i){
    if(n<54||d[0]!='B'||d[1]!='M')return false;
    uint32_t arq=ler32(d+2),off=ler32(d+10),dib=ler32(d+14);
    if(arq!=n||dib<40||dib>n-14||off<14+dib||off>n)return false;
    uint32_t w=ler32(d+18),hs=ler32(d+22);
    bool topo=(hs&0x80000000u)!=0;
    uint32_t h=topo?0u-hs:hs;
    unsigned bits=ler16(d+28);
    if(!dimensoes(w,h,cap)||ler16(d+26)!=1||(bits!=8&&bits!=24&&bits!=32)||ler32(d+30)!=0)return false;
    unsigned passo=((w*(bits/8u))+3u)&~3u;
    uint32_t tam=ler32(d+34);
    if(passo*h>n-off||(tam&&tam!=passo*h))return false;
    const uint8_t *paleta=0;unsigned cores=0;
    if(bits==8){
        cores=ler32(d+46);if(!cores)cores=256;
        if(cores>256||cores*4u>off-(14+dib))return false;
        paleta=d+14+dib;
        for(unsigned y=0;y<h;y++){
            const uint8_t *l=d+off+y*passo;
            for(unsigned x=0;x<w;x++)if(l[x]>=cores)return false;
        }
    }
    for(unsigned y=0;y<h;y++){
        const uint8_t *l=d+off+(topo?y:h-1-y)*passo;
        for(unsigned x=0;x<w;x++){
            const uint8_t *p=bits==8?paleta+4u*l[x]:l+x*(bits/8u);
            px[y*w+x]=rgb(p[2],p[1],p[0]);
        }
    }
    *i=(imagem_info){w,h,IMAGEM_BMP,bits};return true;
}
static bool branco(uint8_t c){return c==' '||c=='\t'||c=='\r'||c=='\n'||c=='\v'||c=='\f';}
static void pular(const uint8_t *d,unsigned n,unsigned *p){
    while(*p<n){
        if(branco(d[*p])){(*p)++;continue;}
        if(d[*p]!='#')break;
        while(*p<n&&d[*p]!='\n'&&d[*p]!='\r')(*p)++;
    }
}
static bool numero(const uint8_t *d,unsigned n,unsigned *p,unsigned *valor,unsigned limite){
    pular(d,n,p);unsigned v=0,dig=0;
    while(*p<n&&d[*p]>='0'&&d[*p]<='9'){
        if(++dig>6||v>limite/10u)return false;
        v=v*10u+(unsigned)(d[(*p)++]-'0');if(v>limite)return false;
    }
    if(!dig||*p==n||(!branco(d[*p])&&d[*p]!='#'))return false;
    *valor=v;return true;
}
static bool ppm(const uint8_t *d,unsigned n,uint32_t *px,unsigned cap,imagem_info *i){
    if(n<11||d[0]!='P'||d[1]!='6'||!branco(d[2]))return false;
    unsigned p=2,w,h,m;
    if(!numero(d,n,&p,&w,IMAGEM_MAX_LARGURA)||!numero(d,n,&p,&h,IMAGEM_MAX_ALTURA)||
       !numero(d,n,&p,&m,255)||!m||!dimensoes(w,h,cap)||!branco(d[p]))return false;
    // Apenas o separador após maxval: o primeiro byte da imagem pode ser espaço.
    if(d[p]=='\r'&&p+1<n&&d[p+1]=='\n'&&n-p-2==w*h*3u)p+=2;else p++;
    if(n-p!=w*h*3u)return false;
    for(unsigned k=0;k<w*h;k++){
        unsigned r=d[p++],g=d[p++],b=d[p++];
        if(r>m||g>m||b>m)return false;
        px[k]=rgb(r*255u/m,g*255u/m,b*255u/m);
    }
    *i=(imagem_info){w,h,IMAGEM_PPM,24};return true;
}
bool imagem_decodificar(const uint8_t *dados,unsigned n,uint32_t *pixels,unsigned cap,imagem_info *info){
    if(!info)return false;
    *info=(imagem_info){0};
    if(!dados||!pixels||n<2||n>IMAGEM_MAX_BYTES)return false;
    if(dados[0]=='B'&&dados[1]=='M')return bmp(dados,n,pixels,cap,info);
    return ppm(dados,n,pixels,cap,info);
}
