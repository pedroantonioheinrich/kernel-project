#include "navegador.h"
#include "web.h"
#include "rede.h"
#include "entrada.h"
#include "video.h"
#include "tema.h"
#include "area_trabalho.h"
#include "arquitetura.h"

#define DONO_WEB 0x10000u
#define HIST_MAX 16u
static const char inicio[]="http://10.0.2.100:8080/web";
static web_documento doc;
static char resposta[WEB_CAP+1],url[WEB_URL_MAX],rota[WEB_ROTA_MAX],campo[WEB_URL_MAX],estado[120];
static char historico[HIST_MAX][WEB_URL_MAX];
static unsigned n_hist,pos_hist,cursor,n_resposta,rolagem,visiveis,redirecoes,codigo_http;
static bool inicializado,editando,selecionar_tudo,conectado,enviado,gateway_confirmado;
static int link=-1;
static const uint32_t fundo=TEMA_FUNDO,painel=TEMA_SUPERFICIE,claro=TEMA_TEXTO,menta=TEMA_ACENTO,muted=TEMA_SUAVE,contorno=TEMA_BORDA;
static void mensagem(const char *s){copiar_texto(estado,s,sizeof estado);area_sujar();}
static void cancelar(void){if(conectado)rede_socket_fechar(DONO_WEB,1);conectado=enviado=false;}
static void erro(const char *s){cancelar();mensagem(s);serial_texto("NAVEGADOR: ");serial_linha(s);}
static void atualizar_campo(void){copiar_texto(campo,url,sizeof campo);cursor=(unsigned)comprimento(campo);editando=selecionar_tudo=false;}
static void adicionar_hist(const char *u){
    if(n_hist&& !strcmp(historico[pos_hist],u))return;
    if(n_hist)n_hist=pos_hist+1;
    if(n_hist==HIST_MAX){memmove(historico,historico+1,(HIST_MAX-1)*WEB_URL_MAX);n_hist--;}
    copiar_texto(historico[n_hist],u,WEB_URL_MAX);pos_hist=n_hist++;
}
static bool navegar(const char *alvo,bool novo,bool redirecionado){
    char u[WEB_URL_MAX],r[WEB_ROTA_MAX];
    if(!web_url(alvo,*url?url:inicio,u,r)){erro("Endereço inválido. Use HTTP ou HTTPS.");return false;}
    cancelar();copiar_texto(url,u,sizeof url);copiar_texto(rota,r,sizeof rota);atualizar_campo();
    if(novo)adicionar_hist(url);
    if(redirecionado&&n_hist)copiar_texto(historico[pos_hist],url,WEB_URL_MAX);
    if(!redirecionado)redirecoes=0;
    memset(&doc,0,sizeof doc);rolagem=0;link=-1;codigo_http=n_resposta=0;enviado=gateway_confirmado=false;
    int32_t d=rede_socket_abrir(DONO_WEB);
    if(d<0){
        erro(d==-100?"Rede indisponível. Inicie com REDE=1 ou REDE=2 e aguarde DHCP.":d==-16?"Rede ocupada por outro aplicativo. Tente novamente.":"Não foi possível conectar ao servidor.");
        return false;
    }
    conectado=true;mensagem("Conectando ao servidor HTTP...");
    serial_texto("NAVEGADOR: GET ");serial_linha(web_url_externa(url)?"gateway público":url);return true;
}
void navegador_abrir(void){
    if(!inicializado){inicializado=true;navegar(inicio,true,false);}
}
void navegador_fechar(void){cancelar();if(!doc.total)mensagem("Navegação interrompida. F5 para atualizar.");}
static void recarregar(void){if(*url)navegar(url,false,false);else navegar(inicio,true,false);}
static void voltar(void){if(n_hist&&pos_hist){pos_hist--;navegar(historico[pos_hist],false,false);}}
static void avancar(void){if(pos_hist+1<n_hist){pos_hist++;navegar(historico[pos_hist],false,false);}}
static void foco_endereco(void){editando=true;selecionar_tudo=true;cursor=(unsigned)comprimento(campo);area_sujar();}
static void abrir_link(unsigned i){if(i<doc.total&&doc.linhas[i].estilo==WEB_LINK&&doc.linhas[i].href[0])navegar(doc.linhas[i].href,true,false);}
void navegador_atualizar(void){
    if(!conectado)return;
    int32_t e=rede_socket_estado(DONO_WEB,1);
    if(e<0){erro("Conexão encerrada ou tempo limite.");return;}
    if(!e)return;
    if(!enviado){
        char pedido[WEB_PEDIDO_MAX];const char *p="GET ",*fim=" HTTP/1.0\r\nHost: 10.0.2.100:8080\r\nConnection: close\r\n\r\n";
        size_t a=comprimento(p),b=comprimento(rota),c=comprimento(fim);
        if(a+b+c>sizeof pedido){erro("Endereço HTTP excede o limite.");return;}
        memcpy(pedido,p,a);memcpy(pedido+a,rota,b);memcpy(pedido+a+b,fim,c);
        int32_t n=rede_socket_enviar(DONO_WEB,1,(const uint8_t*)pedido,(unsigned)(a+b+c));
        if(n<0){erro("Falha no envio HTTP.");return;}
        enviado=true;mensagem("Recebendo página...");
    }
    for(unsigned i=0;i<16;i++){
        uint8_t buf[256];int32_t n=rede_socket_ler(DONO_WEB,1,buf,sizeof buf);
        if(n==-11)return;
        if(n<0){erro("Falha ao receber resposta HTTP.");return;}
        if(n==0){
            cancelar();resposta[n_resposta]=0;web_resposta r;
            if(!web_http_resposta(resposta,n_resposta,&r)){erro("Resposta HTTP inválida ou tipo de conteúdo não suportado.");return;}
            if(!web_url_externa(url)&&r.codigo>=300&&r.codigo<400&&r.localizacao[0]){
                if(++redirecoes>4){erro("Limite de redirecionamentos atingido.");return;}
                if(web_url_externa(r.localizacao)||r.localizacao[0]!='/'||r.localizacao[1]=='/'){erro("Redirecionamento local inválido.");return;}
                navegar(r.localizacao,false,true);return;
            }
            if(!web_documento_ler(&doc,&r)){erro("Não foi possível interpretar o documento.");return;}
            if(web_url_externa(url)&&r.url_gateway[0]){
                gateway_confirmado=true;copiar_texto(url,r.url_gateway,sizeof url);atualizar_campo();
                if(n_hist)copiar_texto(historico[pos_hist],url,WEB_URL_MAX);
            }
            codigo_http=r.codigo;rolagem=0;link=-1;mensagem(doc.truncado||r.truncado_gateway?"Página exibida parcialmente (limite de conteúdo).":"Página recebida e exibida.");
            serial_texto("NAVEGADOR: HTTP ");serial_numero(codigo_http);serial_texto(" | ");serial_linha(doc.titulo);return;
        }
        if((unsigned)n>WEB_CAP-n_resposta){erro("Resposta excede o limite de 32 KiB.");return;}
        memcpy(resposta+n_resposta,buf,(unsigned)n);n_resposta+=(unsigned)n;
    }
}
static void selecionar_link(void){
    if(!doc.total)return;
    for(unsigned i=1;i<=doc.total;i++){
        unsigned n=(unsigned)(link+1+i-1)%doc.total;
        if(doc.linhas[n].estilo!=WEB_LINK)continue;
        link=(int)n;if(n<rolagem||n>=rolagem+visiveis)rolagem=n;return;
    }
}
void navegador_tecla(uint16_t t){
    if(t==TECLA_F6){foco_endereco();return;}
    if(t==TECLA_F5){recarregar();return;}
    if(t==TECLA_ESC){if(editando)atualizar_campo();else if(conectado){cancelar();mensagem("Navegação cancelada.");}area_sujar();return;}
    if(editando){
        unsigned n=(unsigned)comprimento(campo);
        if(t==10){navegar(campo,true,false);return;}
        if(t==TECLA_ESQUERDA){if(cursor)cursor--;selecionar_tudo=false;}
        else if(t==TECLA_DIREITA){if(cursor<n)cursor++;selecionar_tudo=false;}
        else if(t==TECLA_HOME){cursor=0;selecionar_tudo=false;}
        else if(t==TECLA_END){cursor=n;selecionar_tudo=false;}
        else if(t==8||t==TECLA_DELETE){
            if(selecionar_tudo){campo[0]=0;cursor=0;selecionar_tudo=false;}
            else if(t==8&&cursor){memmove(campo+cursor-1,campo+cursor,n-cursor+1);cursor--;}
            else if(t==TECLA_DELETE&&cursor<n)memmove(campo+cursor,campo+cursor+1,n-cursor);
        }else if(t>=33&&t<=126){
            if(selecionar_tudo){campo[0]=0;n=cursor=0;selecionar_tudo=false;}
            if(n+1<sizeof campo){memmove(campo+cursor+1,campo+cursor,n-cursor+1);campo[cursor++]=(char)t;}
        }
        area_sujar();return;
    }
    if(t==8)voltar();else if(t==9)selecionar_link();else if(t==10&&link>=0)abrir_link((unsigned)link);
    else if(t==TECLA_CIMA&&rolagem)rolagem--;
    else if(t==TECLA_BAIXO&&rolagem+1<doc.total)rolagem++;
    else if(t==TECLA_PGUP)rolagem=rolagem>visiveis?rolagem-visiveis:0;
    else if(t==TECLA_PGDN&&doc.total){rolagem+=visiveis;if(rolagem>=doc.total)rolagem=doc.total-1;}
    else if(t==TECLA_HOME)rolagem=0;
    else if(t==TECLA_END&&doc.total)rolagem=doc.total>visiveis?doc.total-visiveis:0;
    area_sujar();
}
static void botao(int x,int y,int l,const char *s,bool ativo){
    retangulo_arredondado(x,y,l,30,6,ativo?RGB(35,66,76):painel);texto_grafico(x+8,y+6,s,ativo?menta:muted);
}
static int altura_linha(const web_linha *l){return l->estilo==WEB_TITULO&&comprimento(l->texto)<=30?36:24;}
#define WEB_Y 100
void navegador_desenhar(int x,int y,int l,int a){
    retangulo(x,y,l,a,fundo);retangulo(x,y,l,43,painel);
    botao(x+8,y+6,32,"<",n_hist&&pos_hist);botao(x+44,y+6,32,">",pos_hist+1<n_hist);
    botao(x+80,y+6,32,"R",true);botao(x+116,y+6,60,"Início",true);
    int w=l-238;if(w<80)return;
    retangulo_arredondado(x+182,y+6,w,30,6,RGB(9,17,26));moldura(x+182,y+6,w,30,editando?menta:contorno);
    unsigned col=(unsigned)((w-14)/8),desloc=editando&&cursor>=col?cursor-col+1:0;
    if(editando&&selecionar_tudo)retangulo(x+188,y+11,w-12,20,RGB(35,66,76));
    texto_limitado(x+189,y+12,campo+desloc,claro,(int)col);
    if(editando&&!selecionar_tudo&&cursor>=desloc)retangulo(x+189+(int)(cursor-desloc)*8,y+28,7,1,menta);
    botao(x+l-50,y+6,42,"Ir",true);
    texto_limitado(x+16,y+50,doc.titulo[0]?doc.titulo:"FURYA WEB",menta,(l-130)/8);
    if(codigo_http){char b[12];numero_texto(codigo_http,b);texto_grafico(x+l-100,y+50,"HTTP",muted);texto_grafico(x+l-56,y+50,b,claro);}
    texto_limitado(x+16,y+73,web_url_externa(url)?(gateway_confirmado?(url[4]=='s'?"HTTPS | TLS verificado no host | gateway":"HTTP público | conexão sem TLS | gateway"):"Acesso público requer REDE=2 | gateway"):"Laboratório HTTP | conteúdo estático | sem TLS",muted,(l-32)/8);
    retangulo(x+12,y+92,l-24,1,contorno);
    visiveis=0;
    int yy=y+WEB_Y,lim=y+a-50;
    for(unsigned i=rolagem;i<doc.total;i++){
        const web_linha *linha=&doc.linhas[i];int h=altura_linha(linha);if(yy+h>lim)break;visiveis++;
        bool destacado=linha->estilo==WEB_LINK&&link==(int)i;
        if(destacado)retangulo_arredondado(x+10,yy,l-20,h-2,5,RGB(30,61,68));
        if(linha->estilo==WEB_TITULO&&h==36)texto_grande(x+18,yy+1,linha->texto,claro);
        else if(linha->estilo==WEB_LINK){texto_grafico(x+18,yy+2,">",menta);texto_limitado(x+36,yy+2,linha->texto,menta,(l-54)/8);}
        else texto_limitado(x+18,yy+2,linha->texto,linha->estilo==WEB_TITULO?menta:claro,(l-36)/8);
        yy+=h;
    }
    if(!doc.total){texto_grafico(x+18,yy+8,conectado?"Carregando...":"Nenhum documento carregado.",muted);}
    retangulo(x,y+a-46,l,46,painel);texto_limitado(x+14,y+a-43,estado,claro,(l-28)/8);
    texto_limitado(x+14,y+a-22,"F6: endereço | F5: atualizar | Tab: link | Esc: cancelar",muted,(l-28)/8);
}
void navegador_clicar(int x,int y,int l,int a){
    if(y>=6&&y<36){
        if(x>=8&&x<40)voltar();else if(x>=44&&x<76)avancar();else if(x>=80&&x<112)recarregar();else if(x>=116&&x<176)navegar(inicio,true,false);
        else if(x>=182&&x<l-56)foco_endereco();else if(x>=l-50&&x<l-8)navegar(campo,true,false);
        area_sujar();return;
    }
    editando=selecionar_tudo=false;
    if(y>=WEB_Y&&y<a-50){
        int yy=WEB_Y;
        for(unsigned i=rolagem;i<doc.total;i++){
            int h=altura_linha(&doc.linhas[i]);if(yy+h>a-50)break;
            if(y>=yy&&y<yy+h){if(doc.linhas[i].estilo==WEB_LINK)abrir_link(i);break;}yy+=h;
        }
    }area_sujar();
}
