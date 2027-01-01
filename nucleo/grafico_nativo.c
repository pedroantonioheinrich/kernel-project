#include "grafico_nativo.h"
#include "nativos.h"
#include "programas.h"
#include "area_trabalho.h"
#include "video.h"
typedef struct {
    bool existe;uint32_t pid;unsigned inicio,fim;
    uint16_t teclas[32];
    unsigned clique_inicio,clique_fim;uint32_t cliques[16];
    uint32_t quadro[GRAF_L*GRAF_A],visivel[GRAF_L*GRAF_A];
} superficie;
#define GRAF_SLOT_P NATIVOS_MAX
#define GRAF_SLOTS (NATIVOS_MAX+1u)
static superficie superficies[GRAF_SLOTS];
static int selecionado=-1;
static int ponteiro_slot=-1;
static uint32_t ponteiro_pid,ponteiro_valor,ponteiro_geracao;
static void ponteiro_soltar(void){ponteiro_slot=-1;ponteiro_pid=ponteiro_valor=0;}
static bool ativa(unsigned s){return s<GRAF_SLOTS&&superficies[s].existe;}
static void escolher(void){
    if(selecionado>=0&&ativa((unsigned)selecionado))return;
    selecionado=-1;for(unsigned i=0;i<GRAF_SLOTS;i++)if(ativa(i)){selecionado=(int)i;break;}
}
static void proximo(void){
    ponteiro_soltar();escolher();if(selecionado<0)return;
    for(unsigned i=1;i<=GRAF_SLOTS;i++){unsigned s=((unsigned)selecionado+i)%GRAF_SLOTS;if(ativa(s)){selecionado=(int)s;break;}}
    area_sujar();
}
void grafico_resetar(unsigned slot){
    if(slot>=NATIVOS_MAX)return;
    if(ponteiro_slot==(int)slot)ponteiro_soltar();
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
static const info_programa *grafico_info_p(uint32_t pid){
    for(unsigned i=0;i<PROG_MAX;i++){const info_programa *p=programa_info(i);if(p&&p->pid==pid)return p;}
    return 0;
}
static bool grafico_dono_p(uint32_t pid){
    return ativa(GRAF_SLOT_P)&&superficies[GRAF_SLOT_P].pid==pid;
}
int32_t p_grafico_abrir(uint32_t pid){
    const info_programa *p=grafico_info_p(pid);
    if(!p||p->estado!=PROG_EXECUTANDO)return -22;
    superficie *s=&superficies[GRAF_SLOT_P];
    if(s->existe&&s->pid!=pid){
        const info_programa *anterior=grafico_info_p(s->pid);
        if(anterior&&anterior->estado==PROG_EXECUTANDO)return -16;
        s->existe=false;
    }
    if(!s->existe){
        memset(s,0,sizeof *s);s->existe=true;s->pid=pid;
        serial_texto("GRÁFICO: superfície P privada PID ");serial_numero(pid);serial_linha("");
    }
    selecionado=GRAF_SLOT_P;area_abrir(APP_GRAFICO);return 0;
}
int32_t p_grafico_retangulo(uint32_t pid,int32_t x,int32_t y,int32_t l,int32_t a,int32_t cor){
    if(!grafico_dono_p(pid))return -13;
    if(x<0||y<0||x>=GRAF_L||y>=GRAF_A||l<=0||a<=0||cor<0||cor>0xffffff)return -22;
    if(l>GRAF_L-x)l=GRAF_L-x;
    if(a>GRAF_A-y)a=GRAF_A-y;
    return grafico_retangulo(GRAF_SLOT_P,(uint32_t)x|((uint32_t)y<<16),(uint32_t)l|((uint32_t)a<<16),(uint32_t)cor);
}
int32_t p_grafico_apresentar(uint32_t pid){
    return grafico_dono_p(pid)?grafico_apresentar(GRAF_SLOT_P):-13;
}
int32_t p_grafico_tecla(uint32_t pid){
    return grafico_dono_p(pid)?grafico_ler_tecla(GRAF_SLOT_P):-13;
}
int32_t p_grafico_fechar(uint32_t pid){
    if(!grafico_dono_p(pid))return -13;
    if(ponteiro_slot==GRAF_SLOT_P)ponteiro_soltar();
    memset(&superficies[GRAF_SLOT_P],0,sizeof superficies[GRAF_SLOT_P]);escolher();area_sujar();return 0;
}
void grafico_tecla(uint16_t tecla){
    escolher();if(selecionado<0)return;
    superficie *s=&superficies[selecionado];
    if(selecionado==GRAF_SLOT_P){const info_programa *p=grafico_info_p(s->pid);if(!p||p->estado!=PROG_EXECUTANDO)return;}
    else{const info_nativo *p=nativo_info((unsigned)selecionado);
        if(!p||(p->estado!=NAT_PRONTO&&p->estado!=NAT_EXECUTANDO&&p->estado!=NAT_DORMINDO))return;}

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
int32_t p_grafico_texto(uint32_t pid,int32_t x,int32_t y,int32_t cor,const char *texto){
    if(!grafico_dono_p(pid))return -13;
    if(!texto||x<0||y<0||x>=GRAF_L||y>=GRAF_A||cor<0||cor>0xffffff||comprimento(texto)>64)return -22;
    grafico_texto_local(GRAF_SLOT_P,(unsigned)x,(unsigned)y,(uint32_t)cor,texto);return 0;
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
static unsigned grafico_escala(int l,int a){
    unsigned x=l>0?(unsigned)l/GRAF_L:0,y=a>29?(unsigned)(a-29)/GRAF_A:0;
    unsigned e=x<y?x:y;return e<1?1:e>4?4:e;
}
static void ponto_slot(unsigned slot,int x,int y,uint32_t cor){
    if(x>=0&&x<GRAF_L&&y>=0&&y<GRAF_A)superficies[slot].quadro[(unsigned)y*GRAF_L+(unsigned)x]=cor;
}
int32_t grafico_linha_slot(unsigned slot,uint32_t inicio,uint32_t fim,uint32_t cor){
    if(!ativa(slot))return -13;
    int x=(int)(inicio&65535u),y=(int)(inicio>>16),fx=(int)(fim&65535u),fy=(int)(fim>>16);
    if(x>=GRAF_L||fx>=GRAF_L||y>=GRAF_A||fy>=GRAF_A||cor>0xffffff)return -22;
    int dx=fx>x?fx-x:x-fx,dy=fy>y?y-fy:fy-y,ex=x<fx?1:-1,ey=y<fy?1:-1,erro=dx+dy;
    for(;;){ponto_slot(slot,x,y,cor);if(x==fx&&y==fy)break;
        int e=2*erro;if(e>=dy){erro+=dy;x+=ex;}if(e<=dx){erro+=dx;y+=ey;}
    }return 0;
}
int32_t grafico_circulo_slot(unsigned slot,uint32_t pos,uint32_t raio,uint32_t cor){
    if(!ativa(slot))return -13;
    int x=(int)(pos&65535u),y=(int)(pos>>16);
    if(x>=GRAF_L||y>=GRAF_A||raio>GRAF_L||cor>0xffffff)return -22;
    int i=(int)raio,j=0,erro=1-i;
    while(i>=j){
        ponto_slot(slot,x+i,y+j,cor);ponto_slot(slot,x+j,y+i,cor);
        ponto_slot(slot,x-j,y+i,cor);ponto_slot(slot,x-i,y+j,cor);
        ponto_slot(slot,x-i,y-j,cor);ponto_slot(slot,x-j,y-i,cor);
        ponto_slot(slot,x+j,y-i,cor);ponto_slot(slot,x+i,y-j,cor);
        j++;if(erro<0)erro+=2*j+1;else{i--;erro+=2*(j-i)+1;}
    }return 0;
}
int32_t grafico_ler_clique(unsigned slot){
    if(!ativa(slot))return -13;
    superficie *s=&superficies[slot];if(s->clique_inicio==s->clique_fim)return 0;
    uint32_t c=s->cliques[s->clique_inicio];s->clique_inicio=(s->clique_inicio+1)%16;return (int32_t)c;
}
int32_t grafico_fechar_slot(unsigned slot){
    if(slot>=NATIVOS_MAX||!ativa(slot))return -13;
    if(ponteiro_slot==(int)slot)ponteiro_soltar();
    memset(&superficies[slot],0,sizeof superficies[slot]);escolher();area_sujar();return 0;
}
int32_t p_grafico_linha(uint32_t pid,int32_t x,int32_t y,int32_t fx,int32_t fy,int32_t cor){
    if(!grafico_dono_p(pid))return -13;
    if(x<0||x>=GRAF_L||fx<0||fx>=GRAF_L||y<0||y>=GRAF_A||fy<0||fy>=GRAF_A||cor<0||cor>0xffffff)return -22;
    return grafico_linha_slot(GRAF_SLOT_P,(uint32_t)x|((uint32_t)y<<16),(uint32_t)fx|((uint32_t)fy<<16),(uint32_t)cor);
}
int32_t p_grafico_circulo(uint32_t pid,int32_t x,int32_t y,int32_t r,int32_t cor){
    if(!grafico_dono_p(pid))return -13;
    if(x<0||x>=GRAF_L||y<0||y>=GRAF_A||r<0||r>GRAF_L||cor<0||cor>0xffffff)return -22;
    return grafico_circulo_slot(GRAF_SLOT_P,(uint32_t)x|((uint32_t)y<<16),(uint32_t)r,(uint32_t)cor);
}
int32_t p_grafico_clique(uint32_t pid){return grafico_dono_p(pid)?grafico_ler_clique(GRAF_SLOT_P):-13;}

/* Nunca retorna coordenadas de outras janelas/processos. O gesto precisa
 * começar dentro do canvas; sair dele ou perder foco cancela o gesto. */
int32_t grafico_ler_ponteiro(unsigned slot){
    if(!ativa(slot))return -13;
    if(ponteiro_slot!=(int)slot||selecionado!=(int)slot||ponteiro_pid!=superficies[slot].pid)return 0;
    return (int32_t)ponteiro_valor;
}
bool p_grafico_ativo(uint32_t pid){return grafico_dono_p(pid)&&selecionado==GRAF_SLOT_P;}
int32_t p_grafico_ponteiro(uint32_t pid){return grafico_dono_p(pid)?grafico_ler_ponteiro(GRAF_SLOT_P):-13;}
void grafico_mouse(int x,int y,int l,int a,bool pressionado,bool inicio){
    escolher();
    if(!pressionado||selecionado<0||l<=0||a<=29){ponteiro_soltar();return;}
    superficie *s=&superficies[selecionado];
    unsigned escala=grafico_escala(l,a);
    int xx=(l-GRAF_L*(int)escala)/2,yy=29+(a-29-GRAF_A*(int)escala)/2;
    if(y<29||x<xx||y<yy||x>=xx+GRAF_L*(int)escala||y>=yy+GRAF_A*(int)escala){ponteiro_soltar();return;}
    if(inicio){
        ponteiro_slot=selecionado;ponteiro_pid=s->pid;
        ponteiro_geracao=ponteiro_geracao%127u+1u;
    }
    if(ponteiro_slot!=selecionado||ponteiro_pid!=s->pid){ponteiro_soltar();return;}
    unsigned cx=(unsigned)(x-xx)/escala,cy=(unsigned)(y-yy)/escala;
    ponteiro_valor=ponteiro_geracao*16777216u+1u+cx+cy*65536u;
}
void grafico_clicar(int x,int y,int l,int a){
    if(y>=2&&y<28&&x>=l-112){proximo();return;}
    escolher();if(selecionado<0)return;
    superficie *s=&superficies[selecionado];
    if(selecionado==GRAF_SLOT_P){
        const info_programa *p=grafico_info_p(s->pid);if(!p||p->estado!=PROG_EXECUTANDO)return;
    }else{
        const info_nativo *p=nativo_info((unsigned)selecionado);
        if(!p||(p->estado!=NAT_PRONTO&&p->estado!=NAT_EXECUTANDO&&p->estado!=NAT_DORMINDO))return;
    }
    unsigned escala=grafico_escala(l,a);
    int xx=(l-GRAF_L*(int)escala)/2,yy=29+(a-29-GRAF_A*(int)escala)/2;
    if(y<29||x<xx||y<yy||x>=xx+GRAF_L*(int)escala||y>=yy+GRAF_A*(int)escala)return;
    unsigned cx=(unsigned)(x-xx)/escala,cy=(unsigned)(y-yy)/escala,n=(s->clique_fim+1)%16;
    if(n!=s->clique_inicio){s->cliques[s->clique_fim]=1u+cx+cy*65536u;s->clique_fim=n;}
}

void grafico_fechar(void){
    ponteiro_soltar();escolher();if(selecionado<0)return;
    superficie *s=&superficies[selecionado];if(selecionado==GRAF_SLOT_P)(void)programa_parar(s->pid);else (void)nativo_encerrar(s->pid);
    s->existe=false;selecionado=-1;escolher();area_sujar();
}
void grafico_desenhar(int x,int y,int l,int a){
    retangulo(x,y,l,a,RGB(12,26,38));retangulo(x,y,l,29,RGB(22,48,64));escolher();
    if(selecionado<0){
        texto_grafico(x+14,y+48,"Nenhum aplicativo gráfico aberto.",RGB(225,239,241));
        texto_grafico(x+14,y+76,"Use NATIVO COBRA ou programa P gráfico.",RGB(148,186,196));return;
    }
    superficie *s=&superficies[selecionado];
    const char *estados[]={"Livre","Pronto","Executando","Finalizado","Falhou","Parado","Dormindo"};
    const char *estados_p[]={"Livre","Executando","Finalizado","Falhou","Parado"};
    char b[12];numero_texto(s->pid,b);texto_grafico(x+10,y+5,selecionado==GRAF_SLOT_P?"P ID":"PID",RGB(148,186,196));texto_grafico(x+50,y+5,b,RGB(232,243,242));
    if(selecionado==GRAF_SLOT_P){
        const info_programa *p=grafico_info_p(s->pid);
        if(p){texto_limitado(x+112,y+5,p->nome,RGB(232,243,242),24);texto_grafico(x+320,y+5,estados_p[p->estado],RGB(91,196,176));}
        else texto_grafico(x+112,y+5,"Programa P encerrado",RGB(232,243,242));
    }else{const info_nativo *p=nativo_info((unsigned)selecionado);
        if(p){texto_limitado(x+112,y+5,p->nome,RGB(232,243,242),24);texto_grafico(x+320,y+5,estados[p->estado],RGB(91,196,176));}}

    retangulo(x+l-106,y+3,100,23,RGB(34,119,121));texto_grafico(x+l-99,y+5,"Próximo >",RGB(232,243,242));
    unsigned escala=grafico_escala(l,a);
    int xx=x+(l-GRAF_L*(int)escala)/2,yy=y+29+(a-29-GRAF_A*(int)escala)/2;
    video_imagem_rgb(xx,yy,GRAF_L,GRAF_A,s->visivel,escala);
}
