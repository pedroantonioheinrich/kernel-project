#include "navegador.h"
#include "web.h"
#include "rede.h"
#include "entrada.h"
#include "video.h"
#include "tema.h"
#include "area_trabalho.h"
#include "arquitetura.h"
#include "arquivos.h"

#define DONO_WEB 0x10000u
#define HIST_MAX 16u
static const char inicio[]="http://10.0.2.100:8080/web";
static web_documento doc;
static char resposta[WEB_CAP+1],url[WEB_URL_MAX],rota[WEB_ROTA_MAX],campo[WEB_URL_MAX],estado[120];
static char historico[HIST_MAX][WEB_URL_MAX];
static unsigned n_hist,pos_hist,cursor,n_resposta,rolagem,visiveis,redirecoes,codigo_http;
static bool inicializado,editando,selecionar_tudo,conectado,enviado,gateway_confirmado;
static int link=-1;
#define FAV_MAX 12u
static const char arquivo_fav[]="/web-favoritos.txt",marca_fav[]="FURYA-WEB-FAVORITOS 1\n";
static char fav[FAV_MAX][WEB_URL_MAX],fav_anterior[sizeof marca_fav+FAV_MAX*WEB_URL_MAX];
static unsigned n_fav,sel_fav,fav_anterior_n;
static bool painel_fav,fav_valido,fav_existente;
static const uint32_t fundo=TEMA_FUNDO,painel=TEMA_SUPERFICIE,claro=TEMA_TEXTO,menta=TEMA_ACENTO,muted=TEMA_SUAVE,contorno=TEMA_BORDA;
static void mensagem(const char *s){copiar_texto(estado,s,sizeof estado);area_sujar();}
static void fav_ler(void){
    const entrada_arquivo *e=arquivos_obter(arquivo_fav);
    n_fav=sel_fav=fav_anterior_n=0;fav_valido=true;fav_existente=e!=0;
    if(!e)return;
    if(e->tipo!=1||e->tamanho<sizeof marca_fav-1||e->tamanho>=sizeof fav_anterior){fav_valido=false;return;}
    for(unsigned i=0;i<sizeof marca_fav-1;i++)if(e->dados[i]!=marca_fav[i]){fav_valido=false;return;}
    memcpy(fav_anterior,e->dados,e->tamanho);fav_anterior_n=e->tamanho;
    unsigned p=sizeof marca_fav-1;
    while(p<e->tamanho){
        unsigned ini=p;while(p<e->tamanho&&e->dados[p]!='\n')p++;
        if(p==e->tamanho||p==ini||p-ini>=WEB_URL_MAX||n_fav>=FAV_MAX){fav_valido=false;return;}
        char candidato[WEB_URL_MAX],normal[WEB_URL_MAX],rota_fav[WEB_ROTA_MAX];
        for(unsigned i=ini;i<p;i++)if((uint8_t)e->dados[i]<33||(uint8_t)e->dados[i]>126){fav_valido=false;return;}
        memcpy(candidato,e->dados+ini,p-ini);candidato[p-ini]=0;p++;
        if(!web_url(candidato,0,normal,rota_fav)||strcmp(candidato,normal)){fav_valido=false;return;}
        for(unsigned i=0;i<n_fav;i++)if(!strcmp(fav[i],normal)){fav_valido=false;return;}
        copiar_texto(fav[n_fav++],normal,WEB_URL_MAX);
    }
}
static bool fav_gravar(void){
    const entrada_arquivo *e=arquivos_obter(arquivo_fav);
    if(!fav_valido||(e!=0)!=fav_existente||(e&&(e->tipo!=1||e->tamanho!=fav_anterior_n))){
        mensagem("Arquivo de favoritos alterado ou inválido. Reabra o painel.");return false;
    }
    if(e)for(unsigned i=0;i<fav_anterior_n;i++)if(e->dados[i]!=fav_anterior[i]){
        mensagem("Arquivo de favoritos alterado. Reabra o painel.");return false;
    }
    char dados[sizeof fav_anterior];unsigned n=sizeof marca_fav-1;memcpy(dados,marca_fav,n);
    for(unsigned i=0;i<n_fav;i++){unsigned k=(unsigned)comprimento(fav[i]);memcpy(dados+n,fav[i],k);n+=k;dados[n++]='\n';}
    if(!arquivos_gravar(arquivo_fav,dados,n)){mensagem("Não foi possível gravar favoritos. Consulte o volume.");return false;}
    fav_existente=true;fav_anterior_n=n;memcpy(fav_anterior,dados,n);return true;
}
static void fav_adicionar(void){
    if(!fav_valido){mensagem("Arquivo de favoritos inválido; preservado sem alterações.");return;}
    if(codigo_http<200||codigo_http>=300||(web_url_externa(url)&&!gateway_confirmado)){
        mensagem("Carregue uma página válida antes de salvá-la.");return;
    }
    for(unsigned i=0;i<n_fav;i++)if(!strcmp(url,fav[i])){sel_fav=i;mensagem("Esta página já está nos favoritos.");return;}
    if(n_fav>=FAV_MAX){mensagem("Limite de 12 favoritos atingido.");return;}
    copiar_texto(fav[n_fav],url,WEB_URL_MAX);n_fav++;
    if(!fav_gravar()){n_fav--;return;}
    sel_fav=n_fav-1;mensagem(arquivos_persistentes()?"Favorito salvo no disco virtual.":"Favorito salvo nesta sessão.");
    serial_linha("NAVEGADOR: favorito salvo");
}
static void fav_remover(void){
    if(!fav_valido||sel_fav>=n_fav)return;
    char antigo[WEB_URL_MAX];copiar_texto(antigo,fav[sel_fav],sizeof antigo);
    memmove(fav+sel_fav,fav+sel_fav+1,(n_fav-sel_fav-1)*WEB_URL_MAX);n_fav--;
    if(!fav_gravar()){
        memmove(fav+sel_fav+1,fav+sel_fav,(n_fav-sel_fav)*WEB_URL_MAX);copiar_texto(fav[sel_fav],antigo,WEB_URL_MAX);n_fav++;return;
    }
    if(sel_fav>=n_fav&&sel_fav)sel_fav--;
    mensagem("Favorito removido.");serial_linha("NAVEGADOR: favorito removido");
}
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
    cancelar();painel_fav=false;copiar_texto(url,u,sizeof url);copiar_texto(rota,r,sizeof rota);atualizar_campo();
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
void navegador_fechar(void){painel_fav=false;cancelar();if(!doc.total)mensagem("Navegação interrompida. F5 para atualizar.");}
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
    if(t==TECLA_F7){painel_fav=!painel_fav;if(painel_fav){fav_ler();atualizar_campo();}area_sujar();return;}
    if(painel_fav){
        if(t==TECLA_ESC){painel_fav=false;}
        else if(t=='a'||t=='A')fav_adicionar();
        else if(t==TECLA_DELETE)fav_remover();
        else if(t==TECLA_CIMA&&sel_fav)sel_fav--;
        else if(t==TECLA_BAIXO&&sel_fav+1<n_fav)sel_fav++;
        else if(t==10&&fav_valido&&sel_fav<n_fav){navegar(fav[sel_fav],true,false);}
        area_sujar();return;
    }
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
    if(painel_fav){
        texto_grafico(x+16,y+12,"FURYA WEB / FAVORITOS",menta);
        botao(x+l-90,y+6,82,"Fechar",true);
        botao(x+12,y+50,200,"A  Salvar página",fav_valido);
        botao(x+222,y+50,156,"Del  Remover",fav_valido&&n_fav);
        texto_limitado(x+16,y+87,"Somente páginas salvas por você. Histórico não é persistido.",muted,(l-32)/8);
        if(!fav_valido)texto_limitado(x+16,y+116,"Arquivo inválido. Seus dados foram preservados.",claro,(l-32)/8);
        else if(!n_fav)texto_grafico(x+16,y+116,"Nenhum favorito. Salve a página atual com A.",muted);
        unsigned inicio_fav=sel_fav>=12?sel_fav-11:0;
        for(unsigned i=inicio_fav;fav_valido&&i<n_fav;i++){
            int yy=y+111+(int)(i-inicio_fav)*25;if(yy+24>y+a-46)break;
            if(i==sel_fav)retangulo_arredondado(x+10,yy,l-20,24,5,TEMA_DESTAQUE);
            texto_grafico(x+16,yy+3,">",menta);texto_limitado(x+36,yy+3,fav[i],claro,(l-52)/8);
        }
        retangulo(x,y+a-46,l,46,painel);texto_limitado(x+14,y+a-43,estado,claro,(l-28)/8);
        texto_limitado(x+14,y+a-22,"Enter: abrir | A: salvar | Del: remover | F7/Esc: fechar",muted,(l-28)/8);
        return;
    }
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
    texto_limitado(x+14,y+a-22,"F6: endereço | F5: atualizar | F7: favoritos | Tab: link",muted,(l-28)/8);
}
void navegador_clicar(int x,int y,int l,int a){
    if(painel_fav){
        if(y>=6&&y<36&&x>=l-90){painel_fav=false;}
        else if(y>=50&&y<80&&x>=12&&x<212)fav_adicionar();
        else if(y>=50&&y<80&&x>=222&&x<378)fav_remover();
        else if(y>=111&&y<a-46&&fav_valido){
            unsigned i=(unsigned)(y-111)/25;
            if(i<n_fav){sel_fav=i;navegar(fav[i],true,false);}
        }
        area_sujar();return;
    }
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
