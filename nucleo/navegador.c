#include "navegador.h"
#include "web.h"
#include "web_direto.h"
#include "rede.h"
#include "entrada.h"
#include "video.h"
#include "tema.h"
#include "area_trabalho.h"
#include "arquitetura.h"
#include "arquivos.h"
#include "imagem.h"
#include "aplicativos.h"
#include "clipboard.h"
#include "marca.h"

#define DONO_WEB 0x10000u
#define HIST_MAX 16u
static const char inicio[]="http://10.0.2.100:8080/web";
static const char inicio_local[]="furya:inicio",rede_local[]="furya:rede";
static const char html_inicio[]=
    "<html><head><title>Furya Web | Início</title></head><body>"
    "<h1>Furya Web</h1><p>Seu navegador nativo de leitura.</p>"
    "<h2>Explore o sistema</h2>"
    "<p>Ctrl+L: endereço. Ctrl+K: pesquisar na web. Ctrl+T: nova aba.</p>"
    "<a href=\"http://10.0.2.100:8080/web\">Abrir laboratório Furya (REDE=1 ou 2)</a>"
    "<a href=\"https://example.com/\">Exemplo público HTTPS (REDE=2)</a>"
    "<a href=\"furya:rede\">Diagnóstico de rede | informações locais</a>"
    "<h2>Sem internet? Continue no Furya</h2>"
    "<p>Abra arquivos internos digitando brfs:/arquivo.html ou brfs:/notas.txt.</p>"
    "<p>Ctrl+S salva texto lido. Ctrl+Shift+C copia a página para o editor.</p>"
    "<p>Ctrl+Shift+R: modo leitura. Ctrl+Shift+D: HTTP direto (REDE=3).</p>"
    "</body></html>";

/* Três documentos e históricos independentes. A pilha TCP possui um
 * transporte web; navegações explícitas de outras abas aguardam em fila. */
#define WEB_ABAS 3u
typedef struct {
    bool usada,zoom,ancora_pendente,local_valido,direto_preferido,direto_ativo,direto_ok,leitura_preferida;char ancora[WEB_ANCORA_MAX];
    web_documento documento;
    char fonte[WEB_CAP+1];unsigned fonte_n,fonte_scroll;bool fonte_valida,fonte_parcial,mostra_fonte,fonte_leitura;
    imagem_info foto;
    uint32_t foto_pixels[WEB_FOTO_PIXELS];
    uint8_t foto_original[WEB_CAP];unsigned foto_original_n;
    char endereco[WEB_URL_MAX],rota_http[WEB_ROTA_MAX],entrada[WEB_URL_MAX],situacao[120];
    char host_direto[DNS_NOME_MAX],caminho_direto[WEB_URL_MAX];
    char hist[HIST_MAX][WEB_URL_MAX];
    unsigned hist_n,hist_pos,pos_cursor,recebidos,scroll,linhas_visiveis,redirs,http;
    bool editando_endereco,selecao_endereco,transferindo,pedido_enviado,gateway_ok,mostra_fav,espera_rede;
    uint32_t fila_ordem,fila_prazo;
    int link_selecionado;
    char consulta[64];
    unsigned busca_n,busca_ordem,busca_total,busca_linha,busca_coluna;
    bool busca_aberta,form_aberto,parcial,salvar_aberto,salvar_selecao,mostra_hist;unsigned hist_sel,hist_inicio,hist_visiveis;unsigned form_id,form_n,salvar_n;char form_valor[64],salvar_nome[40];
} web_aba;
static web_aba abas[WEB_ABAS],*aba=&abas[0];
static unsigned aba_ativa,aba_rede=WEB_ABAS;static uint32_t fila_contador;
static bool inicializado;
static unsigned internet_modo,internet_codigo;static uint32_t internet_pulsos;
const char *navegador_rede_ultima(unsigned *codigo,uint32_t *segundos){
    if(codigo)*codigo=internet_codigo;
    if(segundos)*segundos=internet_modo?(relogio_pulsos()-internet_pulsos)/FREQUENCIA_RELOGIO:0;
    switch(internet_modo){
        case 1:return "HTTP direto, sem TLS";
        case 2:return "HTTP público via gateway";
        case 3:return "HTTPS via gateway, TLS verificado no host";
        default:return 0;
    }
}
static int mouse_web_x=-1,mouse_web_y=-1;
void navegador_mouse(int x,int y){mouse_web_x=x;mouse_web_y=y;}
#define URL_SUG_MAX 5u
static char url_sug[URL_SUG_MAX][WEB_URL_MAX],ultima_aba[WEB_URL_MAX];
static unsigned url_sug_n;static int url_sug_sel=-1;
static bool ultima_direto,ultima_leitura;
static char resposta[WEB_CAP+1],exportacao[WEB_CAP+1];
#define doc (aba->documento)
#define url (aba->endereco)
#define rota (aba->rota_http)
#define campo (aba->entrada)
#define estado (aba->situacao)
#define historico (aba->hist)
#define n_hist (aba->hist_n)
#define pos_hist (aba->hist_pos)
#define cursor (aba->pos_cursor)
#define n_resposta (aba->recebidos)
#define rolagem (aba->scroll)
#define visiveis (aba->linhas_visiveis)
#define redirecoes (aba->redirs)
#define codigo_http (aba->http)
#define editando (aba->editando_endereco)
#define selecionar_tudo (aba->selecao_endereco)
#define conectado (aba->transferindo)
#define carregando (conectado||aba->espera_rede)
#define enviado (aba->pedido_enviado)
#define gateway_confirmado (aba->gateway_ok)
#define link (aba->link_selecionado)
#define painel_fav (aba->mostra_fav)
#define painel_hist (aba->mostra_hist)
#define FAV_MAX 12u
static const char arquivo_fav[]="/web-favoritos.txt",marca_fav[]="FURYA-WEB-FAVORITOS 1\n";
static char fav[FAV_MAX][WEB_URL_MAX],fav_anterior[sizeof marca_fav+FAV_MAX*WEB_URL_MAX];
static unsigned n_fav,sel_fav,fav_anterior_n;
static bool fav_valido,fav_existente;
#define fundo (TEMA_FUNDO)
#define painel (TEMA_SUPERFICIE)
#define claro (TEMA_TEXTO)
#define menta (TEMA_ACENTO)
#define muted (TEMA_SUAVE)
#define contorno (TEMA_BORDA)
static void mensagem(const char *s){copiar_texto(estado,s,sizeof estado);area_sujar();}
static void fonte_limpar(void){
    aba->fonte_valida=aba->fonte_parcial=aba->mostra_fonte=aba->fonte_leitura=false;aba->fonte_n=aba->fonte_scroll=0;aba->fonte[0]=0;
}
static void fonte_registrar(const web_resposta *r){
    fonte_limpar();if(!r->html||r->imagem||!r->corpo||r->tamanho>WEB_CAP)return;
    for(unsigned i=0;i<r->tamanho;i++)if(!r->corpo[i])return;
    memcpy(aba->fonte,r->corpo,r->tamanho);aba->fonte[r->tamanho]=0;aba->fonte_n=r->tamanho;
    aba->fonte_valida=true;aba->fonte_parcial=r->truncado_gateway;aba->fonte_leitura=r->leitura_gateway;
}
static void fonte_alternar(void){
    if(carregando||!aba->fonte_valida){mensagem("A fonte HTML não está disponível nesta aba.");return;}
    bool nova=!aba->mostra_fonte;
    if(nova)aba->fonte_scroll=rolagem;
    web_resposta r={.html=!nova,.corpo=aba->fonte,.tamanho=aba->fonte_n};
    if(!web_documento_ler(&doc,&r)){mensagem("Não foi possível alternar a fonte.");return;}
    aba->mostra_fonte=nova;aba->parcial=doc.truncado||aba->fonte_parcial;
    if(nova)copiar_texto(doc.titulo,aba->fonte_leitura?"Fonte do modo leitura | texto inerte":"Fonte HTML | texto inerte",sizeof doc.titulo);
    rolagem=nova?0:aba->fonte_scroll;
    if(rolagem>=doc.total)rolagem=doc.total?doc.total-1:0;
    link=-1;aba->busca_aberta=aba->form_aberto=aba->salvar_aberto=false;aba->busca_n=aba->busca_total=aba->busca_ordem=0;
    aba->consulta[0]=0;painel_fav=painel_hist=false;editando=selecionar_tudo=false;
    mensagem(nova?(aba->fonte_leitura?"HTML reduzido no gateway; não é a fonte original.":"Fonte textual, sem executar HTML. Ctrl+S salva bytes."):"Visualização normal restaurada, sem novo GET.");
    serial_linha(nova?"NAVEGADOR: fonte HTML aberta":"NAVEGADOR: fonte HTML fechada");
}

