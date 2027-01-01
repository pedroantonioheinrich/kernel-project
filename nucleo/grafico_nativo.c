#include "grafico_nativo.h"
#include "nativos.h"
#include "area_trabalho.h"
#include "video.h"
typedef struct {
    bool existe;uint32_t pid;unsigned inicio,fim;
    uint16_t teclas[32];
    uint32_t quadro[GRAF_L*GRAF_A],visivel[GRAF_L*GRAF_A];
} superficie;
static superficie superficies[NATIVOS_MAX];
static int selecionado=-1;
static bool ativa(unsigned s){return s<NATIVOS_MAX&&superficies[s].existe;}
static void escolher(void){
    if(selecionado>=0&&ativa((unsigned)selecionado))return;
    selecionado=-1;for(unsigned i=0;i<NATIVOS_MAX;i++)if(ativa(i)){selecionado=(int)i;break;}
}
static void proximo(void){
    escolher();if(selecionado<0)return;
    for(unsigned i=1;i<=NATIVOS_MAX;i++){unsigned s=((unsigned)selecionado+i)%NATIVOS_MAX;if(ativa(s)){selecionado=(int)s;break;}}
    area_sujar();
}
void grafico_resetar(unsigned slot){
    if(slot>=NATIVOS_MAX)return;
    superficies[slot].existe=false;superficies[slot].inicio=superficies[slot].fim=0;escolher();area_sujar();
}
int32_t grafico_abrir(unsigned slot){
    if(slot>=NATIVOS_MAX)return -22;
    superficie *s=&superficies[slot];
    if(!s->existe){
        memset(s,0,sizeof *s);const info_nativo *p=nativo_info(slot);
        if(!p)return -22;
        s->existe=true;s->pid=p->pid;
        serial_texto("GRÁFICO: superfície privada PID ");serial_numero(s->pid);serial_char('\n');
    }
    selecionado=(int)slot;area_abrir(APP_GRAFICO);return 0;
}
int32_t grafico_retangulo(unsigned slot,uint32_t pos,uint32_t dim,uint32_t rgb){
    if(!ativa(slot))return -13;
    unsigned x=pos&65535u,y=pos>>16,l=dim&65535u,a=dim>>16;
    if(x>=GRAF_L||y>=GRAF_A||!l||!a)return -22;
    if(l>GRAF_L-x)l=GRAF_L-x;
    if(a>GRAF_A-y)a=GRAF_A-y;
    uint32_t *p=superficies[slot].quadro;rgb&=0xffffffu;
    for(unsigned j=y;j<y+a;j++)for(unsigned i=x;i<x+l;i++)p[j*GRAF_L+i]=rgb;
    return 0;
}
int32_t grafico_apresentar(unsigned slot){
    if(!ativa(slot))return -13;
    superficie *s=&superficies[slot];memcpy(s->visivel,s->quadro,sizeof s->visivel);area_sujar();return 0;
}
int32_t grafico_ler_tecla(unsigned slot){
    if(!ativa(slot))return -13;
    superficie *s=&superficies[slot];if(s->inicio==s->fim)return 0;
    uint16_t t=s->teclas[s->inicio];s->inicio=(s->inicio+1)%32;return t;
}
void grafico_tecla(uint16_t tecla){
    escolher();if(selecionado<0)return;
    superficie *s=&superficies[selecionado];const info_nativo *p=nativo_info((unsigned)selecionado);
    if(!p||(p->estado!=NAT_PRONTO&&p->estado!=NAT_EXECUTANDO&&p->estado!=NAT_DORMINDO))return;
    unsigned n=(s->fim+1)%32;if(n!=s->inicio){s->teclas[s->fim]=tecla;s->fim=n;}
}
static void grafico_texto_local(unsigned slot,unsigned x,unsigned y,uint32_t cor,const char *s){
    uint32_t *p=superficies[slot].quadro;cor&=0xffffffu;
    while(*s&&x<GRAF_L){
        uint8_t c=ler_grafema(&s);
        for(unsigned linha=0;linha<ALTURA_FONTE&&y+linha<GRAF_A;linha++){
            uint8_t bits=video_fonte_bits(c,linha);
            for(unsigned i=0;i<LARGURA_FONTE&&x+i<GRAF_L;i++)if(bits&(0x80u>>i))p[(y+linha)*GRAF_L+x+i]=cor;
        }x+=LARGURA_FONTE;
    }
}
int32_t grafico_texto(unsigned slot,uint32_t pedido){
    if(!ativa(slot))return -13;
    uint32_t req[4];if(!paginacao_leitura_usuario(pedido,sizeof req))return -14;
    memcpy(req,(const void*)(uintptr_t)pedido,sizeof req);
    unsigned x=req[0]&65535u,y=req[0]>>16,n=req[3];
    if(x>=GRAF_L||y>=GRAF_A||!n||n>64)return -22;
    if(!paginacao_leitura_usuario(req[2],n))return -14;
    char texto[65];memcpy(texto,(const void*)(uintptr_t)req[2],n);texto[n]=0;
    grafico_texto_local(slot,x,y,req[1],texto);return 0;
}
bool grafico_dialogo(unsigned slot,const char *titulo,const char *texto){
    if(grafico_abrir(slot)<0)return false;
    grafico_retangulo(slot,0,GRAF_L|(GRAF_A<<16),0x102335);
    grafico_retangulo(slot,12|(18u<<16),296|(164u<<16),0xf4f6fa);
    grafico_retangulo(slot,12|(18u<<16),296|(32u<<16),0x28577c);
    grafico_texto_local(slot,22,24,0xffffff,titulo);
    char linha[35];unsigned n=0;
    for(unsigned i=0;i<3&&*texto;i++){
        n=0;unsigned ultimo_espaco=0;while(texto[n]&&n<34){if(texto[n]==' ')ultimo_espaco=n;n++;}
        if(texto[n]&&texto[n]!=' '&&ultimo_espaco)n=ultimo_espaco;
        memcpy(linha,texto,n);linha[n]=0;texto+=n;while(*texto==' ')texto++;
        grafico_texto_local(slot,22,62+i*20,0x152b3d,linha);
    }
    grafico_retangulo(slot,115|(143u<<16),90|(29u<<16),0x28577c);
    grafico_texto_local(slot,143,149,0xffffff,"OK");grafico_texto_local(slot,22,179,0xcde3ef,"Enter para confirmar");
    grafico_apresentar(slot);return true;
}
void grafico_clicar(int x,int y,int l,int a){(void)a;if(y>=2&&y<28&&x>=l-112)proximo();}
void grafico_fechar(void){
    escolher();if(selecionado<0)return;
    superficie *s=&superficies[selecionado];(void)nativo_encerrar(s->pid);
    s->existe=false;selecionado=-1;escolher();area_sujar();
}
void grafico_desenhar(int x,int y,int l,int a){
    retangulo(x,y,l,a,RGB(12,26,38));retangulo(x,y,l,29,RGB(22,48,64));escolher();
    if(selecionado<0){
        texto_grafico(x+14,y+48,"Nenhum aplicativo gráfico aberto.",RGB(225,239,241));
        texto_grafico(x+14,y+76,"Use NATIVO COBRA ou o menu Iniciar.",RGB(148,186,196));return;
    }
    const info_nativo *p=nativo_info((unsigned)selecionado);superficie *s=&superficies[selecionado];
    const char *estados[]={"Livre","Pronto","Executando","Finalizado","Falhou","Parado","Dormindo"};
    char b[12];numero_texto(s->pid,b);texto_grafico(x+10,y+5,"PID",RGB(148,186,196));texto_grafico(x+43,y+5,b,RGB(232,243,242));
    if(p){texto_limitado(x+112,y+5,p->nome,RGB(232,243,242),24);texto_grafico(x+320,y+5,estados[p->estado],RGB(91,196,176));}
    retangulo(x+l-106,y+3,100,23,RGB(34,119,121));texto_grafico(x+l-99,y+5,"Próximo >",RGB(232,243,242));
    unsigned escala=l>=GRAF_L*2&&a-29>=GRAF_A*2?2:1;
    int xx=x+(l-GRAF_L*(int)escala)/2,yy=y+29+(a-29-GRAF_A*(int)escala)/2;
    video_imagem_rgb(xx,yy,GRAF_L,GRAF_A,s->visivel,escala);
}
