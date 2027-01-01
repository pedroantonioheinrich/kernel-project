#include "area_trabalho.h"
#include "identidade.h"
#include "video.h"
#include "arquitetura.h"
#include "entrada.h"
#include "brsh.h"
#include "aplicativos.h"
#include "manual.h"
#include "grafico_nativo.h"
#include "nativos.h"
#include "programas.h"
#include "console_usuario.h"
#include "arquivos.h"
#include "paginacao.h"
#include "navegador.h"
#include "marca.h"
#include "tema.h"
#include "rtc.h"
#include "clipboard.h"
#include "rede.h"
#include "energia.h"
typedef struct {int x,y,l,a;bool aberta;const char *titulo;} janela;
static janela janelas[TOTAL_APPS],salvas[TOTAL_APPS];
static bool minimizadas[TOTAL_APPS],maximizadas[TOTAL_APPS];
static unsigned encaixes[TOTAL_APPS];
static enum aplicativo_id ordem[TOTAL_APPS];
static int foco=APP_TERMINAL,arrastando=-1,desloc_x,desloc_y,arraste_x,arraste_y;
static bool arraste_moveu;
static int ultimo_titulo=-1,ultimo_titulo_x,ultimo_titulo_y;static uint32_t ultimo_titulo_pulso;
static int redimensionando=-1,resize_inicio_l,resize_inicio_a,resize_inicio_x,resize_inicio_y;
static const int min_l[TOTAL_APPS]={420,580,320,600,650,620,360,520};
static const int min_a[TOTAL_APPS]={220,340,300,380,380,360,260,340};
static bool suja=true,ultimo_botao,menu_aberto,config_aberta,desktop_recolhido,energia_aberta;
static const char *energia_mensagem;
static char config_mensagem[80];
static uint32_t ultimo_quadro=UINT32_MAX;
typedef struct {int x,y,l,a;} area_hover;
static area_hover hovers[128];
static unsigned hovers_n;
static bool hovers_excedeu;
static int hover_x,hover_y;
static borda_mouse bordas_mouse[MOUSE_BORDAS_MAX];
void area_hover_registrar(int x,int y,int l,int a){
    if(l<=0||a<=0)return;
    if(hovers_n>=sizeof hovers/sizeof *hovers){hovers_excedeu=true;return;}
    hovers[hovers_n++]=(area_hover){x,y,l,a};
}
static bool hover_dentro(const area_hover *h,int x,int y){
    return x>=h->x&&x<h->x+h->l&&y>=h->y&&y<h->y+h->a;
}
static bool hover_mudou(int x,int y){
    if(x==hover_x&&y==hover_y)return false;
    if(hovers_excedeu)return true;
    for(unsigned i=0;i<hovers_n;i++)
        if(hover_dentro(&hovers[i],x,y)!=hover_dentro(&hovers[i],hover_x,hover_y))return true;
    return false;
}
#define painel (TEMA_SUPERFICIE)
#define claro (TEMA_TEXTO)
#define menta (TEMA_ACENTO)
#define muted (TEMA_SUAVE)
static const char *nomes[TOTAL_APPS]={"Terminal","Editor","Calculadora","Monitor","Arquivos","Manual","Gráficos","Navegador"};
static const uint32_t cores[TOTAL_APPS]={RGB(55,119,152),RGB(65,139,115),RGB(124,95,179),RGB(64,126,183),RGB(197,149,63),RGB(57,145,130),RGB(122,89,181),RGB(22,132,150)};
static int limitar(int v,int lo,int hi){if(hi<lo)return lo;return v<lo?lo:v>hi?hi:v;}
static int minimo(int a,int b){return a<b?a:b;}
static int passo_barra(void){return video_largura()>=1400?132:(video_largura()-80)/TOTAL_APPS;}
static int inicio_barra(void){return video_largura()>=1400?(video_largura()-TOTAL_APPS*passo_barra())/2:10;}
static bool visivel(int id){return !desktop_recolhido&&janelas[id].aberta&&!minimizadas[id];}
void area_sujar(void){suja=true;}
static void foco_proximo(void){foco=-1;for(int i=TOTAL_APPS-1;i>=0;i--)if(visivel(ordem[i])){foco=ordem[i];break;}}
void area_abrir(enum aplicativo_id app){
    if(app>=TOTAL_APPS)return;
    menu_aberto=false;desktop_recolhido=false;janelas[app].aberta=true;minimizadas[app]=false;
    unsigned pos=0;while(pos<TOTAL_APPS&&ordem[pos]!=app)pos++;
    if(pos<TOTAL_APPS){for(unsigned i=pos;i+1<TOTAL_APPS;i++)ordem[i]=ordem[i+1];ordem[TOTAL_APPS-1]=app;}
    foco=app;if(app==APP_NAVEGADOR)navegador_abrir();area_sujar();serial_texto("JANELA: ");serial_linha(nomes[app]);
}
static void restaurar_geometria(int id){
    if(maximizadas[id]||encaixes[id]){janelas[id]=salvas[id];maximizadas[id]=false;encaixes[id]=0;}
}
static void fechar(int id){
    if(redimensionando==id)redimensionando=-1;
    if(arrastando==id)arrastando=-1;
    if(id==APP_TERMINAL)console_usuario_cancelar();
    if(id==APP_GRAFICO)grafico_fechar();
    if(id==APP_NAVEGADOR)navegador_fechar();
    restaurar_geometria(id);janelas[id].aberta=false;minimizadas[id]=false;foco_proximo();area_sujar();
}
static void minimizar(int id){
    minimizadas[id]=true;foco_proximo();area_sujar();serial_texto("JANELA: minimizada ");serial_linha(nomes[id]);
}
void area_recolher(enum aplicativo_id app){if(app<TOTAL_APPS&&visivel(app))minimizar(app);}
static void maximizar(int id){
    if(maximizadas[id]){restaurar_geometria(id);serial_texto("JANELA: restaurada ");serial_linha(nomes[id]);}
    else{if(encaixes[id])restaurar_geometria(id);salvas[id]=janelas[id];maximizadas[id]=true;janela *j=&janelas[id];j->x=8;j->y=53;j->l=video_largura()-16;j->a=video_altura()-101;serial_texto("JANELA: maximizada ");serial_linha(nomes[id]);}
    area_sujar();
}
static void encaixar(int id,unsigned lado){
    if(id<0||id>=TOTAL_APPS||!visivel(id))return;
    if(lado==0){restaurar_geometria(id);serial_linha("JANELA: encaixe restaurado");area_sujar();return;}
    int l=video_largura(),a=video_altura(),w=(l-24)/2;
    if(w<min_l[id]||a-101<min_a[id]){serial_linha("JANELA: resolução insuficiente para encaixe");return;}
    if(encaixes[id]==lado){encaixar(id,0);return;}
    restaurar_geometria(id);salvas[id]=janelas[id];encaixes[id]=lado;
    janela *j=&janelas[id];j->x=lado==1?8:l/2+4;j->y=53;j->l=w;j->a=a-101;
    serial_texto("JANELA: encaixe ");serial_texto(lado==1?"esquerda ":"direita ");serial_linha(nomes[id]);area_sujar();
}
void area_iniciar(void){
    int l=video_largura(),a=video_altura();
    janelas[0]=(janela){18,61,l-36,a-119,true,"Terminal brsh"};
    janelas[1]=(janela){42,76,minimo(l-80,l>=1400?1320:l>=1000?900:650),minimo(a-145,a>=900?820:a>=700?600:420),false,"Furya Code | Editor"};
    janelas[2]=(janela){(l-340)/2,96,340,minimo(a-150,340),false,"Calculadora"};
    janelas[3]=(janela){(l-minimo(l-60,l>=1000?880:660))/2,72,minimo(l-60,l>=1000?880:660),minimo(a-125,a>=700?600:460),false,"Monitor do sistema"};
    janelas[4]=(janela){(l-minimo(l-64,l>=1000?900:680))/2,71,minimo(l-64,l>=1000?900:680),minimo(a-124,a>=700?590:455),false,"Explorador de arquivos"};
    janelas[5]=(janela){18,54,l-36,a-108,false,"Manual do " SISTEMA_NOME " | referência integrada"};
    janelas[6]=(janela){(l-minimo(l-40,l>=1400?1320:680))/2,55,minimo(l-40,l>=1400?1320:680),minimo(a-104,a>=900?870:470),false,"Aplicativo nativo | superfície protegida"};
    janelas[7]=(janela){18,54,l-36,a-108,false,"Furya Web | Navegador"};
    for(unsigned i=0;i<TOTAL_APPS;i++){ordem[i]=(enum aplicativo_id)i;minimizadas[i]=maximizadas[i]=false;encaixes[i]=0;}
    area_abrir(APP_TERMINAL);
}
static const char *config_temas[]={"furya","nebula","ambar"};
void area_configurar(void){
    config_aberta=true;menu_aberto=false;arrastando=redimensionando=-1;
    copiar_texto(config_mensagem,"Personalize o sistema sem sair do aplicativo atual.",sizeof config_mensagem);
    serial_linha("CONFIG: painel aberto");area_sujar();
}
static void config_fechar(void){config_aberta=false;serial_linha("CONFIG: painel fechado");area_sujar();}
static void config_tema(unsigned i){
    int r=tema_definir(config_temas[i]);
    copiar_texto(config_mensagem,r==2?"Tema aplicado e salvo no disco virtual.":"Tema aplicado somente nesta sessão.",sizeof config_mensagem);
    serial_texto("CONFIG: tema ");serial_linha(config_temas[i]);area_sujar();
}
static void config_teclado(bool br){
    int r=teclado_configurar(br);copiar_texto(config_mensagem,r==2?"Teclado aplicado e salvo no disco virtual.":"Teclado aplicado somente nesta sessão.",sizeof config_mensagem);
    serial_linha(br?"CONFIG: teclado ABNT2":"CONFIG: teclado US");area_sujar();
}
static void config_papel(void){
    static const char *papeis[]={"aurora","grade","minimal"};
    int r=papel_definir(papeis[(papel_indice()+1)%3]);
    copiar_texto(config_mensagem,r==2?"Papel de parede salvo.":"Papel aplicado somente nesta sessão.",sizeof config_mensagem);
    serial_texto("CONFIG: papel ");serial_linha(papel_nome());area_sujar();
}
static void config_tecla(uint16_t t){
    if(t==TECLA_ESC)config_fechar();
    else if(t>='1'&&t<='3')config_tema(t-'1');
    else if(t=='4'||t=='5')config_teclado(t=='4');
    else if(t=='7')config_papel();
    else if(t=='6'){clipboard_limpar();copiar_texto(config_mensagem,"Área de transferência limpa.",sizeof config_mensagem);serial_linha("CONFIG: transferência limpa");area_sujar();}

}
static void config_dim(int *x,int *y,int *w,int *h){
    *w=minimo(video_largura()-36,606);*h=minimo(video_altura()-94,336);
    *x=(video_largura()-*w)/2;*y=(video_altura()-*h)/2;
}
static void config_clicar(int mx,int my){
    int x,y,w,h;config_dim(&x,&y,&w,&h);int px=mx-x,py=my-y;
    if((px<0||px>=w||py<0||py>=h)||(px>=w-44&&py<42)){config_fechar();return;}
    if(py>=7&&py<35&&px>=w-208&&px<w-51){config_papel();return;}
    if(py>=75&&py<170){
        int cw=(w-50)/3;
        for(unsigned i=0;i<3;i++)if(px>=17+(int)i*(cw+8)&&px<17+(int)i*(cw+8)+cw){config_tema(i);return;}
    }
    if(py>=207&&py<248){
        int cw=(w-42)/2;
        if(px>=17&&px<17+cw)config_teclado(true);
        else if(px>=25+cw&&px<25+2*cw)config_teclado(false);
    }
}
static int energia_x(void){return video_largura()-395;}
static void energia_abrir(void){
    energia_aberta=true;menu_aberto=config_aberta=false;arrastando=redimensionando=-1;
    energia_mensagem="Salve os arquivos antes de encerrar a sessão.";
    serial_linha("ENERGIA: confirmação aberta");area_sujar();
}
static void energia_cancelar(void){energia_aberta=false;serial_linha("ENERGIA: cancelado");area_sujar();}
static void energia_confirmar(void){energia_mensagem=energia_desligar();area_sujar();}
static void energia_dim(int *x,int *y,int *w,int *h){
    *w=minimo(video_largura()-36,490);*h=176;
    *x=(video_largura()-*w)/2;*y=(video_altura()-*h)/2;
}
static void energia_clicar(int mx,int my){
    int x,y,w,h;energia_dim(&x,&y,&w,&h);int px=mx-x,py=my-y;
    if(py>=h-53&&py<h-14){
        if(px>=w-150&&px<w-16){energia_confirmar();return;}
        if(px>=w-294&&px<w-158){energia_cancelar();return;}
    }
}
static void energia_desenhar(void){
    int x,y,w,h;energia_dim(&x,&y,&w,&h);
    retangulo_arredondado(x-4,y-4,w+8,h+8,12,RGB(9,15,21));
    retangulo_arredondado(x,y,w,h,10,TEMA_SUPERFICIE);moldura(x,y,w,h,TEMA_DESTAQUE);
    ui_texto(x+20,y+14,"Desligar o Furya OS?",claro,w-40,0);
    ui_texto(x+20,y+47,energia_mensagem,muted,w-40,0);
    ui_texto(x+20,y+75,"Alterações não salvas serão perdidas.",muted,w-40,0);
    retangulo_arredondado(x+w-294,y+h-53,136,39,7,TEMA_SUPERFICIE2);
    ui_texto(x+w-280,y+h-44,"Cancelar (Esc)",claro,118,0);
    retangulo_arredondado(x+w-150,y+h-53,134,39,7,RGB(157,47,63));
    ui_texto(x+w-137,y+h-44,"Desligar (D)",RGB(255,255,255),120,0);
}
static void menu_alternar(void);
static void menu_tecla(uint16_t t);
static void alternar_janela(void){
    menu_aberto=false;desktop_recolhido=false;
    for(int i=TOTAL_APPS-1;i>=0;i--){int id=ordem[i];if(id!=foco&&janelas[id].aberta){area_abrir((enum aplicativo_id)id);serial_linha("JANELA: Alt+Tab");return;}}
    area_sujar();
}
void area_tecla(uint16_t t){
    if(energia_aberta){if(t==TECLA_ESC||t==10)energia_cancelar();else if(t=='d'||t=='D')energia_confirmar();return;}
    if(t==TECLA_F12&&!config_aberta){
        desktop_recolhido=!desktop_recolhido;menu_aberto=false;arrastando=redimensionando=-1;
        serial_linha(desktop_recolhido?"DESKTOP: área de trabalho visível":"DESKTOP: janelas restauradas");area_sujar();return;
    }
    if(config_aberta){config_tecla(t);return;}
    if(t==TECLA_ALT_TAB){alternar_janela();return;}
    if(t==TECLA_ALT_F4){
        if(menu_aberto){menu_aberto=false;area_sujar();}
        else if(foco>=0&&visivel(foco)){fechar(foco);serial_linha("JANELA: Alt+F4");}
        return;
    }
    if(t==TECLA_ENCAIXAR_ESQ||t==TECLA_ENCAIXAR_DIR||t==TECLA_ENCAIXAR_RESTAURAR||t==TECLA_ENCAIXAR_MAX){
        if(foco>=0&&visivel(foco)){
            if(t==TECLA_ENCAIXAR_MAX){if(!maximizadas[foco])maximizar(foco);}
            else encaixar(foco,t==TECLA_ENCAIXAR_ESQ?1u:t==TECLA_ENCAIXAR_DIR?2u:0u);
        }
        return;
    }
    if(t==TECLA_MENU){menu_alternar();return;}
    if(menu_aberto){if(t>=TECLA_F1&&t<=TECLA_F11)menu_aberto=false;else{menu_tecla(t);return;}}
    if(t>=TECLA_F1&&t<=TECLA_F4){area_abrir((enum aplicativo_id)(t-TECLA_F1));return;}
    if(t==TECLA_F8){area_abrir(APP_ARQUIVOS);return;}
    if(t==TECLA_F9){area_abrir(APP_MANUAL);return;}
    if(t==TECLA_F10){area_abrir(APP_GRAFICO);return;}
    if(t==TECLA_F11){area_abrir(APP_NAVEGADOR);return;}
    if(desktop_recolhido)return;
    if(foco==APP_TERMINAL)brsh_tecla(t);else if(foco==APP_MANUAL)manual_tecla(t);else if(foco==APP_GRAFICO)grafico_tecla(t);else if(foco==APP_NAVEGADOR)navegador_tecla(t);else if(foco>=0)aplicativo_tecla((enum aplicativo_id)foco,t);
}
typedef struct{const char *nome,*detalhe;enum aplicativo_id app;} entrada_menu;
static const entrada_menu menu[]={
    {"Terminal brsh","F1 | comandos",APP_TERMINAL},
    {"Editor de código","F2 | LinguagemP",APP_EDITOR},
    {"Calculadora","F3 | operações",APP_CALCULADORA},
    {"Monitor","F4 | processos",APP_MONITOR},
    {"Arquivos","F8 | BRFS",APP_ARQUIVOS},
    {"Manual","F9 | aprender",APP_MANUAL},
    {"Gráficos","F10 | apps nativos",APP_GRAFICO},
    {"Jogar cobrinha","C | modo usuário",TOTAL_APPS},
    {"Furya Draw","P | desenho livre",TOTAL_APPS+1},
    {"Furya Dev","P | dados publicos",TOTAL_APPS+2},
    {"Furya Web","F11 | navegador",APP_NAVEGADOR},
    {"Desligar","Encerrar a máquina virtual",TOTAL_APPS+3}
};
#define MENU_N ((int)(sizeof menu/sizeof menu[0]))
static char menu_filtro[32];static unsigned menu_len,menu_total,menu_pos,menu_inicio;
static unsigned menu_resultados[MENU_N];
static uint8_t menu_ascii(uint8_t c){
    if(c>='A'&&c<='Z')return c+32;
    if(c>=0xc0&&c<=0xc5)return 'a';
    if(c>=0xe0&&c<=0xe5)return 'a';
    if(c==0xc7||c==0xe7)return 'c';
    if((c>=0xc8&&c<=0xcb)||(c>=0xe8&&c<=0xeb))return 'e';
    if((c>=0xcc&&c<=0xcf)||(c>=0xec&&c<=0xef))return 'i';
    if((c>=0xd2&&c<=0xd6)||(c>=0xf2&&c<=0xf6))return 'o';
    if((c>=0xd9&&c<=0xdc)||(c>=0xf9&&c<=0xfc))return 'u';
    return c;
}
static bool menu_contem(const char *s,const char *q){
    char simplificado[96];unsigned n=0,m=comprimento(q);
    for(unsigned i=0;s[i]&&n+1<sizeof simplificado;i++){
        uint8_t c=(uint8_t)s[i];if(c==0xc3&&((uint8_t)s[i+1]&0xc0)==0x80)c=(uint8_t)(0xc0|((uint8_t)s[++i]&63));
        simplificado[n++]=(char)menu_ascii(c);
    }
    if(m>n)return false;
    for(unsigned i=0;i+m<=n;i++){
        unsigned j=0;while(j<m&&simplificado[i+j]==q[j])j++;
        if(j==m)return true;
    }return false;
}
static unsigned menu_visiveis(void){
    int n=(video_altura()-42-111-32)/32;return (unsigned)(n>0?n:1);
}
static void menu_ajustar(void){
    unsigned v=menu_visiveis();
    if(menu_pos<menu_inicio)menu_inicio=menu_pos;
    else if(menu_pos>=menu_inicio+v)menu_inicio=menu_pos-v+1;
    unsigned max=menu_total>v?menu_total-v:0;
    if(menu_inicio>max)menu_inicio=max;
}
static void menu_filtrar(void){
    menu_total=menu_pos=menu_inicio=0;
    for(unsigned i=0;i<MENU_N;i++)if(menu_contem(menu[i].nome,menu_filtro)||menu_contem(menu[i].detalhe,menu_filtro))menu_resultados[menu_total++]=i;
    area_sujar();
}
static void menu_alternar(void){
    menu_aberto=!menu_aberto;
    if(menu_aberto){menu_filtro[0]=0;menu_len=0;menu_filtrar();serial_linha("MENU: aberto");}
    else area_sujar();
}
static void menu_selecionar(int i){
    if(i<0||i>=MENU_N)return;
    menu_aberto=false;serial_texto("MENU: abrir ");serial_linha(menu[i].nome);area_sujar();
    if(menu[i].app==TOTAL_APPS+3){energia_abrir();return;}
    if(menu[i].app==TOTAL_APPS){if(arquivos_obter("/apps/cobra.brx"))nativo_iniciar_arquivo("/apps/cobra.brx");else nativo_iniciar("cobra");}
    else if(menu[i].app==TOTAL_APPS+1||menu[i].app==TOTAL_APPS+2){
        const char *caminho,*fonte=programa_exemplo(menu[i].app==TOTAL_APPS+1?"desenho":"dev",&caminho);
        for(unsigned j=0;j<PROG_MAX;j++){const info_programa *p=programa_info(j);if(p&&p->estado==PROG_EXECUTANDO&&!strcmp(p->nome,caminho)){area_abrir(APP_GRAFICO);return;}}
        if(fonte&&!programa_iniciar(caminho,fonte))area_abrir(APP_TERMINAL);
    }else area_abrir(menu[i].app);
}
static void menu_tecla(uint16_t t){
    if(t==TECLA_ESC){menu_aberto=false;area_sujar();return;}
    if(t==TECLA_CIMA&&menu_pos)menu_pos--;
    else if(t==TECLA_BAIXO&&menu_pos+1<menu_total)menu_pos++;
    else if(t==TECLA_HOME)menu_pos=0;
    else if(t==TECLA_END&&menu_total)menu_pos=menu_total-1;
    else if(t==10&&menu_total){menu_selecionar((int)menu_resultados[menu_pos]);return;}
    else if(t==8&&menu_len){menu_filtro[--menu_len]=0;menu_filtrar();return;}
    else if((t>=32&&t<256&&t!=127)&&menu_len+1<sizeof menu_filtro){menu_filtro[menu_len++]=(char)menu_ascii((uint8_t)t);menu_filtro[menu_len]=0;menu_filtrar();return;}
    menu_ajustar();area_sujar();
}
static bool dentro(janela *j,int x,int y){return x>=j->x&&x<j->x+j->l&&y>=j->y&&y<j->y+j->a;}
static int atalhos_x(int i){return 24+(i%2)*116;}
static int atalhos_y(int i){return 90+(i/2)*76;}
static void evento_mouse(estado_mouse m,uint32_t pulso){
    if(!m.disponivel)return;
    if(m.esquerdo!=ultimo_botao||m.roda)suja=true;
    if(energia_aberta){if(m.esquerdo&&!ultimo_botao)energia_clicar(m.x,m.y);ultimo_botao=m.esquerdo;return;}
    if(config_aberta){if(m.esquerdo&&!ultimo_botao)config_clicar(m.x,m.y);ultimo_botao=m.esquerdo;return;}
    if(m.roda&&menu_aberto&&!m.esquerdo&&menu_total){
        int novo=(int)menu_pos+m.roda;menu_pos=(unsigned)limitar(novo,0,(int)menu_total-1);menu_ajustar();area_sujar();
    }
    if(m.roda&&!menu_aberto&&!m.esquerdo&&arrastando<0&&redimensionando<0){
        for(int i=TOTAL_APPS-1;i>=0;i--){
            int id=ordem[i];janela *j=&janelas[id];
            if(!visivel(id)||!dentro(j,m.x,m.y))continue;
            if(m.y>=j->y+30){
                if(id==APP_NAVEGADOR)navegador_rolar(m.roda);
                else if(id==APP_MANUAL)manual_rolar(m.roda);
                else if(id==APP_TERMINAL)brsh_rolar(m.roda);
                else aplicativo_rolar((enum aplicativo_id)id,m.x-j->x,m.y-j->y-30,j->a-30,m.roda);
            }
            break;
        }
    }
    if(m.esquerdo&&!ultimo_botao){
        int h=video_altura(),y=m.y,x=m.x;int titulo_anterior=ultimo_titulo;ultimo_titulo=-1;
        if(y<46&&x>=energia_x()&&x<energia_x()+105){energia_abrir();}
        else if(y<46&&x<122){menu_alternar();}
        else if(y<46&&x>=video_largura()-180){area_configurar();}
        else if(menu_aberto){
            if(x>=10&&x<310&&y>=111&&(unsigned)((y-111)/32)<menu_visiveis()&&menu_inicio+(unsigned)((y-111)/32)<menu_total)menu_selecionar((int)menu_resultados[menu_inicio+(unsigned)((y-111)/32)]);
            else if(!(x>=10&&x<310&&y>=47&&y<111)){menu_aberto=false;area_sujar();}
        }
        else if(y>=h-42&&x>=video_largura()-76){area_tecla(TECLA_F12);}
        else if(y>=h-42){for(int i=0;i<TOTAL_APPS;i++){int bx=inicio_barra()+i*passo_barra();if(x>=bx&&x<bx+passo_barra()-7){area_abrir((enum aplicativo_id)i);break;}}}
        else {
            bool atingiu=false;
            for(int i=TOTAL_APPS-1;i>=0;i--){
                int id=ordem[i];janela *j=&janelas[id];if(!visivel(id)||!dentro(j,x,y))continue;
                atingiu=true;
                if(y<j->y+30&&x>=j->x+j->l-32){fechar(id);break;}
                if(foco!=id)area_abrir((enum aplicativo_id)id);
                if(y<j->y+30&&x>=j->x+j->l-62){maximizar(id);break;}
                if(y<j->y+30&&x>=j->x+j->l-92){minimizar(id);break;}
                if(!maximizadas[id]&&!encaixes[id]&&x>=j->x+j->l-13&&y>=j->y+j->a-13){
                    redimensionando=id;resize_inicio_x=x;resize_inicio_y=y;resize_inicio_l=j->l;resize_inicio_a=j->a;arrastando=-1;
                }
                else if(y<j->y+30){
                    uint32_t agora=pulso;
                    if(titulo_anterior==id&&agora-ultimo_titulo_pulso<=65u&&x-ultimo_titulo_x<=8&&ultimo_titulo_x-x<=8&&y-ultimo_titulo_y<=8&&ultimo_titulo_y-y<=8){
                        maximizar(id);arrastando=-1;break;
                    }
                    ultimo_titulo=id;ultimo_titulo_x=x;ultimo_titulo_y=y;ultimo_titulo_pulso=agora;
                    if(!maximizadas[id]){
                    int dx=x-j->x,dy=y-j->y;
                    if(encaixes[id]){
                        restaurar_geometria(id);
                        dx=limitar(dx,0,j->l-100);
                        j->x=limitar(x-dx,0,video_largura()-j->l);
                        j->y=limitar(y-dy,47,video_altura()-43-j->a);
                    }
                    arrastando=id;desloc_x=dx;desloc_y=dy;arraste_x=x;arraste_y=y;arraste_moveu=false;
                }}
                else if(id==APP_MANUAL)manual_clicar(x-j->x,y-j->y-30,j->l,j->a-30);
                else if(id==APP_GRAFICO)grafico_clicar(x-j->x,y-j->y-30,j->l,j->a-30);
                else if(id==APP_NAVEGADOR)navegador_clicar(x-j->x,y-j->y-30,j->l,j->a-30);
                else if(id!=APP_TERMINAL)aplicativo_clicar((enum aplicativo_id)id,x-j->x,y-j->y-30,j->l,j->a-30);
                break;
            }
            if(!atingiu){
                int rede_x=video_largura()>=740?290:270;
                int fim=video_largura()>=1400?minimo(video_largura()-24,rede_x+920):video_largura()-24;
                if(video_altura()>=560&&x>=rede_x&&x<fim&&y>=398&&y<464)navegador_abrir_rede();
                else if(video_altura()>=700&&x>=rede_x&&x<fim&&y>=482&&y<562){area_abrir(APP_EDITOR);serial_linha("DESKTOP: Furya Code aberto pelo cartão");}
                else for(int i=0;i<TOTAL_APPS;i++)if(x>=atalhos_x(i)&&x<atalhos_x(i)+106&&y>=atalhos_y(i)&&y<atalhos_y(i)+68){area_abrir((enum aplicativo_id)i);break;}
            }
        }
    }
    if(!m.esquerdo){
        if(arrastando>=0&&arraste_moveu&&video_largura()>=1400){
            if(m.x<16)encaixar(arrastando,1);
            else if(m.x>=video_largura()-16)encaixar(arrastando,2);
        }
        arrastando=-1;
        if(redimensionando>=0){
            janela *j=&janelas[redimensionando];
            serial_texto("JANELA: redimensionada ");serial_texto(nomes[redimensionando]);serial_texto(" ");
            serial_numero((unsigned)j->l);serial_char('x');serial_numero((unsigned)j->a);serial_linha("");
            redimensionando=-1;suja=true;
        }
    }
    if(redimensionando>=0&&m.esquerdo){
        janela *j=&janelas[redimensionando];
        int ml=video_largura()-j->x,ma=video_altura()-43-j->y;
        int minimo_l=minimo(min_l[redimensionando],ml),minimo_a=minimo(min_a[redimensionando],ma);
        int nl=limitar(resize_inicio_l+m.x-resize_inicio_x,minimo_l,ml),na=limitar(resize_inicio_a+m.y-resize_inicio_y,minimo_a,ma);
        if(nl!=j->l||na!=j->a){j->l=nl;j->a=na;suja=true;}
    }
    if(arrastando>=0&&m.esquerdo){if(m.x-arraste_x>12||arraste_x-m.x>12||m.y-arraste_y>12||arraste_y-m.y>12){arraste_moveu=true;ultimo_titulo=-1;}janela *j=&janelas[arrastando];int nx=limitar(m.x-desloc_x,0,video_largura()-j->l),ny=limitar(m.y-desloc_y,47,video_altura()-43-j->a);if(nx!=j->x||ny!=j->y){j->x=nx;j->y=ny;suja=true;}}
    if(foco==APP_EDITOR&&arrastando<0&&redimensionando<0&&m.esquerdo){
        janela *j=&janelas[APP_EDITOR];editor_arrastar(m.x-j->x,m.y-j->y-30,j->a-30,true);
    }else editor_arrastar(0,0,0,false);
    ultimo_botao=m.esquerdo;
}
static void icone(int x,int y,int i){
    uint32_t cor=i<TOTAL_APPS?cores[i]:RGB(40,154,108);
    if(!strcmp(tema_nome(),"furya")){
        retangulo_arredondado(x,y,32,32,4,tema_variar(RGB(31,46,39)));
        moldura(x,y,32,32,TEMA_BORDA);retangulo(x+1,y+2,2,28,menta);
    }else retangulo_arredondado(x,y,32,32,7,cor);
    switch(i){
    case APP_TERMINAL:
        retangulo_arredondado(x+5,y+7,22,18,3,RGB(22,35,53));texto_grafico(x+7,y+7,">",claro);retangulo(x+17,y+21,7,2,menta);break;
    case APP_EDITOR:
        retangulo(x+8,y+5,16,22,claro);retangulo(x+11,y+8,10,2,cor);retangulo(x+11,y+13,10,2,cor);retangulo(x+11,y+18,6,2,cor);break;
    case APP_CALCULADORA:
        retangulo_arredondado(x+7,y+4,18,24,3,claro);retangulo(x+10,y+7,12,5,cor);
        for(int a=0;a<3;a++)for(int b=0;b<2;b++)retangulo(x+10+b*7,y+15+a*4,5,2,cor);
        break;
    case APP_MONITOR:
        retangulo_arredondado(x+4,y+6,24,18,3,RGB(23,40,67));
        retangulo(x+8,y+15,4,6,menta);retangulo(x+14,y+11,4,10,menta);retangulo(x+20,y+8,4,13,menta);retangulo(x+12,y+25,8,2,claro);break;
    case APP_ARQUIVOS:
        retangulo_arredondado(x+4,y+10,24,15,3,RGB(255,224,139));retangulo(x+5,y+7,11,5,RGB(255,241,190));retangulo(x+5,y+15,22,9,RGB(252,210,103));break;
    case APP_MANUAL:
        retangulo_arredondado(x+5,y+6,22,20,3,claro);retangulo(x+15,y+6,2,20,cor);
        for(int j=0;j<3;j++){retangulo(x+8,y+10+j*4,5,1,cor);retangulo(x+19,y+10+j*4,5,1,cor);}break;
    case APP_GRAFICO:
        retangulo_arredondado(x+4,y+5,24,21,3,claro);retangulo(x+6,y+7,20,4,cor);retangulo(x+7,y+14,8,9,RGB(189,212,247));retangulo(x+17,y+14,8,3,cor);retangulo(x+17,y+19,8,4,menta);break;
    case APP_NAVEGADOR:
        circulo(x+16,y+16,12,claro);circulo(x+16,y+16,10,cor);retangulo(x+6,y+15,20,2,claro);retangulo(x+15,y+6,2,20,claro);break;
    default:
        retangulo(x+6,y+8,18,5,claro);retangulo(x+19,y+13,5,12,claro);retangulo(x+10,y+20,9,5,claro);retangulo(x+8,y+9,2,2,cor);break;
    }
}
static void controle(int x,int y,int tipo,bool hover){
    uint32_t base=tipo==2?(hover?RGB(224,78,95):RGB(58,45,54)):(hover?RGB(53,89,92):RGB(30,46,57));
    if(!strcmp(tema_nome(),"furya")&&tipo!=2)base=hover?TEMA_DESTAQUE:TEMA_SUPERFICIE2;
    retangulo_arredondado(x,y,24,22,3,base);
    if(tipo==0)retangulo(x+7,y+14,10,2,claro);
    else if(tipo==1)moldura(x+7,y+6,10,10,claro);
    else for(int i=0;i<10;i++){pixel(x+7+i,y+6+i,claro);pixel(x+16-i,y+6+i,claro);}
}
static void desenhar_janela(int id,estado_mouse m){
    janela *j=&janelas[id];if(!visivel(id))return;
    retangulo_arredondado(j->x+5,j->y+7,j->l,j->a,8,tema_variar(RGB(10,15,28)));
    retangulo_arredondado(j->x,j->y,j->l,j->a,8,painel);
    retangulo_arredondado(j->x,j->y,j->l,33,8,foco==id?tema_variar(RGB(29,49,61)):tema_variar(RGB(23,35,45)));
    if(foco==id)retangulo(j->x+9,j->y+1,j->l-18,2,menta);
    ui_texto(j->x+12,j->y+5,j->titulo,claro,j->l-114,0);
    for(int k=0;k<3;k++){int x=j->x+j->l-90+k*30;
        area_hover_registrar(x,j->y+4,24,22);
        controle(x,j->y+4,k,m.x>=x&&m.x<x+24&&m.y>=j->y+4&&m.y<j->y+26);}
    if(id==APP_TERMINAL)brsh_desenhar(j->x,j->y+30,j->l,j->a-30,foco==id);
    else if(id==APP_MANUAL)manual_desenhar(j->x,j->y+30,j->l,j->a-30);
    else if(id==APP_GRAFICO)grafico_desenhar(j->x,j->y+30,j->l,j->a-30);
    else if(id==APP_NAVEGADOR){
        if(foco==id&&!config_aberta&&!menu_aberto&&m.disponivel&&dentro(j,m.x,m.y))navegador_mouse(m.x-j->x,m.y-j->y-30);
        else navegador_mouse(-1,-1);
        navegador_desenhar(j->x,j->y+30,j->l,j->a-30);
    }
    else aplicativo_desenhar((enum aplicativo_id)id,j->x,j->y+30,j->l,j->a-30);
    moldura(j->x,j->y+30,j->l,j->a-30,foco==id?(!strcmp(tema_nome(),"furya")?RGB(71,111,45):RGB(70,130,123)):tema_variar(RGB(47,66,79)));
    if(!maximizadas[id]&&!encaixes[id]){
        uint32_t grip=redimensionando==id?menta:TEMA_BORDA;
        for(int k=0;k<3;k++){int n=3+k*3;for(int i=0;i<n;i++)pixel(j->x+j->l-3-i,j->y+j->a-3-(n-1-i),grip);}
    }
}
static void desenhar_menu(estado_mouse m){
    if(!menu_aberto)return;
    unsigned vis=menu_total<menu_visiveis()?menu_total:menu_visiveis();
    int x=10,y=47,l=300,a=64+(int)(vis?vis:1)*32+28;
    retangulo_arredondado(x+5,y+5,l,a,10,tema_variar(RGB(9,14,26)));retangulo_arredondado(x,y,l,a,10,painel);
    ui_texto(x+12,y+7,"INICIAR / BUSCA",menta,l-24,0);
    retangulo_arredondado(x+10,y+30,l-20,25,5,TEMA_FUNDO);moldura(x+10,y+30,l-20,25,TEMA_BORDA);
    texto_limitado(x+18,y+34,menu_len?menu_filtro:"Digite para localizar...",menu_len?claro:muted,(l-34)/8);
    for(unsigned j=menu_inicio;j<menu_total&&j<menu_inicio+vis;j++){
        unsigned i=menu_resultados[j];int yy=111+(int)(j-menu_inicio)*32;
        area_hover_registrar(x,yy,l,32);
        bool hover=m.x>=x&&m.x<x+l&&m.y>=yy&&m.y<yy+32;
        retangulo_arredondado(x+5,yy,l-10,30,5,hover||j==menu_pos?TEMA_DESTAQUE:TEMA_SUPERFICIE2);
        if(j==menu_pos)retangulo(x+6,yy+3,2,24,menta);
        icone(x+10,yy-1,menu[i].app);
        ui_texto(x+50,yy,menu[i].nome,claro,l-62,0);
        texto_limitado(x+50,yy+16,menu[i].detalhe,muted,(l-62)/8);
    }
    if(!menu_total)texto_grafico(x+16,111,"Nenhum aplicativo encontrado.",muted);
    if(menu_total>vis&&vis){
        int h=(int)vis*32,barra=h*(int)vis/(int)menu_total;
        int pos=(h-barra)*(int)menu_inicio/(int)(menu_total-vis);
        retangulo(x+l-4,111,3,h,TEMA_SUPERFICIE2);retangulo(x+l-4,111+pos,3,barra,menta);
    }
    texto_limitado(x+12,y+a-22,"Setas/roda | Enter: abrir | Esc: fechar",muted,(l-24)/8);
}
static void cartao(int x,int y,int w,const char *rotulo,uint32_t numero,const char *unidade){
    retangulo_arredondado(x,y,w,83,5,tema_variar(RGB(17,30,39)));
    if(!strcmp(tema_nome(),"furya")){moldura(x,y,w,83,TEMA_BORDA);retangulo(x,y,2,83,RGB(76,116,43));}
    ui_texto(x+12,y+8,rotulo,muted,w-24,0);
    char b[12];numero_texto(numero,b);
    if(ui_medida(b,1)<=w-24)ui_texto(x+12,y+20,b,claro,w-24,1);
    else ui_texto(x+12,y+33,b,claro,w-24,0);
    ui_texto(x+12,y+60,unidade,menta,w-24,0);
}
static void papel_de_parede(int l,int a,estado_mouse m){
    gradiente_vertical(0,46,l,a-88,tema_variar(RGB(8,15,25)),tema_variar(RGB(10,30,36)));
    if(papel_indice()==1){
        for(int yy=57;yy<a-42;yy+=24)for(int xx=16;xx<l;xx+=24)pixel(xx,yy,tema_variar(RGB(31,48,55)));
    }else if(papel_indice()==0&&!strcmp(tema_nome(),"furya")){
        /* Trilhas diagonais e grade discreta. Custo por linha, sem texturas. */
        for(int yy=46;yy<a-42;yy++){
            int deslocamento=(yy-46)*2/3;
            for(int k=0;k<8;k++){
                int xx=l*3/4+k*32-deslocamento;
                if(xx<l/3)continue;
                retangulo(xx,yy,k==2?2:1,1,k==2?RGB(27,45,25):RGB(17,30,20));
            }
        }
        for(int yy=62;yy<a-42;yy+=40)for(int xx=16;xx<l;xx+=40)pixel(xx,yy,RGB(31,48,33));
    }else if(papel_indice()==0){
        /* Arcos concêntricos rasterizados por linha: custo linear e sem alocação. */
        int cx=l*3/4,cy=a-42,r=l/2;
        for(int yy=46;yy<a-42;yy++){
            int dy=cy-yy;
            for(int k=0;k<9;k++){
                int rr=r-k*r/13;
                if(dy>=rr)continue;
                /* Curva parabólica suave, não usa FPU. */
                int xx=cx+(dy*dy)/(rr+1)-rr/2;
                int esp=2+(8-k)*2;
                uint32_t c=tema_variar(RGB(13+k,32+k*3,40+k*4));
                retangulo(xx,yy,esp,1,c);
            }
        }
        for(int yy=58;yy<a-42;yy+=48)for(int xx=16;xx<l;xx+=48)pixel(xx,yy,tema_variar(RGB(31,48,55)));
    }
    // Coluna de aplicativos e área de trabalho espaçada com identidade própria.
    retangulo_arredondado(12,59,245,344,7,tema_variar(RGB(15,26,36)));
    if(!strcmp(tema_nome(),"furya")){moldura(12,59,245,344,TEMA_BORDA);retangulo(12,59,65,3,menta);}
    ui_texto(24,66,"APLICATIVOS",muted,217,0);
    for(int i=0;i<TOTAL_APPS;i++){
        int x=atalhos_x(i),y=atalhos_y(i);area_hover_registrar(x,y,106,68);bool hover=m.x>=x&&m.x<x+106&&m.y>=y&&m.y<y+68;
        if(hover)retangulo_arredondado(x,y,106,68,8,tema_variar(RGB(35,66,72)));
        icone(x+37,y+5,i);
        int n=ui_medida(nomes[i],0);ui_texto(x+(106-n)/2,y+44,nomes[i],claro,106,0);
    }
    int x=l>=740?290:270,w=l-x-24;
    if(l>=1400)w=minimo(w,920);
    if(w<=180)return;
    marca_furya(x+12,99,74,claro,menta);
    ui_texto(x+100,100,"FURYA OS",claro,w-112,1);
    ui_texto(x+101,145,"DESENVOLVIDO EM PORTUGUÊS",menta,w-112,0);
    ui_texto(x+12,185,"Seu sistema. Suas regras.",claro,w-24,1);
    ui_texto(x+12,222,"Kernel próprio em C e Assembly | Linguagem P",muted,w-24,0);
    retangulo(x+12,246,w-24,1,tema_variar(RGB(42,67,72)));
    circulo(x+16,264,4,menta);ui_texto(x+28,253,"SISTEMA ATIVO",menta,w-40,0);
    if(w>=345){
        int cw=(w-12)/3;
        cartao(x,280,cw,"PROCESSOS",nativos_ativos()+programas_ativos(),"ativos");
        cartao(x+cw+6,280,cw,"RAM LIVRE",paginacao_quadros_livres()/256u,"MiB livres");
        cartao(x+2*(cw+6),280,cw,"ARQUIVOS",arquivos_entradas_usadas(),"entradas BRFS");
    }else{
        retangulo_arredondado(x,280,w,108,9,tema_variar(RGB(17,30,39)));char b[12];
        texto_grafico(x+12,291,"Processos:",muted);numero_texto(nativos_ativos()+programas_ativos(),b);texto_grafico(x+128,291,b,claro);
        texto_grafico(x+12,316,"Quadros:",muted);numero_texto(paginacao_quadros_livres(),b);texto_grafico(x+128,316,b,claro);
        texto_grafico(x+12,341,"BRFS:",muted);numero_texto(arquivos_versao(),b);texto_grafico(x+128,341,b,claro);
    }
    if(a>=560){
        int yy=398;area_hover_registrar(x,yy,w,66);
        retangulo_arredondado(x,yy,w,66,10,m.x>=x&&m.x<x+w&&m.y>=yy&&m.y<yy+66?TEMA_DESTAQUE:TEMA_SUPERFICIE);
        circulo(x+17,yy+20,5,rede_pronta()?menta:muted);
        const char *ultima=navegador_rede_ultima(0,0);
        ui_texto(x+31,yy+8,rede_pronta()?(ultima?"Internet: última resposta pública confirmada":"Rede IPv4 ativa"):"Rede virtual offline",claro,w-42,0);
        ui_texto(x+31,yy+34,rede_pronta()?(ultima?ultima:"Abrir diagnóstico e testar internet"):"Abrir diagnóstico de rede",muted,w-42,0);
        if(w>=310)ui_texto(x+w-27,yy+23,">",menta,18,0);
    }
    if(a>=700){
        int yy=482;area_hover_registrar(x,yy,w,80);bool hover=m.x>=x&&m.x<x+w&&m.y>=yy&&m.y<yy+80;
        retangulo_arredondado(x,yy,w,80,12,hover?TEMA_DESTAQUE:TEMA_SUPERFICIE2);
        ui_texto(x+17,yy+8,"FURYA CODE / ABRIR EDITOR",menta,w-54,0);
        ui_texto(x+17,yy+30,"Crie. Compile. Explore.",claro,w-54,1);
        ui_texto(x+w-30,yy+25,">",menta,20,0);
    }
    if(a>=900&&w>=345){
        int cw=(w-6)/2;
        cartao(x,580,cw,"TEMPO ATIVO",relogio_pulsos()/FREQUENCIA_RELOGIO,"segundos");
        cartao(x+cw+6,580,cw,"USO DO VOLUME",(arquivos_bytes_usados()+1023u)/1024u,"KiB de arquivos");
    }
    if(l>=1400){
        int rx=x+w+25,rw=l-rx-24,ry=76,rh=a-160;
        if(rw>=150&&rh>=400){
            retangulo_arredondado(rx,ry,rw,rh,18,tema_variar(RGB(14,26,37)));
            int lado=minimo(rw/2,220);
            marca_furya(rx+(rw-lado)/2,ry+rh/3-lado/2,lado,claro,menta);
            const char *titulo="FURYA  //  NÚCLEO";
            ui_texto(rx+(rw-ui_medida(titulo,1))/2,ry+rh*2/3,titulo,claro,rw-16,1);
            const char *sub="Controle. Privacidade. Liberdade.";
            ui_texto(rx+(rw-ui_medida(sub,0))/2,ry+rh*2/3+40,sub,muted,rw-16,0);
            retangulo(rx+rw/4,ry+rh*2/3+75,rw/2,1,TEMA_BORDA);
            char resolucao[32];numero_texto((uint32_t)l,resolucao);unsigned pos=comprimento(resolucao);
            resolucao[pos++]='x';numero_texto((uint32_t)a,resolucao+pos);
            ui_texto(rx+(rw-ui_medida(resolucao,0))/2,ry+rh*2/3+94,resolucao,menta,rw-16,0);
        }
    }
    ui_texto(x+12,a-75,l>=1400?"F12  Área de trabalho  |  Ctrl+Alt+setas: encaixar janela":"F12  Mostrar/ocultar janelas",muted,w-24,0);
}
static void config_desenhar(void){
    int x,y,w,h;config_dim(&x,&y,&w,&h);
    retangulo_arredondado(x+7,y+9,w,h,12,RGB(3,6,12));retangulo_arredondado(x,y,w,h,12,painel);
    moldura(x,y,w,h,TEMA_BORDA);
    ui_texto(x+17,y+9,"CONFIGURAÇÕES DO FURYA",menta,w-235,0);
    retangulo_arredondado(x+w-208,y+7,157,28,5,TEMA_SUPERFICIE2);
    ui_texto(x+w-200,y+8,"7 Papel:",muted,74,0);
    ui_texto(x+w-127,y+8,papel_nome(),claro,71,0);
    retangulo_arredondado(x+w-43,y+7,32,28,5,TEMA_DESTAQUE);texto_grafico(x+w-31,y+12,"x",claro);
    texto_limitado(x+17,y+35,"Aparência e entrada | mudanças reais do sistema",muted,(w-34)/8);
    texto_grafico(x+17,y+55,"TEMA",claro);
    const uint32_t bg[]={MARCA_FUNDO,RGB(16,15,29),RGB(20,17,12)};
    const uint32_t surface[]={RGB(22,32,28),RGB(39,32,57),RGB(43,34,22)};
    const uint32_t accent[]={MARCA_ACENTO,RGB(195,158,255),RGB(255,204,99)};
    const char *titulo[]={"1 Furya","2 Nebula","3 Âmbar"};
    int cw=(w-50)/3;
    for(unsigned i=0;i<3;i++){
        int xx=x+17+(int)i*(cw+8);bool ativo=!strcmp(tema_nome(),config_temas[i]);
        retangulo_arredondado(xx,y+75,cw,95,8,bg[i]);moldura(xx,y+75,cw,95,ativo?accent[i]:TEMA_BORDA);
        retangulo_arredondado(xx+8,y+82,cw-16,37,5,surface[i]);
        retangulo(xx+14,y+89,cw-28,3,accent[i]);
        retangulo(xx+14,y+98,(cw-28)/2,3,RGB(180,190,195));
        retangulo(xx+14,y+105,(cw-28)*2/3,3,RGB(100,120,130));
        texto_limitado(xx+8,y+122,titulo[i],RGB(239,246,248),(cw-16)/8);
        texto_limitado(xx+8,y+144,ativo?"Ativo":"Selecionar",accent[i],(cw-16)/8);
    }
    texto_grafico(x+17,y+183,"TECLADO / PREFERÊNCIA",claro);
    bool br=teclado_abnt();cw=(w-42)/2;
    for(unsigned i=0;i<2;i++){
        int xx=x+17+(int)i*(cw+8);bool ativo=i==0?br:!br;
        retangulo_arredondado(xx,y+207,cw,41,7,ativo?TEMA_DESTAQUE:TEMA_SUPERFICIE2);
        texto_grafico(xx+10,y+217,i==0?"4 ABNT2 brasileiro":"5 US padrão",ativo?menta:claro);
    }
    texto_limitado(x+17,y+260,config_mensagem,menta,(w-34)/8);
    texto_limitado(x+17,y+h-29,"1–5: selecionar | 6: limpar | 7: papel | Esc: fechar",muted,(w-34)/8);
}
static void desktop(estado_mouse m){
    int l=video_largura(),a=video_altura();
    hovers_n=0;hovers_excedeu=false;hover_x=m.x;hover_y=m.y;
    papel_de_parede(l,a,m);
    for(unsigned i=0;i<TOTAL_APPS;i++)desenhar_janela(ordem[i],m);
    if(arrastando>=0&&arraste_moveu&&l>=1400){area_hover_registrar(0,0,16,a);area_hover_registrar(l-16,0,16,a);}
    if(arrastando>=0&&arraste_moveu&&l>=1400&&(m.x<16||m.x>=l-16)){
        int px=m.x<16?8:l/2+4,pw=(l-24)/2;
        moldura(px,53,pw,a-101,menta);moldura(px+1,54,pw-2,a-103,menta);
        ui_texto(px+14,55,"Solte para encaixar",menta,pw-28,0);
    }
    retangulo(0,0,l,46,tema_variar(RGB(11,21,30)));retangulo(0,45,l,1,tema_variar(RGB(40,68,71)));
    if(!strcmp(tema_nome(),"furya"))retangulo(0,44,122,2,menta);
    retangulo_arredondado(10,7,112,32,8,menu_aberto?tema_variar(RGB(37,74,74)):tema_variar(RGB(26,43,54)));
    marca_furya(17,12,23,claro,menta);
    ui_texto(44,12,"Iniciar",claro,72,0);ui_texto(137,12,SISTEMA_NOME,claro,135,0);
    if(l>=1000)ui_texto(l-575,12,"FURYA / x86",muted,160,0);
    retangulo_arredondado(energia_x(),7,105,32,7,RGB(105,42,52));
    ui_texto(energia_x()+10,12,"Desligar",RGB(255,255,255),92,0);
    if(l>=640){
        data_rtc d;char b[20];char hora[12]="RTC --:--";
        if(rtc_agora(&d)){rtc_formatar(&d,b);memcpy(hora+4,b+11,5);}
        ui_texto(l-280,12,hora,claro,100,0);
    }
    retangulo_arredondado(l-177,7,167,32,7,config_aberta?TEMA_DESTAQUE:TEMA_SUPERFICIE2);
    ui_texto(l-166,12,"Configurações",claro,150,0);
    desenhar_menu(m);
    retangulo(0,a-42,l,42,tema_variar(RGB(11,21,30)));retangulo(0,a-42,l,1,tema_variar(RGB(40,68,71)));
    for(int i=0;i<TOTAL_APPS;i++){
        int x=inicio_barra()+i*passo_barra(),w=passo_barra()-7;
        retangulo_arredondado(x,a-35,w,29,7,!desktop_recolhido&&foco==i?tema_variar(RGB(35,74,75)):minimizadas[i]?tema_variar(RGB(44,52,62)):tema_variar(RGB(21,35,46)));
        const char *rotulos[]={"F1 Term.","F2 Editor","F3 Calc.","F4 Mon.","F8 Arqs","F9 Manual","F10 Apps","F11 Web"};
        if(l>=1400){
            icone(x+3,a-38,i);
            ui_texto(x+40,a-31,nomes[i],claro,w-45,0);
        }else ui_texto(x+5,a-31,rotulos[i],claro,w-10,0);
        if(janelas[i].aberta)retangulo_arredondado(x+6,a-8,w-12,3,1,minimizadas[i]?muted:menta);
    }
    if(l>=1400){ui_texto(18,a-32,"FURYA OS  /  DESKTOP",muted,inicio_barra()-24,0);}
    retangulo_arredondado(l-72,a-35,62,29,6,desktop_recolhido?TEMA_DESTAQUE:TEMA_SUPERFICIE2);
    ui_texto(l-63,a-31,"F12",menta,50,0);
    if(config_aberta)config_desenhar();
    if(energia_aberta)energia_desenhar();
    video_apresentar();
    /* Se houve movimento durante uma cena grande, apresentar já a posição viva. */
    mouse_posicao(&m.x,&m.y);video_cursor(m.x,m.y,m.disponivel);
}
static void processar_mouse(estado_mouse m,uint32_t pulso){
    /* Se um arraste inteiro ocorreu entre quadros, aplicar a posição final
       antes de soltar; preserva encaixe/seleção/redimensionamento. */
    if(!m.esquerdo&&ultimo_botao&&(arrastando>=0||redimensionando>=0||foco==APP_EDITOR)){
        estado_mouse final=m;final.esquerdo=true;final.roda=0;evento_mouse(final,pulso);
    }
    bool inicio=m.esquerdo&&!ultimo_botao;evento_mouse(m,pulso);
    if(m.disponivel&&foco==APP_GRAFICO&&visivel(APP_GRAFICO)&&!energia_aberta&&!config_aberta&&!menu_aberto&&arrastando<0&&redimensionando<0){
        janela *j=&janelas[APP_GRAFICO];
        grafico_mouse(m.x-j->x,m.y-j->y-30,j->l,j->a-30,m.esquerdo,inicio);
    }else grafico_mouse(0,0,0,0,false,false);
}
void area_atualizar(void){
    estado_mouse m;uint32_t agora;
    unsigned n=mouse_coletar(bordas_mouse,&m,&agora);
    for(unsigned i=0;i<n;i++)processar_mouse(bordas_mouse[i].estado,bordas_mouse[i].pulso);
    processar_mouse(m,agora);
    if(hover_mudou(m.x,m.y))suja=true;
    /* Movimento independente do limite de quadros da composição completa. */
    if(ultimo_quadro!=UINT32_MAX)video_cursor(m.x,m.y,m.disponivel);
    /* Atualização de relógio/monitor e piscada do terminal: 0,5 s após
       concluir, em vez de enfileirar outra rasterização já atrasada. */
    if(suja||ultimo_quadro==UINT32_MAX||agora-ultimo_quadro>=50u){
        if(ultimo_quadro!=UINT32_MAX&&agora-ultimo_quadro<3)return;
        desktop(m);ultimo_quadro=relogio_pulsos();suja=false;
    }
}