/* Esquema explícito do volume virtual, jamais file:// do hospedeiro. */
static bool brfs_esquema(const char *s){return s&&s[0]=='b'&&s[1]=='r'&&s[2]=='f'&&s[3]=='s'&&s[4]==':';}
static bool http_esquema(const char *s){return web_url_externa(s)||(s&&s[0]=='h'&&s[1]=='t'&&s[2]=='t'&&s[3]=='p'&&s[4]==':');}
static bool brfs_endereco(const char *s,const char *base,char *normal){
    char pasta[CAMINHO_MAX]="/",alvo[CAMINHO_MAX];
    if(brfs_esquema(s)){s+=5;if(s[0]!='/'||s[1]=='/')return false;}
    else{
        if(!brfs_esquema(base)||http_esquema(s)||!caminho_resolver(base+5,"..",pasta))return false;
        if(s[0]=='/'&&s[1]=='/')return false;
    }
    for(const char *p=s;*p;p++)if((uint8_t)*p<33||(uint8_t)*p>126||*p=='?'||*p=='#'||*p==':'||*p=='\\')return false;
    if(!*s||!caminho_resolver(pasta,s,alvo)||!strcmp(alvo,"/"))return false;
    copiar_texto(normal,"brfs:",WEB_URL_MAX);copiar_texto(normal+5,alvo,WEB_URL_MAX-5);return true;
}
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
        if(!(brfs_esquema(candidato)?brfs_endereco(candidato,0,normal):web_url(candidato,0,normal,rota_fav))||strcmp(candidato,normal)){fav_valido=false;return;}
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
    if(!editor_pode_mover(0,arquivo_fav)){mensagem("Salve o documento de favoritos aberto no editor.");return false;}
    if(!arquivos_gravar(arquivo_fav,dados,n)){mensagem("Não foi possível gravar favoritos. Consulte o volume.");return false;}
    fav_existente=true;fav_anterior_n=n;memcpy(fav_anterior,dados,n);editor_atualizar_mudanca(0,arquivo_fav);return true;
}
static void fav_adicionar(void){
    if(!strcmp(url,inicio_local)||!strcmp(url,rede_local)){mensagem("Página interna já está disponível no Furya.");return;}
    if(!fav_valido){mensagem("Arquivo de favoritos inválido; preservado sem alterações.");return;}
    if(!aba->local_valido&&(codigo_http<200||codigo_http>=300||(web_url_externa(url)&&!gateway_confirmado&&!aba->direto_ok))){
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
static void cancelar(void){
    if(conectado&&aba_rede==(unsigned)(aba-abas)){rede_socket_fechar(DONO_WEB,1);aba_rede=WEB_ABAS;}
    conectado=enviado=aba->espera_rede=false;
}
static void erro(const char *s){aba->ancora_pendente=false;cancelar();mensagem(s);serial_texto("NAVEGADOR: ");serial_linha(s);}
static void sugestoes_limpar(void){url_sug_n=0;url_sug_sel=-1;}
static void atualizar_campo(void){if(aba==&abas[aba_ativa])sugestoes_limpar();copiar_texto(campo,url,sizeof campo);cursor=(unsigned)comprimento(campo);editando=selecionar_tudo=false;}
static void adicionar_hist(const char *u){
    if(n_hist&& !strcmp(historico[pos_hist],u))return;
    if(n_hist)n_hist=pos_hist+1;
    if(n_hist==HIST_MAX){memmove(historico,historico+1,(HIST_MAX-1)*WEB_URL_MAX);n_hist--;}
    copiar_texto(historico[n_hist],u,WEB_URL_MAX);pos_hist=n_hist++;
}
static bool ancora_ir(const char *nome){
    unsigned l;
    if(!web_ancora_linha(&doc,nome,&l)){
        mensagem("Seção não encontrada no documento recebido.");serial_linha("NAVEGADOR: seção não encontrada");return false;
    }
    rolagem=l;link=-1;aba->busca_aberta=false;painel_fav=painel_hist=false;
    atualizar_campo();mensagem("Seção do documento aberta.");
    serial_texto("NAVEGADOR: seção ");serial_linha(*nome?nome:"início");return true;
}
static bool extensao_web(const char *p,const char *ext){
    unsigned n=(unsigned)comprimento(p),k=(unsigned)comprimento(ext);return n>=k&&iguais_sem_caixa(p+n-k,ext);
}
static bool abrir_brfs(const char *u,bool novo,bool fragmento,const char *anc){
    const char *p=u+5;const entrada_arquivo *e=arquivos_obter(p);
    if(!e||e->tipo!=1){mensagem("Arquivo BRFS não encontrado.");serial_linha("NAVEGADOR: arquivo BRFS ausente");return false;}
    bool foto=imagem_extensao(p),html=extensao_web(p,".html")||extensao_web(p,".htm");
    bool texto=html||extensao_web(p,".txt")||extensao_web(p,".md")||extensao_web(p,".json")||extensao_web(p,".lp")||extensao_web(p,".brsh");
    if(!foto&&!texto){mensagem("Use HTML, texto/JSON, fonte P/BRSH ou imagem BMP/PPM.");serial_linha("NAVEGADOR: tipo BRFS recusado");return false;}
    if(!foto){
        if(e->tamanho>WEB_CAP){mensagem("Arquivo de texto acima de 32 KiB. Abra no editor.");return false;}
        for(unsigned i=0;i<e->tamanho;i++){uint8_t c=(uint8_t)e->dados[i];if(c<32&&c!='\n'&&c!='\r'&&c!='\t'){mensagem("Arquivo BRFS binário recusado.");return false;}}
    }
    static uint32_t pixels[WEB_FOTO_PIXELS];imagem_info nova={0};
    if(foto&&!imagem_decodificar((const uint8_t*)e->dados,e->tamanho,pixels,WEB_FOTO_PIXELS,&nova)){
        mensagem("Imagem BRFS acima dos limites do navegador. Abra no explorador.");return false;
    }
    cancelar();aba->direto_ativo=aba->direto_ok=false;fonte_limpar();painel_fav=painel_hist=false;copiar_texto(url,u,sizeof url);rota[0]=0;atualizar_campo();
    if(novo)adicionar_hist(url);
    memset(&doc,0,sizeof doc);aba->foto=nova;aba->foto_original_n=0;aba->busca_aberta=aba->form_aberto=aba->salvar_aberto=aba->parcial=false;
    aba->salvar_n=0;aba->form_n=0;aba->form_valor[0]=0;aba->consulta[0]=0;aba->busca_n=aba->busca_ordem=aba->busca_total=0;
    rolagem=0;link=-1;codigo_http=n_resposta=redirecoes=0;enviado=gateway_confirmado=aba->ancora_pendente=false;
    if(foto){memcpy(aba->foto_pixels,pixels,nova.largura*nova.altura*sizeof *pixels);
        if(nova.tipo==IMAGEM_BMP&&nova.bits==8&&e->tamanho<=WEB_CAP){memcpy(aba->foto_original,e->dados,e->tamanho);aba->foto_original_n=e->tamanho;}copiar_texto(doc.titulo,nova.tipo==IMAGEM_PPM?"Imagem PPM local":"Imagem BMP local",sizeof doc.titulo);}
    else{
        web_resposta r={.html=html,.corpo=e->dados,.tamanho=e->tamanho};
        if(!web_documento_ler(&doc,&r)){aba->local_valido=false;mensagem("Documento BRFS inválido.");return false;}
        fonte_registrar(&r);
        aba->parcial=doc.truncado;
        if(!html){const char *nome=p;for(const char *q=p;*q;q++)if(*q=='/')nome=q+1;copiar_texto(doc.titulo,nome,sizeof doc.titulo);}
    }
    aba->local_valido=true;mensagem(aba->parcial?"Documento BRFS exibido parcialmente.":"Documento BRFS aberto | somente leitura | sem rede.");
    serial_texto("NAVEGADOR: BRFS ");serial_texto(p);serial_texto(" | ");serial_linha(doc.titulo);
    if(fragmento)(void)ancora_ir(anc);
    return true;
}
static bool abrir_pagina_interna(const char *endereco,const char *html,bool novo){
    cancelar();aba->direto_ativo=aba->direto_ok=false;painel_fav=painel_hist=false;
    copiar_texto(url,endereco,sizeof url);rota[0]=0;atualizar_campo();if(novo)adicionar_hist(url);
    memset(&doc,0,sizeof doc);aba->foto=(imagem_info){0};aba->foto_original_n=0;
    aba->busca_aberta=aba->form_aberto=aba->salvar_aberto=aba->parcial=false;
    aba->salvar_n=aba->form_n=aba->busca_n=aba->busca_ordem=aba->busca_total=0;
    aba->form_valor[0]=aba->consulta[0]=0;rolagem=0;link=-1;codigo_http=n_resposta=redirecoes=0;
    enviado=gateway_confirmado=aba->ancora_pendente=false;
    web_resposta r={.html=true,.corpo=html,.tamanho=(unsigned)comprimento(html)};
    aba->local_valido=web_documento_ler(&doc,&r);aba->parcial=doc.truncado;fonte_registrar(&r);
    mensagem("Página interna | não usa rede.");
    serial_linha(!strcmp(endereco,rede_local)?"NAVEGADOR: diagnóstico de rede interno":"NAVEGADOR: início interno");return aba->local_valido;
}
static bool abrir_inicio_local(bool novo){return abrir_pagina_interna(inicio_local,html_inicio,novo);}
static char html_rede[2048];
static void rede_html_add(unsigned *n,const char *s){
    unsigned k=(unsigned)comprimento(s);
    if(k>=sizeof html_rede-*n)return;
    memcpy(html_rede+*n,s,k);*n+=k;html_rede[*n]=0;
}
static void rede_html_num(unsigned *n,uint32_t v){char b[12];numero_texto(v,b);rede_html_add(n,b);}
static void rede_html_ip(unsigned *n,const uint8_t ip[4]){
    for(unsigned i=0;i<4;i++){if(i)rede_html_add(n,".");rede_html_num(n,ip[i]);}
}
static bool abrir_rede_local(bool novo){
    rede_info i;rede_informacoes(&i);unsigned n=0;html_rede[0]=0;
    rede_html_add(&n,"<html><head><title>Furya | Diagnóstico de rede</title></head><body><h1>Diagnóstico de rede</h1>");
    if(!i.placa)rede_html_add(&n,"<p>Sem placa de rede virtual. No Nobara: make executar-hd REDE=2</p>");
    else if(!i.dhcp)rede_html_add(&n,"<p>RTL8139 ativa. IPv4 ainda indisponível; aguarde DHCP.</p>");
    else{
        rede_html_add(&n,"<h2>IPv4 ativo</h2><p>Endereço: ");rede_html_ip(&n,i.ipv4);
        rede_html_add(&n,"/24 | Roteador virtual: 10.0.2.2</p><p>Concessão DHCP: ");rede_html_num(&n,i.lease);rede_html_add(&n," segundos.</p>");
    }
    if(i.placa){
        rede_html_add(&n,"<p>Quadros TX: ");rede_html_num(&n,i.tx);rede_html_add(&n," | RX: ");rede_html_num(&n,i.rx);
        rede_html_add(&n," | Erros: ");rede_html_num(&n,i.erros);rede_html_add(&n,"</p>");
    }
    if(i.placa){rede_html_add(&n,"<p>Cache DNS: ");rede_html_num(&n,i.dns_cache_total);rede_html_add(&n," registros | acertos: ");rede_html_num(&n,i.dns_cache_acertos);rede_html_add(&n,"</p>");}
    if(i.dns){rede_html_add(&n,"<p>Último DNS nativo: ");rede_html_add(&n,i.nome_dns);rede_html_add(&n," = ");rede_html_ip(&n,i.dns_ipv4);rede_html_add(&n,"</p>");}
    unsigned codigo;uint32_t segundos;const char *ultimo=navegador_rede_ultima(&codigo,&segundos);
    if(ultimo){
        rede_html_add(&n,"<h2>Última resposta pública nesta sessão</h2><p>HTTP ");rede_html_num(&n,codigo);
        rede_html_add(&n," | ");rede_html_add(&n,ultimo);rede_html_add(&n," | há ");rede_html_num(&n,segundos);rede_html_add(&n," s.</p>");
        serial_texto("REDE: última resposta pública HTTP ");serial_numero(codigo);serial_texto(" | ");serial_linha(ultimo);
    }else{rede_html_add(&n,"<p>Nenhuma resposta pública confirmada nesta sessão.</p>");serial_linha("REDE: sem resposta pública confirmada");}
    rede_html_add(&n,"<h2>Teste a conexão</h2><p>IPv4 ativo ou uma resposta anterior não prova acesso atual à internet. Abra um destino de teste.</p>");
    rede_html_add(&n,"<a href=\"http://10.0.2.100:8080/web\">Laboratório HTTP local</a><a href=\"https://example.com/\">Testar HTTPS público (REDE=2 ou 3)</a>");
    rede_html_add(&n,"<a href=\"http://example.com/\">Testar HTTP público (Ctrl+Shift+D para direto em REDE=3)</a>");
    rede_html_add(&n,"<p>REDE=0: offline. REDE=1: apenas laboratório. REDE=2: gateway público. REDE=3: DNS e HTTP direto opt-in.</p>");
    rede_html_add(&n,"<a href=\"furya:rede\">Atualizar diagnóstico</a><a href=\"furya:inicio\">Voltar ao início</a></body></html>");
    return abrir_pagina_interna(rede_local,html_rede,novo);
}
static int32_t conexao_iniciar(void){
    if(!rede_pronta())return -100;
    if(aba_rede<WEB_ABAS)return -16;
    int32_t d=aba->direto_ativo?rede_socket_abrir_direto(DONO_WEB,aba->host_direto):rede_socket_abrir(DONO_WEB);
    if(d<0)return d;
    aba->espera_rede=false;conectado=true;aba_rede=(unsigned)(aba-abas);mensagem(aba->direto_ativo?"HTTP direto: resolvendo DNS e conectando...":"Conectando ao servidor HTTP...");
    serial_texto("NAVEGADOR: GET ");serial_linha(aba->direto_ativo?"HTTP direto público":web_url_externa(url)?"gateway público":url);
    return 0;
}
static void conexao_erro(int32_t d){
    erro(d==-100?"Rede indisponível. Inicie com REDE=1, 2 ou 3 e aguarde DHCP.":"Não foi possível conectar ao servidor.");
}
static bool navegar(const char *alvo,bool novo,bool redirecionado){
    if(!strcmp(alvo,inicio_local)&&!redirecionado)return abrir_inicio_local(novo);
    if(!strcmp(alvo,rede_local)&&!redirecionado)return abrir_rede_local(novo);

    char u[WEB_URL_MAX],r[WEB_ROTA_MAX],recurso[WEB_URL_MAX],anc[WEB_ANCORA_MAX]="";
    unsigned f=0;while(alvo[f]&&alvo[f]!='#'&&f<WEB_URL_MAX-1)f++;
    if(f==WEB_URL_MAX-1&&alvo[f]){mensagem("Endereço longo demais.");return false;}
    bool fragmento=alvo[f]=='#';
    if(fragmento){
        if(!web_ancora_valida(alvo+f+1)){mensagem("Nome de seção inválido.");return false;}
        copiar_texto(anc,alvo+f+1,sizeof anc);
        if(!f){if(carregando||!doc.total){mensagem("Abra primeiro um documento.");return false;}return ancora_ir(anc);}
    }
    memcpy(recurso,alvo,f);recurso[f]=0;
    if(brfs_esquema(recurso)||(brfs_esquema(url)&&!http_esquema(recurso))){
        if(redirecionado||!brfs_endereco(recurso,url,u)){mensagem("Endereço BRFS inválido. Use brfs:/arquivo.");return false;}
        if(fragmento&&aba->local_valido&&!strcmp(u,url))return ancora_ir(anc);
        return abrir_brfs(u,novo,fragmento,anc);
    }
    if(!web_url(recurso,*url&&!brfs_esquema(url)?url:inicio,u,r)){erro("Endereço inválido. Use HTTP, HTTPS ou brfs:/arquivo.");return false;}
    if(fragmento&&!redirecionado&&!carregando&&doc.total&&!strcmp(u,url))return ancora_ir(anc);
    if(!redirecionado||fragmento){aba->ancora_pendente=fragmento;copiar_texto(aba->ancora,anc,sizeof aba->ancora);}
    cancelar();fonte_limpar();aba->local_valido=false;painel_fav=painel_hist=false;copiar_texto(url,u,sizeof url);copiar_texto(rota,r,sizeof rota);atualizar_campo();
    if(novo)adicionar_hist(url);
    if(redirecionado&&n_hist)copiar_texto(historico[pos_hist],url,WEB_URL_MAX);
    if(!redirecionado)redirecoes=0;
    memset(&doc,0,sizeof doc);aba->foto=(imagem_info){0};aba->foto_original_n=0;aba->busca_aberta=aba->form_aberto=aba->salvar_aberto=aba->parcial=false;aba->salvar_n=0;aba->form_n=0;aba->form_valor[0]=0;aba->consulta[0]=0;aba->busca_n=aba->busca_ordem=aba->busca_total=0;rolagem=0;link=-1;codigo_http=n_resposta=0;enviado=gateway_confirmado=false;
    aba->direto_ok=false;aba->direto_ativo=aba->direto_preferido&&web_url_externa(url)&&url[4]==':';
    if(aba->leitura_preferida&&!aba->direto_ativo&&web_url_externa(url)){
        /* /abrir?url= -> /ler?url=, apenas para o gateway, nunca roteamento arbitrário. */
        size_t n=comprimento(rota);
        if(n>=11&&rota[0]=='/'&&rota[1]=='a'&&rota[2]=='b'&&rota[3]=='r'){memmove(rota+9,rota+11,n-11+1);memcpy(rota,"/ler?url=",9);}
    }
    if(aba->direto_ativo&&!web_direto_partes(url,aba->host_direto,aba->caminho_direto)){
        erro("HTTP direto: somente IPv4/domínio público, porta 80.");return false;
    }
    int32_t d=conexao_iniciar();
    if(d==-16){
        aba->espera_rede=true;aba->fila_ordem=++fila_contador;aba->fila_prazo=relogio_pulsos()+3000u;
        mensagem("Navegação em fila. Aguarda o transporte disponível; Esc cancela.");
        serial_texto("NAVEGADOR: navegação em fila na aba ");serial_numero((unsigned)(aba-abas)+1);serial_linha("");
        return true;
    }
    if(d<0){conexao_erro(d);return false;}
    return true;
}
static void selecionar_aba(unsigned i){
    if(i>=WEB_ABAS||!abas[i].usada||i==aba_ativa)return;
    sugestoes_limpar();painel_fav=painel_hist=false;aba_ativa=i;aba=&abas[i];
    painel_fav=painel_hist=false;area_sujar();
    serial_texto("NAVEGADOR: aba ativa ");serial_numero(i+1);serial_linha("");
}
static void iniciar_aba(unsigned i){
    memset(&abas[i],0,sizeof abas[i]);abas[i].usada=true;abas[i].link_selecionado=-1;
}
static void nova_aba(void){
    for(unsigned i=0;i<WEB_ABAS;i++)if(!abas[i].usada){
        iniciar_aba(i);selecionar_aba(i);editando=true;selecionar_tudo=true;
        mensagem("Nova aba. Digite uma URL ou abra Início.");
        serial_linha("NAVEGADOR: nova aba");return;
    }
    mensagem("Limite de três abas.");
}
static void proxima_aba(void){
    for(unsigned i=1;i<WEB_ABAS;i++){unsigned n=(aba_ativa+i)%WEB_ABAS;if(abas[n].usada){selecionar_aba(n);return;}}
}
static void fechar_aba(void){
    if(*url){copiar_texto(ultima_aba,url,sizeof ultima_aba);ultima_direto=aba->direto_preferido;ultima_leitura=aba->leitura_preferida;}
    sugestoes_limpar();
    unsigned antiga=aba_ativa;
    for(unsigned i=1;i<WEB_ABAS;i++){
        unsigned n=(antiga+i)%WEB_ABAS;if(!abas[n].usada)continue;
        cancelar();selecionar_aba(n);memset(&abas[antiga],0,sizeof abas[antiga]);
        serial_linha("NAVEGADOR: aba fechada");return;
    }
    cancelar();iniciar_aba(antiga);editando=true;selecionar_tudo=true;
    mensagem("Nova aba. Digite uma URL ou abra Início.");
}
static void reabrir_aba(void){
    if(!ultima_aba[0]){mensagem("Nenhuma aba fechada nesta sessão.");return;}
    unsigned livre=WEB_ABAS;
    if(!*url&&!carregando&&!doc.total)livre=aba_ativa;
    else for(unsigned i=0;i<WEB_ABAS;i++)if(!abas[i].usada){livre=i;break;}
    if(livre==WEB_ABAS){mensagem("Feche uma aba antes de restaurar.");return;}
    char destino[WEB_URL_MAX];copiar_texto(destino,ultima_aba,sizeof destino);ultima_aba[0]=0;
    iniciar_aba(livre);selecionar_aba(livre);aba->direto_preferido=ultima_direto;aba->leitura_preferida=ultima_leitura;
    serial_linha("NAVEGADOR: aba reaberta");
    navegar(destino,true,false);
}
void navegador_abrir(void){
    if(!inicializado){inicializado=true;iniciar_aba(0);if(rede_pronta())navegar(inicio,true,false);else{serial_linha("NAVEGADOR: Rede indisponível; início interno");abrir_inicio_local(true);}}
}
void navegador_fechar(void){
    painel_fav=painel_hist=false;
    web_aba *anterior=aba;
    for(unsigned i=0;i<WEB_ABAS;i++)if(abas[i].usada){
        aba=&abas[i];
        if(carregando){cancelar();if(!doc.total)mensagem("Navegação interrompida. F5 para atualizar.");}
    }
    aba=anterior;
}
static void navegador_preparar_comando(void){
    /* Abertura por comando não faz GET implícito à página inicial. */
    if(!inicializado){inicializado=true;iniciar_aba(0);}
    area_abrir(APP_NAVEGADOR);
}
bool navegador_ir(const char *destino,bool direto){
    if(!destino||!*destino||comprimento(destino)>=WEB_URL_MAX)return false;
    if(direto&&(!web_url_externa(destino)||destino[4]!=':'))return false;
    navegador_preparar_comando();
    aba->direto_preferido=direto;aba->leitura_preferida=false;
    return navegar(destino,true,false);
}
bool navegador_pesquisar(const char *consulta,bool wiki){
    char alvo[WEB_URL_MAX];if(!web_pesquisa_url(consulta,wiki,alvo))return false;
    navegador_preparar_comando();aba->direto_preferido=false;aba->leitura_preferida=true;
    serial_linha(wiki?"NAVEGADOR: pesquisa Wikipédia":"NAVEGADOR: pesquisa DuckDuckGo");
    return navegar(alvo,true,false);
}
void navegador_abrir_rede(void){
    if(!inicializado){inicializado=true;iniciar_aba(0);}
    area_abrir(APP_NAVEGADOR);navegar(rede_local,true,false);
}
static void parar_navegacao(void){cancelar();mensagem("Navegação cancelada.");serial_linha("NAVEGADOR: navegação cancelada");}
static void recarregar(void){if(*url)navegar(url,false,false);else navegar(inicio_local,true,false);}
static void voltar(void){if(n_hist&&pos_hist){pos_hist--;navegar(historico[pos_hist],false,false);}}
static void avancar(void){if(pos_hist+1<n_hist){pos_hist++;navegar(historico[pos_hist],false,false);}}
static void foco_endereco(void){aba->busca_aberta=false;editando=true;selecionar_tudo=true;cursor=(unsigned)comprimento(campo);sugestoes_limpar();fav_ler();area_sujar();}
static char url_minuscula(char c){return c>='A'&&c<='Z'?(char)(c+32):c;}
static bool url_prefixo(const char *s,const char *termo){while(*termo&&*s&&url_minuscula(*s)==url_minuscula(*termo)){s++;termo++;}return !*termo;}
static bool url_candidato(const char *s){
    if(url_prefixo(s,campo))return true;
    if(url_prefixo(s,"https://"))return url_prefixo(s+8,campo);
    if(url_prefixo(s,"http://"))return url_prefixo(s+7,campo);
    return false;
}
static void sugestao_add(const char *s){
    if(url_sug_n>=URL_SUG_MAX||!s||!*s||!url_candidato(s))return;
    for(unsigned i=0;i<url_sug_n;i++)if(!strcmp(url_sug[i],s))return;
    copiar_texto(url_sug[url_sug_n++],s,WEB_URL_MAX);
}
static void sugestoes_atualizar(void){
    sugestoes_limpar();
    if(!editando||selecionar_tudo||campo[0]=='?'||comprimento(campo)<2)return;
    for(unsigned k=0;k<n_hist;k++)sugestao_add(historico[n_hist-1-k]);
    if(fav_valido)for(unsigned i=0;i<n_fav;i++)sugestao_add(fav[i]);
    for(unsigned i=0;i<WEB_ABAS;i++)if(i!=aba_ativa&&abas[i].usada)
        for(unsigned k=0;k<abas[i].hist_n;k++)sugestao_add(abas[i].hist[abas[i].hist_n-1-k]);
}
static void sugestao_escolher(bool navegar_agora){
    if(url_sug_sel<0||(unsigned)url_sug_sel>=url_sug_n)return;
    char s[WEB_URL_MAX];copiar_texto(s,url_sug[url_sug_sel],sizeof s);sugestoes_limpar();
    if(navegar_agora){navegar(s,true,false);return;}
    copiar_texto(campo,s,sizeof campo);cursor=(unsigned)comprimento(campo);selecionar_tudo=false;
    serial_linha("NAVEGADOR: sugestão preenchida sem navegar");area_sujar();
}

static bool clicavel(const web_linha *l){return l->estilo==WEB_LINK||l->estilo==WEB_FORM;}
static void abrir_link(unsigned i){
    if(i>=doc.total)return;
    if(doc.linhas[i].estilo==WEB_LINK&&doc.linhas[i].href[0]){
        if(brfs_esquema(doc.linhas[i].href)&&!aba->local_valido){mensagem("Link externo para arquivo BRFS bloqueado.");return;}
        navegar(doc.linhas[i].href,true,false);
    }
    else if(doc.linhas[i].estilo==WEB_FORM&&doc.linhas[i].formulario<doc.total_forms){
        unsigned id=doc.linhas[i].formulario;char u[WEB_URL_MAX];
        if(!web_form_url(&doc.forms[id],url,"",u)){mensagem("Consulta bloqueada: destino inválido ou fora da origem.");serial_linha("NAVEGADOR: consulta bloqueada");return;}
        aba->form_id=id;aba->form_aberto=true;aba->form_n=0;aba->form_valor[0]=0;aba->busca_aberta=false;editando=selecionar_tudo=false;
        mensagem("Consulta GET: digite um termo público. Enter envia, Esc cancela.");serial_linha("NAVEGADOR: consulta GET aberta");
    }
}
static void form_tecla(uint16_t t){
    if(t==TECLA_ESC){aba->form_aberto=false;aba->form_n=0;aba->form_valor[0]=0;mensagem("Consulta cancelada.");return;}
    if(t==10){
        char u[WEB_URL_MAX];
        if(aba->form_id>=doc.total_forms||!web_form_url(&doc.forms[aba->form_id],url,aba->form_valor,u)){mensagem("Consulta inválida ou longa demais.");return;}
        aba->form_aberto=false;navegar(u,true,false);return;
    }
    if(t==8&&aba->form_n){do aba->form_n--;while(aba->form_n&&((uint8_t)aba->form_valor[aba->form_n]&0xc0)==0x80);aba->form_valor[aba->form_n]=0;}
    else if(t>=32&&t<=126&&aba->form_n+1<sizeof aba->form_valor){aba->form_valor[aba->form_n++]=(char)t;aba->form_valor[aba->form_n]=0;}
    else if(t>=160&&t<256&&aba->form_n+2<sizeof aba->form_valor){aba->form_valor[aba->form_n++]=(char)(0xc0|(t>>6));aba->form_valor[aba->form_n++]=(char)(0x80|(t&63));aba->form_valor[aba->form_n]=0;}
    area_sujar();
}
static void atualizar_rede(void){
    if(!conectado)return;
    int32_t e=rede_socket_estado(DONO_WEB,1);
    if(e<0){erro(aba->direto_ativo?"HTTP direto indisponível. Use REDE=3 ou gateway.":"Conexão encerrada ou tempo limite.");return;}
    if(!e)return;
    if(!enviado){
        char pedido[WEB_PEDIDO_MAX];const char *p="GET ";
        const char *destino=aba->direto_ativo?aba->caminho_direto:rota;
        const char *host=aba->direto_ativo?aba->host_direto:"10.0.2.100:8080";
        const char *versao=" HTTP/1.0\r\nHost: ";
        const char *final=aba->direto_ativo?"\r\nUser-Agent: Furya-Web/0.2\r\nAccept: text/html, text/plain, application/json\r\nAccept-Encoding: identity\r\nConnection: close\r\n\r\n":"\r\nConnection: close\r\n\r\n";
        const char *partes[]={p,destino,versao,host,final};unsigned w=0;
        for(unsigned i=0;i<sizeof partes/sizeof *partes;i++){
            unsigned n=(unsigned)comprimento(partes[i]);if(n>sizeof pedido-w){erro("Endereço HTTP excede o limite.");return;}
            memcpy(pedido+w,partes[i],n);w+=n;
        }
        int32_t n=rede_socket_enviar(DONO_WEB,1,(const uint8_t*)pedido,w);
        if(n<0){erro("Falha no envio HTTP.");return;}
        enviado=true;mensagem("Recebendo página...");
    }
    for(unsigned i=0;i<16;i++){
        uint8_t buf[256];int32_t n=rede_socket_ler(DONO_WEB,1,buf,sizeof buf);
        if(n==-11)return;
        if(n<0){erro("Falha ao receber resposta HTTP.");return;}
        if(n==0){
            cancelar();resposta[n_resposta]=0;web_resposta r;
            if(!(aba->direto_ativo?web_direto_resposta(resposta,n_resposta,&r):web_http_resposta(resposta,n_resposta,&r))){erro("Resposta HTTP inválida ou tipo de conteúdo não suportado.");return;}
            if(aba->direto_ativo&&r.codigo>=300&&r.codigo<400&&r.localizacao[0]){
                if(++redirecoes>4){erro("Limite de redirecionamentos atingido.");return;}
                navegar(r.localizacao,false,true);return;
            }
            if(!web_url_externa(url)&&r.codigo>=300&&r.codigo<400&&r.localizacao[0]){
                if(++redirecoes>4){erro("Limite de redirecionamentos atingido.");return;}
                if(web_url_externa(r.localizacao)||r.localizacao[0]!='/'||r.localizacao[1]=='/'){erro("Redirecionamento local inválido.");return;}
                navegar(r.localizacao,false,true);return;
            }
            if(r.imagem){
                if(!imagem_decodificar((const uint8_t*)r.corpo,r.tamanho,aba->foto_pixels,WEB_FOTO_PIXELS,&aba->foto)||
                   (r.imagem==WEB_BMP&&aba->foto.tipo!=IMAGEM_BMP)||(r.imagem==WEB_PPM&&aba->foto.tipo!=IMAGEM_PPM)){
                    aba->foto=(imagem_info){0};aba->foto_original_n=0;erro("Imagem HTTP inválida ou acima dos limites.");return;
                }
                if(aba->foto.tipo==IMAGEM_BMP&&aba->foto.bits==8&&r.tamanho<=WEB_CAP){
                    memcpy(aba->foto_original,r.corpo,r.tamanho);aba->foto_original_n=r.tamanho;
                }
                copiar_texto(doc.titulo,aba->foto.bits==8?"Imagem BMP indexada":r.imagem==WEB_BMP?"Imagem BMP":"Imagem PPM",sizeof doc.titulo);
            }else if(!web_documento_ler(&doc,&r)){erro("Não foi possível interpretar o documento.");return;}
            fonte_registrar(&r);
            if(r.leitura_gateway)serial_linha("NAVEGADOR: versão de leitura recebida");
            if(aba->direto_ativo)aba->direto_ok=true;
            if(!aba->direto_ativo&&web_url_externa(url)&&r.url_gateway[0]){
                gateway_confirmado=true;copiar_texto(url,r.url_gateway,sizeof url);atualizar_campo();
                if(n_hist)copiar_texto(historico[pos_hist],url,WEB_URL_MAX);
            }
            if(aba->direto_ativo||gateway_confirmado){
                internet_modo=aba->direto_ativo?1u:url[4]=='s'?3u:2u;
                internet_codigo=r.codigo;internet_pulsos=relogio_pulsos();
            }
            codigo_http=r.codigo;aba->parcial=doc.truncado||r.truncado_gateway;rolagem=0;link=-1;mensagem(r.imagem?"Imagem recebida. Backspace volta à página.":r.leitura_gateway?(doc.truncado||r.truncado_gateway?"Modo leitura parcial | HTML reduzido no gateway.":"Modo leitura | HTML reduzido no gateway."):doc.truncado||r.truncado_gateway?"Página exibida parcialmente (limite de conteúdo).":"Página recebida e exibida.");
            serial_texto("NAVEGADOR: HTTP ");serial_numero(codigo_http);serial_texto(" | ");serial_linha(doc.titulo);
            if(aba->ancora_pendente){aba->ancora_pendente=false;(void)ancora_ir(aba->ancora);}
            if(r.imagem){serial_texto("NAVEGADOR: imagem ");serial_numero(aba->foto.largura);serial_texto("x");serial_numero(aba->foto.altura);serial_linha("");}
            return;
        }
        if((unsigned)n>WEB_CAP-n_resposta){erro("Resposta excede o limite de 32 KiB.");return;}
        memcpy(resposta+n_resposta,buf,(unsigned)n);n_resposta+=(unsigned)n;area_sujar();
    }
}
void navegador_atualizar(void){
    web_aba *anterior=aba;
    if(aba_rede<WEB_ABAS){aba=&abas[aba_rede];atualizar_rede();}
    unsigned candidata=WEB_ABAS;uint32_t agora=relogio_pulsos();
    for(unsigned i=0;i<WEB_ABAS;i++)if(abas[i].usada&&abas[i].espera_rede){
        aba=&abas[i];
        if((int32_t)(agora-aba->fila_prazo)>=0){erro("Navegação em fila expirou. F5 para tentar novamente.");continue;}
        if(candidata==WEB_ABAS||(int32_t)(aba->fila_ordem-abas[candidata].fila_ordem)<0)candidata=i;
    }
    if(aba_rede>=WEB_ABAS&&candidata<WEB_ABAS){
        aba=&abas[candidata];int32_t d=conexao_iniciar();if(d<0&&d!=-16)conexao_erro(d);
    }
    aba=anterior;
}
static void selecionar_link(void){
    if(!doc.total)return;
    for(unsigned i=1;i<=doc.total;i++){
        unsigned n=(unsigned)(link+1+i-1)%doc.total;
        if(!clicavel(&doc.linhas[n]))continue;
        link=(int)n;if(n<rolagem||n>=rolagem+visiveis)rolagem=n;return;
    }
}
static bool campo_pesquisa(void){return campo[0]=='?'&&(campo[1]==' '||(campo[1]=='w'&&campo[2]==' '));}
static unsigned campo_avancar(unsigned pos,unsigned n){
    if(pos>=n)return n;
    pos++;while(pos<n&&((uint8_t)campo[pos]&0xc0)==0x80)pos++;return pos;
}
static unsigned campo_voltar(unsigned pos){
    if(!pos)return 0;
    pos--;while(pos&&((uint8_t)campo[pos]&0xc0)==0x80)pos--;return pos;
}
static void pesquisa_abrir(void){
    painel_fav=painel_hist=false;aba->busca_aberta=false;editando=true;
    copiar_texto(campo,"? ",sizeof campo);cursor=2;selecionar_tudo=false;sugestoes_limpar();
    mensagem("Pesquisar na web: ? termo | ?w termo: Wikipédia. Enter envia.");
}
static void navegar_campo(void){
    if(campo_pesquisa()){
        bool wiki=campo[1]=='w';char alvo[WEB_URL_MAX];
        if(!web_pesquisa_url(campo+(wiki?3:2),wiki,alvo)){mensagem("Pesquisa vazia ou longa demais.");return;}
        serial_linha(wiki?"NAVEGADOR: pesquisa Wikipédia":"NAVEGADOR: pesquisa DuckDuckGo");
        aba->leitura_preferida=true;navegar(alvo,true,false);return;
    }
    /* O atalho para domínio não se aplica a links internos/relativos. */
    if(campo[0]&&campo[0]!='/'&&campo[0]!='.'&&!web_url_externa(campo)){
        bool ponto=false,dominio=true;unsigned n=0;
        for(;campo[n]&&campo[n]!='/';n++){
            char c=campo[n];if(c=='.')ponto=true;
            else if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'))dominio=false;
        }
        if(dominio&&ponto&&n&&campo[n-1]!='.'&&comprimento(campo)+8<WEB_URL_MAX){
            char alvo[WEB_URL_MAX];copiar_texto(alvo,"https://",sizeof alvo);
            copiar_texto(alvo+8,campo,sizeof alvo-8);
            navegar(alvo,true,false);return;
        }
    }
    navegar(campo,true,false);
}
static void busca_editar(int delta,bool reiniciar){
    unsigned total=web_buscar(&doc,aba->consulta,0,0,0);
    aba->busca_total=total;
    if(!total){aba->busca_ordem=0;aba->busca_linha=UINT32_MAX;area_sujar();return;}
    if(reiniciar||!aba->busca_ordem||aba->busca_ordem>total)aba->busca_ordem=1;
    else if(delta>0)aba->busca_ordem=aba->busca_ordem%total+1;
    else if(delta<0)aba->busca_ordem=aba->busca_ordem==1?total:aba->busca_ordem-1;
    web_buscar(&doc,aba->consulta,aba->busca_ordem,&aba->busca_linha,&aba->busca_coluna);
    rolagem=aba->busca_linha;link=-1;area_sujar();
    serial_texto("NAVEGADOR: busca ocorrência ");serial_numero(aba->busca_ordem);serial_texto("/");serial_numero(total);serial_linha("");
}
static void busca_abrir(void){
    if(aba->foto.tipo!=IMAGEM_NENHUMA||!doc.total){mensagem("Nenhum texto para localizar.");return;}
    painel_fav=painel_hist=false;editando=selecionar_tudo=false;aba->busca_aberta=!aba->busca_aberta;
    if(aba->busca_aberta)busca_editar(0,true);
    area_sujar();
}
static void busca_tecla(uint16_t t){
    if(t==TECLA_ESC){aba->busca_aberta=false;area_sujar();return;}
    if(t==10||t==TECLA_BAIXO){busca_editar(1,false);return;}
    if(t==TECLA_CIMA){busca_editar(-1,false);return;}
    if(t==8&&aba->busca_n){
        aba->busca_n--;while(aba->busca_n&&((uint8_t)aba->consulta[aba->busca_n]&0xc0)==0x80)aba->busca_n--;
        aba->consulta[aba->busca_n]=0;busca_editar(0,true);
    }
    else if(t>=32&&t<=126&&aba->busca_n+1<sizeof aba->consulta){
        aba->consulta[aba->busca_n++]=(char)t;aba->consulta[aba->busca_n]=0;busca_editar(0,true);
    }
    else if(t>=160&&t<256&&aba->busca_n+2<sizeof aba->consulta){
        aba->consulta[aba->busca_n++]=(char)(0xc0|(t>>6));
        aba->consulta[aba->busca_n++]=(char)(0x80|(t&63));aba->consulta[aba->busca_n]=0;busca_editar(0,true);
    }
    if(aba->busca_n){serial_texto("NAVEGADOR: busca total ");serial_numero(aba->busca_total);serial_linha("");}
}
/* Exporta exclusivamente a apresentação já carregada, com nome seguro
 * em BRFS. Não faz nova requisição, não grava HTML ativo nem sobrescreve. */
static bool exportar_anexar(unsigned *n,const char *s){
    unsigned tam=(unsigned)comprimento(s);if(tam>WEB_CAP-*n)return false;
    memcpy(exportacao+*n,s,tam);*n+=tam;return true;
}
static bool exportar_conteudo(unsigned *n){
    *n=0;
    if(aba->mostra_fonte&&aba->fonte_valida){memcpy(exportacao,aba->fonte,aba->fonte_n);*n=aba->fonte_n;return true;}
    if(aba->foto.tipo!=IMAGEM_NENHUMA){
        if(aba->foto_original_n){memcpy(exportacao,aba->foto_original,aba->foto_original_n);*n=aba->foto_original_n;return true;}
        unsigned w=aba->foto.largura,h=aba->foto.altura;char a[12],b[12];
        if(!w||!h||w>WEB_FOTO_PIXELS/h)return false;
        numero_texto(w,a);numero_texto(h,b);
        if(!exportar_anexar(n,"P6\n")||!exportar_anexar(n,a)||!exportar_anexar(n," ")||
           !exportar_anexar(n,b)||!exportar_anexar(n,"\n255\n")||w*h>(WEB_CAP-*n)/3)return false;
        for(unsigned i=0;i<w*h;i++){
            uint32_t c=aba->foto_pixels[i];exportacao[(*n)++]=(char)(c>>16);exportacao[(*n)++]=(char)(c>>8);exportacao[(*n)++]=(char)c;
        }
        return true;
    }
    if(!exportar_anexar(n,doc.titulo)||!exportar_anexar(n,"\n\n"))return false;
    for(unsigned i=0;i<doc.total;i++)if(!exportar_anexar(n,doc.linhas[i].texto)||!exportar_anexar(n,"\n"))return false;
    return true;
}
static void salvar_abrir(void){
    if(carregando||(aba->parcial&&(!aba->mostra_fonte||aba->fonte_parcial))||(!aba->local_valido&&(codigo_http<200||codigo_http>=300||(web_url_externa(url)&&!gateway_confirmado&&!aba->direto_ok)))){
        mensagem("Salve apenas documentos completos e recebidos com sucesso.");return;
    }
    aba->busca_aberta=aba->form_aberto=false;painel_fav=painel_hist=false;editando=selecionar_tudo=false;
    aba->salvar_aberto=aba->salvar_selecao=true;
    copiar_texto(aba->salvar_nome,aba->foto.tipo!=IMAGEM_NENHUMA?"imagem":"pagina",sizeof aba->salvar_nome);
    aba->salvar_n=(unsigned)comprimento(aba->salvar_nome);
    mensagem("Digite nome simples. Enter salva; Esc cancela. Sem sobrescrita.");
}
static void salvar_confirmar(void){
    if(!aba->salvar_n){mensagem("Informe o nome do arquivo.");return;}
    char caminho[CAMINHO_MAX];const char *dir="/downloads",*ext=aba->foto_original_n?".bmp":aba->foto.tipo!=IMAGEM_NENHUMA?".ppm":".txt";
    copiar_texto(caminho,"/downloads/",sizeof caminho);
    unsigned n=(unsigned)comprimento(caminho);memcpy(caminho+n,aba->salvar_nome,aba->salvar_n);n+=aba->salvar_n;copiar_texto(caminho+n,ext,sizeof caminho-n);
    if(arquivos_obter(caminho)||!editor_pode_mover(0,caminho)){
        mensagem("Nome já existe ou está alterado no editor. Escolha outro.");serial_linha("NAVEGADOR: exportação recusada, nome ocupado");return;
    }
    unsigned tam;if(!exportar_conteudo(&tam)||tam>arquivos_limite_bytes()){
        mensagem("Conteúdo excede a capacidade por arquivo do BRFS.");serial_linha("NAVEGADOR: exportação excede volume");return;
    }
    if(!arquivos_diretorio(dir)&&!arquivos_criar_pasta(dir)){mensagem(arquivos_erro());return;}
    if(!arquivos_gravar(caminho,exportacao,tam)){mensagem(arquivos_erro());return;}
    aba->salvar_aberto=false;
    mensagem(arquivos_persistentes()?"Arquivo salvo em /downloads no disco virtual.":"Arquivo salvo em /downloads nesta sessão.");
    serial_texto("NAVEGADOR: exportado ");serial_linha(caminho);
}
static void salvar_tecla(uint16_t t){
    if(t==TECLA_ESC){aba->salvar_aberto=false;mensagem("Exportação cancelada.");return;}
    if(t==10){salvar_confirmar();return;}
    if(t==TECLA_CTRL_A){aba->salvar_selecao=true;area_sujar();return;}
    if(t==8){if(aba->salvar_selecao){aba->salvar_n=0;aba->salvar_selecao=false;}else if(aba->salvar_n)aba->salvar_n--;aba->salvar_nome[aba->salvar_n]=0;}
    else if((t>='a'&&t<='z')||(t>='A'&&t<='Z')||(t>='0'&&t<='9')||t=='_'||t=='-'){
        if(aba->salvar_selecao){aba->salvar_n=0;aba->salvar_selecao=false;}
        if(aba->salvar_n+1<sizeof aba->salvar_nome){aba->salvar_nome[aba->salvar_n++]=(char)t;aba->salvar_nome[aba->salvar_n]=0;}
    }
    area_sujar();
}
/* Histórico local à aba, somente desta sessão, sem escrita em disco.
 * Abrir uma entrada navega sem duplicá-la; apagar mantém a página atual. */
static void hist_ajustar(void){
    if(!n_hist){aba->hist_sel=aba->hist_inicio=0;return;}
    if(aba->hist_sel>=n_hist)aba->hist_sel=n_hist-1;
    if(aba->hist_sel<aba->hist_inicio)aba->hist_inicio=aba->hist_sel;
    if(aba->hist_visiveis&&aba->hist_sel>=aba->hist_inicio+aba->hist_visiveis)aba->hist_inicio=aba->hist_sel-aba->hist_visiveis+1;
}
static void hist_abrir(void){
    painel_hist=!painel_hist;painel_fav=false;aba->busca_aberta=false;atualizar_campo();
    if(painel_hist){aba->hist_sel=pos_hist;aba->hist_inicio=0;hist_ajustar();serial_linha("NAVEGADOR: histórico da aba aberto");}
    area_sujar();
}
static void hist_ir(unsigned i){
    if(i>=n_hist)return;
    pos_hist=i;painel_hist=false;navegar(historico[pos_hist],false,false);
}
static void hist_limpar(void){
    char atual[WEB_URL_MAX];copiar_texto(atual,url,sizeof atual);memset(historico,0,sizeof aba->hist);n_hist=pos_hist=0;
    if(atual[0])adicionar_hist(atual);
    aba->hist_sel=aba->hist_inicio=0;mensagem("Histórico da aba limpo; página atual preservada.");serial_linha("NAVEGADOR: histórico limpo");
}
static void hist_tecla(uint16_t t){
    if(t==TECLA_ESC)painel_hist=false;
    else if(t==TECLA_CIMA&&aba->hist_sel)aba->hist_sel--;
    else if(t==TECLA_BAIXO&&aba->hist_sel+1<n_hist)aba->hist_sel++;
    else if(t==TECLA_HOME)aba->hist_sel=0;
    else if(t==TECLA_END&&n_hist)aba->hist_sel=n_hist-1;
    else if(t==TECLA_DELETE)hist_limpar();
    else if(t==10)hist_ir(aba->hist_sel);
    hist_ajustar();area_sujar();
}
static void zoom_definir(bool maior){
    if(aba->zoom==maior)return;
    aba->zoom=maior;visiveis=0;
    mensagem(maior?"Texto ampliado 200% nesta aba.":"Texto normal 100% nesta aba.");
    serial_linha(maior?"NAVEGADOR: zoom 200%":"NAVEGADOR: zoom 100%");
}
/* Copia a apresentação renderizada, não HTML, cookies ou campos ocultos. */
static void copiar_pagina(void){
    if(carregando||(aba->parcial&&(!aba->mostra_fonte||aba->fonte_parcial))||aba->foto.tipo!=IMAGEM_NENHUMA||
       (!aba->local_valido&&(codigo_http<200||codigo_http>=300||(web_url_externa(url)&&!gateway_confirmado&&!aba->direto_ok)))){
        mensagem("Copie apenas uma página de texto completa.");return;
    }
    unsigned n=0;
    if(!exportar_conteudo(&n)||!n||!clipboard_gravar(exportacao,n)){
        mensagem("Página excede 8 KiB; use Ctrl+S para salvar.");return;
    }
    mensagem("Texto da página copiado. Cole no Furya Code.");
    serial_linha("NAVEGADOR: página copiada");
}
/* Abrir link focado em outra aba, resolvendo o endereço na origem antes
 * de trocar o documento. Fragmentos são absolutos; nenhum formulário é enviado. */
static void link_nova_aba(void){
    if(link<0||(unsigned)link>=doc.total||doc.linhas[link].estilo!=WEB_LINK||!doc.linhas[link].href[0]){
        mensagem("Selecione um link com Tab antes de abrir outra aba.");return;
    }
    unsigned livre=WEB_ABAS;for(unsigned i=0;i<WEB_ABAS;i++)if(!abas[i].usada){livre=i;break;}
    if(livre==WEB_ABAS){mensagem("Limite de três abas.");serial_linha("NAVEGADOR: limite de abas");return;}
    const char *href=doc.linhas[link].href;
    char recurso[WEB_URL_MAX],normal[WEB_URL_MAX],r[WEB_ROTA_MAX];
    unsigned f=0;while(href[f]&&href[f]!='#'&&f<WEB_URL_MAX-1)f++;
    if(href[f]&&href[f]!='#'){mensagem("Link longo demais.");return;}
    bool frag=href[f]=='#';
    if(frag&&!web_ancora_valida(href+f+1)){mensagem("Nome de seção inválido.");return;}
    if(!f){copiar_texto(normal,url,sizeof normal);if(!normal[0])return;}
    else{
        memcpy(recurso,href,f);recurso[f]=0;
        if(!strcmp(recurso,inicio_local)||!strcmp(recurso,rede_local)){
            iniciar_aba(livre);selecionar_aba(livre);navegar(recurso,true,false);return;
        }
        if(brfs_esquema(recurso)&&!aba->local_valido){mensagem("Link externo para arquivo BRFS bloqueado.");return;}
        if(brfs_esquema(recurso)||(brfs_esquema(url)&&!http_esquema(recurso))){
            if(!brfs_endereco(recurso,url,normal)){mensagem("Link BRFS inválido.");return;}
        }else if(!web_url(recurso,*url&&!brfs_esquema(url)?url:inicio,normal,r)){
            mensagem("Link inválido.");return;
        }
    }
    if(frag){
        unsigned n=(unsigned)comprimento(normal),a=(unsigned)comprimento(href+f);
        if(a>=sizeof normal-n){mensagem("Endereço da seção longo demais.");return;}
        memcpy(normal+n,href+f,a+1);
    }
    iniciar_aba(livre);selecionar_aba(livre);
    serial_linha("NAVEGADOR: link em nova aba");
    navegar(normal,true,false);
}
static void navegador_copiar(void){
    const char *s=editando?campo:url;
    if(aba->form_aberto)s=aba->form_valor;
    else if(aba->busca_aberta)s=aba->consulta;
    else if(aba->salvar_aberto)s=aba->salvar_nome;
    else if(painel_hist&&aba->hist_sel<n_hist)s=historico[aba->hist_sel];
    else if(painel_fav&&sel_fav<n_fav)s=fav[sel_fav];
    if(*s&&clipboard_gravar(s,(unsigned)comprimento(s))){mensagem("Texto copiado nesta sessão.");serial_linha("NAVEGADOR: texto copiado");}
    else mensagem("Nada para copiar.");
}
static void navegador_colar(void){
    unsigned n;const char *s=clipboard_ler(&n);if(!n){mensagem("Área de transferência vazia.");return;}
    if(aba->salvar_aberto){mensagem("Digite o nome seguro para exportar.");return;}
    bool termo=aba->busca_aberta||aba->form_aberto||(editando&&campo_pesquisa()&&!selecionar_tudo)||(n>=2&&s[0]=='?'&&(s[1]==' '||(n>=3&&s[1]=='w'&&s[2]==' ')));
    for(unsigned i=0;i<n;i++){
        uint8_t c=(uint8_t)s[i];if(c<32||c==127||(!termo&&(c==32||c>126))){mensagem("Texto incompatível com este campo.");return;}
    }
    if(aba->form_aberto){
        if(n>=sizeof aba->form_valor-aba->form_n){mensagem("Termo longo demais.");return;}
        memcpy(aba->form_valor+aba->form_n,s,n+1);aba->form_n+=n;
    }else if(aba->busca_aberta){
        if(n>=sizeof aba->consulta-aba->busca_n){mensagem("Busca longa demais.");return;}
        memcpy(aba->consulta+aba->busca_n,s,n+1);aba->busca_n+=n;busca_editar(0,true);
    }else{
        if(!editando||painel_hist||painel_fav){painel_hist=painel_fav=false;foco_endereco();}
        unsigned atual=(unsigned)comprimento(campo),base=selecionar_tudo?0:atual;
        if(n>=sizeof campo-base){mensagem("Endereço longo demais.");return;}
        if(selecionar_tudo){campo[0]=0;cursor=atual=0;selecionar_tudo=false;}
        memmove(campo+cursor+n,campo+cursor,atual-cursor+1);memcpy(campo+cursor,s,n);cursor+=n;
    }
    if(editando)sugestoes_atualizar();
    serial_linha("NAVEGADOR: texto colado sem navegar");area_sujar();
}
static void modo_direto(void){
    aba->direto_preferido=!aba->direto_preferido;
    mensagem(aba->direto_preferido?"HTTP direto selecionado (REDE=3, sem TLS). F5 recarrega.":"Gateway selecionado (REDE=2). F5 recarrega.");
    serial_linha(aba->direto_preferido?"NAVEGADOR: modo HTTP direto selecionado":"NAVEGADOR: modo gateway selecionado");
}
void navegador_tecla(uint16_t t){
    if(t==TECLA_CTRL_SHIFT_R){
        if(aba->direto_ativo){mensagem("Modo leitura requer gateway. Troque o modo com Ctrl+Shift+D.");return;}
        aba->leitura_preferida=!aba->leitura_preferida;
        serial_linha(aba->leitura_preferida?"NAVEGADOR: leitura preferida":"NAVEGADOR: leitura automática");
        if(web_url_externa(url))recarregar();else mensagem(aba->leitura_preferida?"Modo leitura preferido no próximo site.":"Modo leitura automático para páginas grandes.");
        return;
    }
    if(t==TECLA_CTRL_SHIFT_D){modo_direto();return;}
    if(t==TECLA_CTRL_T){nova_aba();return;}
    if(t==TECLA_CTRL_SHIFT_T){reabrir_aba();return;}
    if(t==TECLA_CTRL_W){fechar_aba();return;}
    if(t==TECLA_CTRL_TAB){proxima_aba();return;}
    if(t==TECLA_CTRL_SHIFT_C){copiar_pagina();return;}
    if(t==TECLA_CTRL_C){navegador_copiar();return;}
    if(t==TECLA_CTRL_V||t==TECLA_CTRL_SHIFT_V){navegador_colar();return;}
    if(aba->salvar_aberto){salvar_tecla(t);return;}
    if(aba->form_aberto){form_tecla(t);return;}
    if(t==TECLA_CTRL_MAIS||t==TECLA_CTRL_MENOS||t==TECLA_CTRL_ZERO){zoom_definir(t==TECLA_CTRL_MAIS);return;}
    if(t==TECLA_CTRL_U){fonte_alternar();return;}
    if(t==TECLA_CTRL_S){salvar_abrir();return;}
    if(t==TECLA_CTRL_H){sugestoes_limpar();hist_abrir();return;}
    if(t==TECLA_CTRL_D){fav_ler();fav_adicionar();return;}
    if(t==TECLA_CTRL_L){painel_fav=painel_hist=false;foco_endereco();return;}
    if(t==TECLA_CTRL_K){pesquisa_abrir();return;}
    if(t==TECLA_CTRL_R){recarregar();return;}
    if(t==TECLA_CTRL_F){busca_abrir();return;}
    if(t==TECLA_F7||t==TECLA_CTRL_B){sugestoes_limpar();painel_hist=false;aba->busca_aberta=false;painel_fav=!painel_fav;if(painel_fav){fav_ler();atualizar_campo();}area_sujar();return;}
    if(painel_hist){hist_tecla(t);return;}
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
    if(aba->busca_aberta){busca_tecla(t);return;}
    if(t==TECLA_ESC){if(editando)atualizar_campo();else if(carregando)parar_navegacao();area_sujar();return;}
    if(editando){
        unsigned n=(unsigned)comprimento(campo);
        if(t==10){if(url_sug_sel>=0)sugestao_escolher(true);else navegar_campo();return;}
        if(t==9&&url_sug_sel>=0){sugestao_escolher(false);return;}
        if((t==TECLA_CIMA||t==TECLA_BAIXO)&&url_sug_n){
            if(t==TECLA_BAIXO)url_sug_sel=(url_sug_sel+1)%(int)url_sug_n;
            else url_sug_sel=url_sug_sel<=0?(int)url_sug_n-1:url_sug_sel-1;
            area_sujar();return;
        }
        if(t==TECLA_ESQUERDA){cursor=campo_voltar(cursor);selecionar_tudo=false;}
        else if(t==TECLA_DIREITA){cursor=campo_avancar(cursor,n);selecionar_tudo=false;}
        else if(t==TECLA_HOME){cursor=0;selecionar_tudo=false;}
        else if(t==TECLA_END){cursor=n;selecionar_tudo=false;}
        else if(t==8||t==TECLA_DELETE){
            if(selecionar_tudo){campo[0]=0;cursor=0;selecionar_tudo=false;}
            else if(t==8&&cursor){unsigned ant=campo_voltar(cursor);memmove(campo+ant,campo+cursor,n-cursor+1);cursor=ant;}
            else if(t==TECLA_DELETE&&cursor<n){unsigned prox=campo_avancar(cursor,n);memmove(campo+cursor,campo+prox,n-prox+1);}
        }else if((t>=33&&t<=126)||(t==32&&campo[0]=='?'&&!selecionar_tudo)||(campo_pesquisa()&&!selecionar_tudo&&t>=160&&t<256)){
            if(selecionar_tudo){campo[0]=0;n=cursor=0;selecionar_tudo=false;}
            unsigned k=t>=160?2:1;
            if(n+k<sizeof campo){
                memmove(campo+cursor+k,campo+cursor,n-cursor+1);
                if(k==1)campo[cursor++]=(char)t;
                else{campo[cursor++]=(char)(0xc0|(t>>6));campo[cursor++]=(char)(0x80|(t&63));}
            }
        }
        sugestoes_atualizar();area_sujar();return;
    }
    if(t==TECLA_CTRL_ENTER){link_nova_aba();return;}
    if(t==8)voltar();else if(t==9)selecionar_link();else if(t==10&&link>=0)abrir_link((unsigned)link);
    else if(t==TECLA_CIMA&&rolagem)rolagem--;
    else if(t==TECLA_BAIXO&&rolagem+1<doc.total)rolagem++;
    else if(t==TECLA_PGUP)rolagem=rolagem>visiveis?rolagem-visiveis:0;
    else if(t==TECLA_PGDN&&doc.total){rolagem+=visiveis;if(rolagem>=doc.total)rolagem=doc.total-1;}
    else if(t==TECLA_HOME)rolagem=0;
    else if(t==TECLA_END&&doc.total)rolagem=doc.total>visiveis?doc.total-visiveis:0;
    area_sujar();
}
void navegador_rolar(int passos){
    if(!passos||aba->salvar_aberto||aba->form_aberto)return;
    if(painel_hist){
        int n=(int)aba->hist_sel+passos*3;aba->hist_sel=n<0||!n_hist?0:(unsigned)n>=n_hist?n_hist-1:(unsigned)n;
        hist_ajustar();area_sujar();return;
    }
    if(painel_fav){
        int n=(int)sel_fav+passos*3;sel_fav=n<0||!n_fav?0:(unsigned)n>=n_fav?n_fav-1:(unsigned)n;area_sujar();return;
    }
    if(!doc.total)return;
    int n=(int)rolagem+passos*3;
    rolagem=n<0?0:(unsigned)n>=doc.total?doc.total-1:(unsigned)n;
    serial_texto("NAVEGADOR: rolagem ");serial_numero(rolagem);serial_linha("");area_sujar();
}
static void botao(int x,int y,int l,const char *s,bool ativo){
    retangulo_arredondado(x,y,l,30,6,ativo?tema_variar(RGB(35,66,76)):painel);ui_texto(x+8,y+5,s,ativo?menta:muted,l-12,0);
}
/* Mesma divisão no desenho e no hit-test. O documento, pesquisa e URLs
 * continuam intactos; zoom é propriedade visual de cada aba. */
static bool linha_grande(const web_linha *l){return aba->zoom||(l->estilo==WEB_TITULO&&comprimento(l->texto)<=30);}
static bool linha_mono(const web_linha *l){return l->estilo==WEB_CODIGO||aba->mostra_fonte;}
static int web_avanco(const web_linha *l,uint8_t c){
    return linha_mono(l)?(linha_grande(l)?16:8):ui_avanco(c,linha_grande(l)?1:0);
}
static unsigned largura_linha(const web_linha *l,int largura){
    int n=largura-(clicavel(l)?58:40);return n>0?(unsigned)n:1;
}
static const char *fragmento_web(const web_linha *l,const char *p,unsigned max){
    const char *ini=p,*espaco=0;unsigned n=0;
    while(*p){
        const char *a=p;uint8_t g=ler_grafema(&p);unsigned w=(unsigned)web_avanco(l,g);
        if(a!=ini&&w>max-n){p=a;break;}
        n+=w;
        if(g==' '&&a!=ini)espaco=p;
        if(n>=max)break;
    }
    if(*p&&espaco)return espaco;
    return p;
}
static int altura_linha(const web_linha *l,int largura){
    unsigned n=0,max=largura_linha(l,largura);const char *p=l->texto;
    do{p=fragmento_web(l,p,max);n++;}while(*p);
    return (int)n*(linha_grande(l)?(aba->zoom?42:36):24);
}
static unsigned pixels_ate(const web_linha *l,const char *p,const char *fim){
    unsigned n=0;while(p<fim&&*p)n+=(unsigned)web_avanco(l,ler_grafema(&p));return n;
}

#define WEB_Y 130
#define WEB_ABA_Y 43
#define WEB_ABA_ALT 27
static int largura_aba(int l){int w=(l-58)/(int)WEB_ABAS;if(w>184)w=184;return w;}
static int largura_documento(int l,int a){
    if(l<1400||a<560)return l;
    int w=l-340;return w>1120?1120:w;
}
static bool inicio_fhd(int l,int a){return largura_documento(l,a)<l&&aba->local_valido&&!aba->mostra_fonte&&!strcmp(url,inicio_local);}
static int documento_y(int l,int a){return WEB_Y+(inicio_fhd(l,a)?118:0);}
static void hero_inicio(int x,int y,int w){
    retangulo_arredondado(x+12,y+WEB_Y,w-24,106,12,TEMA_SUPERFICIE2);
    marca_furya(x+27,y+WEB_Y+17,68,claro,menta);
    ui_texto(x+115,y+WEB_Y+12,"Explore a web com Furya.",claro,w-380,1);
    ui_texto(x+115,y+WEB_Y+52,"Seu espaço de leitura, pesquisa e documentos.",muted,w-380,0);
    ui_texto(x+115,y+WEB_Y+76,rede_pronta()?"IPv4 disponível | Teste público mediante ação.":"Modo offline | Explore os arquivos locais.",menta,w-380,0);
    area_hover_registrar(x+w-224,y+WEB_Y+34,200,36);
    bool hover=mouse_web_x>=w-224&&mouse_web_x<w-24&&mouse_web_y>=WEB_Y+34&&mouse_web_y<WEB_Y+70;
    retangulo_arredondado(x+w-224,y+WEB_Y+34,200,36,7,hover?TEMA_DESTAQUE:tema_variar(RGB(35,66,76)));
    ui_texto(x+w-212,y+WEB_Y+41,"Pesquisar  Ctrl+K",menta,176,0);
}
static const char *acoes_web[]={"Pesquisar na web","Favoritos","Histórico desta aba","Salvar página","Copiar endereço","Diagnóstico de rede"};
static const char *teclas_web[]={"Ctrl+K","Ctrl+B","Ctrl+H","Ctrl+S","Ctrl+C","Furya Rede"};
static void painel_web_acao(unsigned i){
    switch(i){
        case 0:pesquisa_abrir();break;
        case 1:sugestoes_limpar();painel_hist=false;aba->busca_aberta=false;painel_fav=true;fav_ler();atualizar_campo();break;
        case 2:hist_abrir();break;
        case 3:salvar_abrir();break;
        case 4:if(*url&&clipboard_gravar(url,comprimento(url))){mensagem("Endereço copiado.");serial_linha("NAVEGADOR: endereço copiado pelo painel");}else mensagem("Nenhum endereço para copiar.");break;
        case 5:navegador_abrir_rede();break;
    }
    serial_texto("NAVEGADOR: ação do painel ");serial_numero(i);serial_linha("");
    area_sujar();
}
static void painel_web_desenhar(int x,int y,int l,int a,int w){
    int px=x+w+12,pw=l-w-24;
    retangulo_arredondado(px,y+WEB_Y,pw,a-WEB_Y-50,10,TEMA_SUPERFICIE);
    ui_texto(px+16,y+WEB_Y+12,"FURYA WEB / CONTROLES",menta,pw-32,0);
    const char *condicao=aba->espera_rede?"Solicitação em fila":conectado?"Transferência ativa":aba->local_valido?"Documento local":aba->direto_ativo?"HTTP direto (sem TLS)":gateway_confirmado?"Gateway público":"Laboratório / aguardando";
    ui_texto(px+16,y+WEB_Y+39,condicao,claro,pw-32,0);
    ui_texto(px+16,y+WEB_Y+63,"Apenas leitura; sem JavaScript.",muted,pw-32,0);
    retangulo(px+16,y+WEB_Y+91,pw-32,1,TEMA_BORDA);
    for(unsigned i=0;i<sizeof acoes_web/sizeof *acoes_web;i++){
        int yy=WEB_Y+105+(int)i*42;
        area_hover_registrar(x+w+20,y+yy,l-w-40,36);
        bool hover=mouse_web_x>=w+20&&mouse_web_x<l-20&&mouse_web_y>=yy&&mouse_web_y<yy+36;
        retangulo_arredondado(px+8,y+yy,pw-16,36,6,hover?TEMA_DESTAQUE:TEMA_SUPERFICIE2);
        ui_texto(px+20,y+yy+8,acoes_web[i],claro,pw-135,0);
        ui_texto(px+pw-105,y+yy+8,teclas_web[i],menta,90,0);
    }
    ui_texto(px+16,y+WEB_Y+370,"Sem rastreamento local persistente de histórico.",muted,pw-32,0);
}
void navegador_desenhar(int x,int y,int l,int a){
    retangulo(x,y,l,a,fundo);retangulo(x,y,l,43,painel);
    if(painel_hist){
        texto_grafico(x+16,y+12,"HISTORICO DESTA ABA",menta);
        botao(x+l-86,y+6,78,"Fechar",true);
        texto_limitado(x+16,y+42,"Somente nesta sessão | Enter abre uma página anterior",muted,(l-32)/8);
        aba->hist_visiveis=a>120?(unsigned)(a-120)/25:1;hist_ajustar();
        if(!n_hist)texto_grafico(x+16,y+80,"Nenhuma página visitada.",muted);
        for(unsigned i=aba->hist_inicio;i<n_hist&&i<aba->hist_inicio+aba->hist_visiveis;i++){
            int yy=y+72+(int)(i-aba->hist_inicio)*25;
            if(i==aba->hist_sel)retangulo_arredondado(x+10,yy,l-20,24,5,TEMA_DESTAQUE);
            texto_grafico(x+16,yy+3,i==pos_hist?"*":">",i==pos_hist?menta:muted);
            texto_limitado(x+36,yy+3,historico[i],claro,(l-50)/8);
        }
        retangulo(x,y+a-46,l,46,painel);texto_limitado(x+14,y+a-43,estado,claro,(l-28)/8);
        texto_limitado(x+14,y+a-22,"Enter: abrir | Del: limpar | Esc: fechar",muted,(l-28)/8);
        return;
    }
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
    botao(x+80,y+6,32,carregando?"X":"R",true);botao(x+116,y+6,60,"Início",true);
    int w=l-238;if(w<80)return;
    retangulo_arredondado(x+182,y+6,w,30,6,tema_variar(RGB(9,17,26)));moldura(x+182,y+6,w,30,editando?menta:contorno);
    unsigned col=(unsigned)((w-14)/8),desloc=0,vis_cursor=0;
    if(editando){
        for(unsigned i=0;i<cursor;i=campo_avancar(i,cursor))vis_cursor++;
        while(vis_cursor>=col&&desloc<cursor){desloc=campo_avancar(desloc,cursor);vis_cursor--;}
    }
    if(editando&&selecionar_tudo)retangulo(x+188,y+11,w-12,20,tema_variar(RGB(35,66,76)));
    texto_limitado(x+189,y+12,campo+desloc,claro,(int)col);
    if(editando&&!selecionar_tudo&&cursor>=desloc)retangulo(x+189+(int)vis_cursor*8,y+28,7,1,menta);
    botao(x+l-50,y+6,42,"Ir",true);
    retangulo(x,y+WEB_ABA_Y,l,WEB_ABA_ALT,painel);
    int xx=x+8,wa=largura_aba(l);
    for(unsigned i=0;i<WEB_ABAS;i++)if(abas[i].usada){
        bool ativa=i==aba_ativa;
        retangulo_arredondado(xx,y+WEB_ABA_Y,wa-4,WEB_ABA_ALT-2,5,ativa?TEMA_DESTAQUE:fundo);
        const char *titulo=abas[i].documento.titulo[0]?abas[i].documento.titulo:abas[i].espera_rede?"Em fila":abas[i].transferindo?"Carregando":abas[i].endereco[0]?abas[i].endereco:"Nova aba";
        ui_texto(xx+8,y+WEB_ABA_Y+2,titulo,ativa?claro:muted,wa-34,0);
        texto_grafico(xx+wa-23,y+WEB_ABA_Y+4,abas[i].espera_rede?"+":abas[i].transferindo?"*":"x",ativa?menta:muted);
        if(ativa)retangulo(xx+5,y+WEB_ABA_Y+WEB_ABA_ALT-2,wa-14,2,menta);
        xx+=wa;
    }
    if(xx+30<=x+l-4){bool disponivel=false;for(unsigned i=0;i<WEB_ABAS;i++)if(!abas[i].usada)disponivel=true;
        retangulo_arredondado(xx,y+WEB_ABA_Y,26,WEB_ABA_ALT-2,5,fundo);texto_grafico(xx+9,y+WEB_ABA_Y+4,"+",disponivel?menta:muted);}
    ui_texto(x+16,y+77,doc.titulo[0]?doc.titulo:"FURYA WEB",menta,l-202,0);
    retangulo_arredondado(x+l-169,y+75,62,24,4,aba->zoom?TEMA_DESTAQUE:painel);
    texto_grafico(x+l-162,y+76,aba->zoom?"A 200%":"A 100%",menta);
    if(aba->mostra_fonte)texto_grafico(x+l-100,y+80,"FONTE",menta);
    else if(aba->fonte_leitura)ui_texto(x+l-100,y+77,"LEITOR",menta,89,0);
    else if(aba->local_valido)texto_grafico(x+l-100,y+80,aba->direto_preferido?"DIRETO*":"LOCAL",menta);
    else if(codigo_http){char b[12];numero_texto(codigo_http,b);texto_grafico(x+l-100,y+80,aba->direto_ativo?"DIR":"HTTP",muted);texto_grafico(x+l-56,y+80,b,claro);}
    texto_limitado(x+16,y+103,aba->local_valido?((!strcmp(url,inicio_local)||!strcmp(url,rede_local))?"Página interna Furya | sem rede":"Documento BRFS | somente leitura | sem rede"):web_url_externa(url)?(aba->direto_ativo?(aba->direto_ok?"HTTP DIRETO | público | sem TLS":"HTTP DIRETO | requer REDE=3 | sem TLS"):gateway_confirmado?(url[4]=='s'?"HTTPS | TLS verificado no host | gateway":"HTTP público | conexão sem TLS | gateway"):"Acesso público requer REDE=2 | gateway"):"Laboratório HTTP | conteúdo estático | sem TLS",muted,(l-32)/8);
    retangulo(x+12,y+122,l-24,1,contorno);
    visiveis=0;
    int dw=largura_documento(l,a),hover_link=-1,dy=documento_y(l,a);
    if(inicio_fhd(l,a))hero_inicio(x,y,dw);
    int yy=y+dy,lim=y+a-50;
    for(unsigned i=rolagem;i<doc.total;i++){
        const web_linha *linha=&doc.linhas[i];int h=altura_linha(linha,dw);if(yy+h>lim)break;visiveis++;
        if(clicavel(linha)&&!editando)area_hover_registrar(x+10,yy,dw-22,h);
        bool hover=clicavel(linha)&&!editando&&mouse_web_x>=10&&mouse_web_x<dw-12&&mouse_web_y>=yy-y&&mouse_web_y<yy+h-y;
        if(hover&&linha->estilo==WEB_LINK)hover_link=(int)i;
        bool destacado=clicavel(linha)&&(link==(int)i||hover);
        bool achado=aba->busca_aberta&&aba->busca_total&&i==aba->busca_linha;
        if(achado){retangulo_arredondado(x+10,yy,dw-20,h-2,5,RGB(74,65,29));retangulo(x+12,yy+2,3,h-6,RGB(250,214,117));}
        else if(destacado)retangulo_arredondado(x+10,yy,dw-20,h-2,5,tema_variar(RGB(30,61,68)));
        else if(inicio_fhd(l,a)&&clicavel(linha))retangulo_arredondado(x+10,yy,dw-20,h-2,5,TEMA_SUPERFICIE2);
        else if(linha->estilo==WEB_CODIGO){retangulo_arredondado(x+10,yy,dw-20,h-1,3,TEMA_SUPERFICIE2);retangulo(x+12,yy+1,3,h-3,TEMA_AZUL);}
        bool grande=linha_grande(linha);int alt=grande?(aba->zoom?42:36):24;
        int texto_x=x+(clicavel(linha)?36:18),texto_y=yy;
        if(clicavel(linha))texto_grafico(x+18,yy+2,linha->estilo==WEB_FORM?"?":">",menta);
        const char *p=linha->texto;unsigned max=largura_linha(linha,dw);
        do{
            const char *fim=fragmento_web(linha,p,max);char parte[WEB_COLUNAS+1];
            unsigned n=(unsigned)(fim-p);memcpy(parte,p,n);parte[n]=0;
            if(achado&&aba->busca_coluna<WEB_COLUNAS){
                const char *ini_ach=linha->texto+aba->busca_coluna,*fim_ach=ini_ach+aba->busca_n;
                const char *ini_vis=ini_ach>p?ini_ach:p,*fim_vis=fim_ach<fim?fim_ach:fim;
                if(ini_vis<fim_vis){
                    int px=texto_x+(int)pixels_ate(linha,p,ini_vis),pw=(int)pixels_ate(linha,ini_vis,fim_vis);
                    if(pw>0)retangulo(px,texto_y+1,pw,alt-4,RGB(113,91,32));
                }
            }
            uint32_t cor=clicavel(linha)?menta:linha->estilo==WEB_TITULO&&!grande?menta:claro;
            if(linha_mono(linha)){if(grande)texto_grande(texto_x,texto_y+1,parte,cor);else texto_grafico(texto_x,texto_y+2,parte,cor);}
            else ui_texto(texto_x,texto_y+1,parte,cor,(int)max,grande?1:0);
            p=fim;texto_y+=alt;
        }while(*p);
        yy+=h;
    }
    if(doc.total>visiveis&&visiveis&&a>dy+50){
        int bh=a-dy-50;unsigned max=doc.total-1;
        int h=(int)(visiveis*(unsigned)bh/doc.total);if(h<12)h=12;
        int pos=(int)(rolagem*(unsigned)(bh-h)/max);
        retangulo(x+dw-9,y+dy,5,bh,TEMA_SUPERFICIE2);
        retangulo(x+dw-9,y+dy+pos,5,h,menta);
    }
    if(aba->foto.tipo!=IMAGEM_NENHUMA){
        unsigned iw=aba->foto.largura,ih=aba->foto.altura;
        int maxw=dw-40,maxh=a-WEB_Y-80;
        if(maxw>0&&maxh>0&&iw&&ih){
            unsigned escala=iw>112||ih>80?3u:4u;unsigned foto_w=iw*escala,dh=ih*escala;
            if(foto_w>(unsigned)maxw){dh=dh*(unsigned)maxw/foto_w;foto_w=(unsigned)maxw;}
            if(dh>(unsigned)maxh){foto_w=foto_w*(unsigned)maxh/dh;dh=(unsigned)maxh;}
            if(foto_w&&dh){
                int px=x+(dw-(int)foto_w)/2,py=y+WEB_Y+5;
                moldura(px-2,py-2,(int)foto_w+4,(int)dh+4,contorno);
                if(aba->foto.bits==8)video_imagem_suave(px,py,(int)foto_w,(int)dh,aba->foto_pixels,iw,ih);
                else if(foto_w==iw*escala&&dh==ih*escala)video_imagem_rgb(px,py,(int)iw,(int)ih,aba->foto_pixels,escala);
                else for(unsigned j=0;j<dh;j++)for(unsigned k=0;k<foto_w;k++)
                    pixel(px+(int)k,py+(int)j,aba->foto_pixels[(j*ih/dh)*iw+(k*iw/foto_w)]);
                char w[12],h[12];numero_texto(iw,w);numero_texto(ih,h);
                texto_grafico(x+18,py+(int)dh+8,"Imagem recebida:",muted);
                texto_grafico(x+154,py+(int)dh+8,w,claro);texto_grafico(x+194,py+(int)dh+8,"x",muted);texto_grafico(x+210,py+(int)dh+8,h,claro);
                if(aba->foto.bits==8)texto_grafico(x+265,py+(int)dh+8,"Suavizada",muted);
            }
        }
    }else if(!doc.total){
        if(carregando){
            int bw=dw-36;if(bw>500)bw=500;
            retangulo_arredondado(x+18,yy+12,bw,116,9,TEMA_SUPERFICIE2);
            ui_texto(x+32,yy+21,aba->espera_rede?"Em fila de navegação":enviado?"Recebendo resposta":"Conectando ao destino",claro,bw-28,0);
            char b[12];numero_texto(n_resposta,b);texto_grafico(x+32,yy+51,"Buffer recebido:",muted);texto_grafico(x+168,yy+51,b,menta);
            texto_grafico(x+252,yy+51,"bytes",muted);
            int pw=bw-28,preenchido=(int)((uint32_t)pw*n_resposta/WEB_CAP);
            retangulo_arredondado(x+32,yy+75,pw,7,3,TEMA_BORDA);
            if(preenchido>0)retangulo_arredondado(x+32,yy+75,preenchido,7,2,menta);
            texto_limitado(x+32,yy+90,"Uso do limite 32 KiB | X ou Esc: cancelar",muted,(bw-28)/8);
        }else texto_grafico(x+18,yy+8,"Nenhum documento carregado.",muted);
    }
    if(dw<l)painel_web_desenhar(x,y,l,a,dw);
    retangulo(x,y+a-46,l,46,painel);
    if(aba->busca_aberta){
        texto_grafico(x+12,y+a-39,"Buscar:",menta);
        int w=l-230;retangulo_arredondado(x+78,y+a-43,w,23,4,fundo);
        moldura(x+78,y+a-43,w,23,menta);texto_limitado(x+83,y+a-39,aba->consulta,claro,(w-10)/8);
        char n[12],tot[12],cont[26];numero_texto(aba->busca_ordem,n);numero_texto(aba->busca_total,tot);
        copiar_texto(cont,n,sizeof cont);unsigned k=(unsigned)comprimento(cont);cont[k++]='/';copiar_texto(cont+k,tot,sizeof cont-k);
        texto_limitado(x+l-148,y+a-39,cont,claro,11);
        retangulo_arredondado(x+l-61,y+a-43,23,23,4,fundo);texto_grafico(x+l-54,y+a-39,"<",menta);
        retangulo_arredondado(x+l-33,y+a-43,23,23,4,fundo);texto_grafico(x+l-26,y+a-39,">",menta);
        texto_limitado(x+14,y+a-19,"Enter/baixo: próxima | cima: anterior | Esc: fechar",muted,(l-28)/8);
    }else if(aba->salvar_aberto){
        texto_grafico(x+12,y+a-40,"/downloads/",menta);
        int w=l-185;retangulo_arredondado(x+107,y+a-44,w,25,4,fundo);moldura(x+107,y+a-44,w,25,menta);
        if(aba->salvar_selecao)retangulo(x+113,y+a-40,w-12,17,TEMA_DESTAQUE);
        texto_limitado(x+113,y+a-39,aba->salvar_nome,claro,(w-12)/8);
        texto_grafico(x+l-65,y+a-40,aba->foto_original_n?".bmp":aba->foto.tipo!=IMAGEM_NENHUMA?".ppm":".txt",menta);
        texto_limitado(x+14,y+a-19,estado,muted,(l-28)/8);
    }else if(aba->form_aberto){
        const web_form *f=&doc.forms[aba->form_id];texto_limitado(x+12,y+a-40,f->nome,menta,11);
        int w=l-140;retangulo_arredondado(x+107,y+a-44,w,25,4,fundo);moldura(x+107,y+a-44,w,25,menta);
        texto_limitado(x+113,y+a-39,aba->form_valor,claro,(w-12)/8);
        texto_limitado(x+14,y+a-19,estado,muted,(l-28)/8);
    }else{
        if(hover_link>=0){
            const char *href=doc.linhas[hover_link].href;char u[WEB_URL_MAX],r[WEB_ROTA_MAX];
            const char *prev=href;
            if(http_esquema(href)||(*href!='#'&&!brfs_esquema(href)&&!aba->local_valido)){
                if(web_url(href,url,u,r))prev=u;else prev="Destino não suportado / bloqueado";
            }else if(brfs_esquema(href)&&!aba->local_valido)prev="Destino BRFS bloqueado";
            texto_grafico(x+14,y+a-43,"Destino:",menta);
            texto_limitado(x+86,y+a-43,prev,claro,(l-100)/8);
        }else texto_limitado(x+14,y+a-43,estado,claro,(l-28)/8);
        texto_limitado(x+14,y+a-22,"Ctrl+K: pesquisa | Ctrl+D: favorito | Ctrl+Shift+T: reabrir | Ctrl+S: salvar",muted,(l-28)/8);
    }
    if(editando&&url_sug_n&&!painel_fav&&!painel_hist&&!aba->busca_aberta&&!aba->form_aberto&&!aba->salvar_aberto){
        int ww=l-238,h=(int)url_sug_n*25+21;
        retangulo_arredondado(x+182,y+38,ww,h,6,TEMA_SUPERFICIE2);moldura(x+182,y+38,ww,h,TEMA_BORDA);
        ui_texto(x+190,y+39,"Histórico e favoritos locais",muted,ww-16,0);
        for(unsigned i=0;i<url_sug_n;i++){
            int yy=y+59+(int)i*25;
            if((int)i==url_sug_sel)retangulo_arredondado(x+186,yy,ww-8,24,4,TEMA_DESTAQUE);
            ui_texto(x+193,yy+2,url_sug[i],(int)i==url_sug_sel?menta:claro,ww-22,0);
        }
    }
}
void navegador_clicar(int x,int y,int l,int a){
    if(editando&&url_sug_n&&x>=182&&x<l-56&&y>=59&&y<59+(int)url_sug_n*25){
        url_sug_sel=(y-59)/25;sugestao_escolher(true);return;
    }

    if(aba->salvar_aberto){if(y<a-46){aba->salvar_aberto=false;mensagem("Exportação cancelada.");}return;}
    if(aba->form_aberto){if(y<a-46){aba->form_aberto=false;aba->form_n=0;aba->form_valor[0]=0;mensagem("Consulta cancelada.");}return;}
    if(painel_hist){
        if(y>=6&&y<36&&x>=l-90)painel_hist=false;
        else if(y>=72&&y<a-46){unsigned i=aba->hist_inicio+(unsigned)(y-72)/25;if(i<n_hist&&i<aba->hist_inicio+aba->hist_visiveis)hist_ir(i);}
        area_sujar();return;
    }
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
    if(aba->busca_aberta&&y>=a-43&&y<a-20){
        if(x>=l-61&&x<l-38)busca_editar(-1,false);
        else if(x>=l-33&&x<l-10)busca_editar(1,false);
        return;
    }
    if(y>=6&&y<36){
        if(x>=8&&x<40)voltar();else if(x>=44&&x<76)avancar();else if(x>=80&&x<112){if(carregando)parar_navegacao();else recarregar();}else if(x>=116&&x<176)navegar(inicio_local,true,false);
        else if(x>=182&&x<l-56)foco_endereco();else if(x>=l-50&&x<l-8)navegar_campo();
        area_sujar();return;
    }
    if(y>=WEB_ABA_Y&&y<WEB_ABA_Y+WEB_ABA_ALT){
        int xx=8,wa=largura_aba(l);
        for(unsigned i=0;i<WEB_ABAS;i++)if(abas[i].usada){
            if(x>=xx&&x<xx+wa-4){selecionar_aba(i);if(x>=xx+wa-27)fechar_aba();return;}xx+=wa;
        }
        if(x>=xx&&x<xx+26)nova_aba();
        return;
    }
    if(y>=75&&y<100&&x>=l-169&&x<l-107){zoom_definir(!aba->zoom);return;}
    if(y>=75&&y<100&&x>=l-105){modo_direto();return;}
    editando=selecionar_tudo=false;
    int dw=largura_documento(l,a),dy=documento_y(l,a);
    if(inicio_fhd(l,a)&&x<dw&&y>=WEB_Y&&y<dy){
        if(x>=dw-224&&x<dw-24&&y>=WEB_Y+34&&y<WEB_Y+70){pesquisa_abrir();serial_linha("NAVEGADOR: pesquisa pelo início");}
        return;
    }
    if(dw<l&&x>=dw&&y>=WEB_Y&&y<a-50){
        if(x>=dw+20&&x<l-20&&y>=WEB_Y+105){
            unsigned i=(unsigned)(y-WEB_Y-105)/42;
            if(i<sizeof acoes_web/sizeof *acoes_web&&(y-WEB_Y-105)%42<36)painel_web_acao(i);
        }
        return;
    }
    if(y>=dy&&y<a-50&&x>=dw-12&&doc.total>visiveis){
        rolagem=(unsigned)(y-dy)*(doc.total-1)/(unsigned)(a-50-dy);area_sujar();return;
    }
    if(y>=dy&&y<a-50){
        int yy=dy;
        for(unsigned i=rolagem;i<doc.total;i++){
            int h=altura_linha(&doc.linhas[i],dw);if(yy+h>a-50)break;
            if(y>=yy&&y<yy+h){if(clicavel(&doc.linhas[i]))abrir_link(i);break;}yy+=h;
        }
    }area_sujar();
}
