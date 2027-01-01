#include "aplicativos.h"
#include "memoria.h"
#include "video.h"
#include "arquitetura.h"
#include "entrada.h"
#include "tarefas.h"
#include "arquivos.h"
#include "programas.h"
#include "nativos.h"
#include "paginacao.h"
#include "brx.h"
#include "brsh.h"
#include "fat.h"
#include "midia_fat.h"
#include "tema.h"
#include "imagem.h"
#include "navegador.h"
#include "clipboard.h"
#define EDITOR_MAX ARQ_BYTES
static char *doc;
static unsigned doc_len,doc_cursor,editor_ancora=UINT32_MAX;
static bool editor_mouse_selecionando;
static int editor_colunas,editor_linhas_ocultas,editor_texto_x,editor_texto_y,editor_lado;
static int editor_view_topo,editor_view_total,editor_view_rows;
static bool editor_view_livre;
static bool editor_painel=true,editor_busca,editor_ir,editor_recuo=true,editor_diag_visivel,editor_auto,editor_troca,troca_campo;
static bool editor_rapido,rapido_comandos,rapido_simbolos,rapido_novo,rapido_projeto,projeto_sujo,projeto_parcial;
static bool editor_terminal,editor_terminal_foco,editor_pares;
static uint32_t editor_debug_pid;
static int editor_terminal_altura;static char rapido_filtro[64];static unsigned rapido_n,rapido_len,rapido_sel,rapido_inicio,rapido_visiveis;
static const entrada_arquivo *rapido_resultados[ARQ_MAX];
static int rapido_x,rapido_y,rapido_l,rapido_a;
#define PROJETO_RESULTADOS 48u
typedef struct{char caminho[CAMINHO_MAX];unsigned pos,linha;} projeto_resultado;
static projeto_resultado projeto_resultados[PROJETO_RESULTADOS];static char projeto_raiz[CAMINHO_MAX];
static char troca_editor[64],troca_status[80];static unsigned troca_len;
static char editor_linha_alvo[10];static unsigned editor_linha_len;
static p_diagnostico editor_diag;
#define AUTO_MAX 6u
static char sugestoes[AUTO_MAX][24];
static bool sugestoes_modulo[AUTO_MAX];
static unsigned sugestoes_n,sugestao_sel,sugestao_prefixo;
static bool editor_e_codigo(void);

#define EDITOR_EDICOES 128u
#define EDITOR_HIST_BYTES 16384u
#define EDITOR_CLIP_BYTES 8192u
#define EDITOR_ABAS 3u
typedef struct {unsigned pos,offset,removidos,inseridos;} editor_edicao;
static editor_edicao edicoes[EDITOR_EDICOES];
static unsigned edicoes_total,edicoes_pos,edicoes_bytes;
static char historico_editor[EDITOR_HIST_BYTES],indentacao_trabalho[EDITOR_CLIP_BYTES];
/* Um buffer de texto e histórico independentes por aba; alocação sob demanda. */
typedef struct {
    char *texto;unsigned len,cursor,ancora,total,pos,bytes;int view_topo;bool view_livre,alterado,diag_visivel;p_diagnostico diag;
    editor_edicao edicoes[EDITOR_EDICOES];char historico[EDITOR_HIST_BYTES];
} editor_buffer;
static editor_buffer buffers[EDITOR_ABAS];
static unsigned aba_ativa;

static char busca_editor[64],abas_editor[EDITOR_ABAS][CAMINHO_MAX],pasta_editor[CAMINHO_MAX]="/";
static unsigned busca_len,busca_pos=UINT32_MAX,busca_tamanho,editor_rolagem,editor_abas;
static const entrada_arquivo *editor_arquivos[ARQ_MAX];
static unsigned editor_n_arquivos,editor_visiveis;
static bool doc_alterado;
static char caminho_doc[CAMINHO_MAX]="/editor.txt";
static const char *estado_editor="Novo documento";
static char expressao[64],resultado[48]="0";
static size_t exp_len;
static uint32_t monitor_pulsos;
#define fundo (TEMA_FUNDO)
#define tinta (TEMA_TEXTO)
#define borda (TEMA_BORDA)
#define azul (TEMA_AZUL)
#define verde (TEMA_ACENTO)
#define muted (TEMA_SUAVE)
void aplicativos_iniciar(void){doc=memoria_alocar(EDITOR_MAX);if(doc)doc[0]=0;}
static void botao(int x,int y,int l,int a,const char *t,uint32_t cor){retangulo_arredondado(x,y,l,a,5,cor==verde?tema_variar(RGB(27,99,82)):cor==azul?tema_variar(RGB(32,80,99)):cor);texto_grafico(x+8,y+(a-ALTURA_FONTE)/2,t,RGB(255,255,255));}
static bool editor_salvar(void){
    if(!doc)return false;
    if(!arquivos_gravar(caminho_doc,doc,doc_len)){estado_editor=arquivos_erro();return false;}
    doc_alterado=false;estado_editor=arquivos_persistentes()?"Documento guardado no disco virtual":"Documento guardado na RAM";
    serial_linha(arquivos_persistentes()?"EDITOR: documento guardado no disco":"EDITOR: documento guardado na RAM");return true;
}
static const char *editor_nome(const char *p){const char *n=p;for(;*p;p++)if(*p=='/')n=p+1;return n;}
static void editor_cache_salvar(void){
    if(!editor_abas||!doc)return;
    editor_buffer *b=&buffers[aba_ativa];b->texto=doc;b->len=doc_len;b->cursor=doc_cursor;b->ancora=editor_ancora;b->view_topo=editor_view_topo;b->view_livre=editor_view_livre;
    b->total=edicoes_total;b->pos=edicoes_pos;b->bytes=edicoes_bytes;b->alterado=doc_alterado;b->diag=editor_diag;b->diag_visivel=editor_diag_visivel;
    memcpy(b->edicoes,edicoes,sizeof edicoes);memcpy(b->historico,historico_editor,edicoes_bytes);
}
static void editor_aba(const char *p){
    if(editor_abas)return;
    copiar_texto(abas_editor[0],p,CAMINHO_MAX);aba_ativa=0;editor_abas=1;editor_cache_salvar();
}
static void editor_cache_ler(unsigned i){
    editor_buffer *b=&buffers[i];const entrada_arquivo *e=arquivos_obter(abas_editor[i]);
    b->len=b->cursor=b->total=b->pos=b->bytes=0;b->view_topo=0;b->view_livre=false;b->ancora=UINT32_MAX;b->alterado=false;b->diag_visivel=false;memset(&b->diag,0,sizeof b->diag);
    if(e&&e->tipo==1&&e->tamanho<EDITOR_MAX){
        memcpy(b->texto,e->dados,e->tamanho);b->len=b->cursor=e->tamanho;
    }
    b->texto[b->len]=0;
}
static void editor_cache_ativar(unsigned i){
    aba_ativa=i;editor_buffer *b=&buffers[i];doc=b->texto;doc_len=b->len;doc_cursor=b->cursor;editor_ancora=b->ancora;editor_mouse_selecionando=false;editor_view_topo=b->view_topo;editor_view_livre=b->view_livre;
    edicoes_total=b->total;edicoes_pos=b->pos;edicoes_bytes=b->bytes;doc_alterado=b->alterado;editor_diag=b->diag;editor_diag_visivel=b->diag_visivel;editor_auto=false;memcpy(edicoes,b->edicoes,sizeof edicoes);memcpy(historico_editor,b->historico,edicoes_bytes);
    copiar_texto(caminho_doc,abas_editor[i],sizeof caminho_doc);
    caminho_resolver(caminho_doc,"..",pasta_editor);editor_rolagem=0;editor_busca=editor_ir=editor_troca=editor_rapido=false;busca_pos=UINT32_MAX;
    estado_editor=doc_alterado?"Documento alterado":arquivos_obter(caminho_doc)?"Documento recuperado":"Novo documento";
    serial_texto("EDITOR: aba ativa ");serial_linha(caminho_doc);
    if(arquivos_obter(caminho_doc))serial_linha("EDITOR: documento recuperado");
}
bool editor_caminho(const char *p){
    if(!doc||arquivos_diretorio(p)||app_extensao(p)||imagem_extensao(p))return false;
    char pai[CAMINHO_MAX];if(!caminho_resolver(p,"..",pai)||!arquivos_diretorio(pai))return false;
    const entrada_arquivo *e=arquivos_obter(p);
    if(e&&e->tamanho>=EDITOR_MAX){estado_editor="Arquivo grande demais";return false;}
    editor_cache_salvar();
    for(unsigned i=0;i<editor_abas;i++)if(!strcmp(abas_editor[i],p)){
        if(i!=aba_ativa)editor_cache_ativar(i);
        return true;
    }
    unsigned i=editor_abas;
    if(!editor_abas){buffers[0].texto=doc;editor_abas=1;}
    else if(editor_abas<EDITOR_ABAS){
        buffers[i].texto=memoria_alocar(EDITOR_MAX);
        if(!buffers[i].texto){estado_editor="Memória insuficiente; feche uma aba";return false;}
        editor_abas++;
    }else{
        i=EDITOR_ABAS;
        for(unsigned j=0;j<editor_abas;j++)if(j!=aba_ativa&&!buffers[j].alterado){i=j;break;}
        if(i==EDITOR_ABAS&&!doc_alterado)i=aba_ativa;
        if(i==EDITOR_ABAS){estado_editor="Todas as abas alteradas; salve ou feche uma aba";serial_linha("EDITOR: abas alteradas protegidas");return false;}
    }
    copiar_texto(abas_editor[i],p,CAMINHO_MAX);editor_cache_ler(i);editor_cache_ativar(i);return true;
}
bool editor_arquivo_em_uso(const char *caminho){
    for(unsigned i=0;i<editor_abas;i++)if(arquivos_subarvore(caminho,abas_editor[i]))return true;
    return !editor_abas&&doc&&arquivos_subarvore(caminho,caminho_doc);
}
bool editor_pode_mover(const char *origem,const char *destino){
    editor_cache_salvar();
    for(unsigned i=0;i<editor_abas;i++){
        const char *p=abas_editor[i];
        if(buffers[i].alterado&&arquivos_subarvore(destino,p))return false;
        if(origem&&arquivos_subarvore(origem,p)&&comprimento(destino)+comprimento(p+comprimento(origem))>=CAMINHO_MAX)return false;
    }
    return true;
}
void editor_atualizar_mudanca(const char *origem,const char *destino){
    editor_cache_salvar();
    bool ativo=false;
    for(unsigned i=0;i<editor_abas;i++){
        char *p=abas_editor[i];
        if(origem&&arquivos_subarvore(origem,p)){
            char novo[CAMINHO_MAX];copiar_texto(novo,destino,sizeof novo);size_t n=comprimento(novo);
            copiar_texto(novo+n,p+comprimento(origem),sizeof novo-n);copiar_texto(p,novo,CAMINHO_MAX);
            if(i==aba_ativa)ativo=true;
        }else if(!buffers[i].alterado&&!strcmp(destino,p)){
            editor_cache_ler(i);if(i==aba_ativa)ativo=true;
        }
    }
    if(ativo)editor_cache_ativar(aba_ativa);
}
static void editor_abrir(void){
    if(doc_alterado){estado_editor="Guarde as alterações com F5 antes de reabrir";return;}
    editor_aba(caminho_doc);editor_cache_salvar();editor_cache_ler(aba_ativa);editor_cache_ativar(aba_ativa);
}
static void editor_proxima(void){
    if(editor_abas>1){editor_cache_salvar();editor_cache_ativar((aba_ativa+1)%editor_abas);}
}
static void editor_fechar_aba(void){
    editor_aba(caminho_doc);editor_cache_salvar();
    if(doc_alterado){estado_editor="Salve as alterações antes de fechar";serial_linha("EDITOR: aba alterada protegida");return;}
    if(editor_abas==1){estado_editor="Última aba aberta; abra outro documento";return;}
    memoria_liberar(doc);
    for(unsigned i=aba_ativa;i+1<editor_abas;i++){buffers[i]=buffers[i+1];copiar_texto(abas_editor[i],abas_editor[i+1],CAMINHO_MAX);}
    editor_abas--;memset(&buffers[editor_abas],0,sizeof buffers[0]);abas_editor[editor_abas][0]=0;
    editor_cache_ativar(aba_ativa>=editor_abas?editor_abas-1:aba_ativa);serial_linha("EDITOR: aba fechada");
}
static void editor_apontar_erro(void){
    if(editor_diag.verificado&&editor_diag.erro){
        bool local=!editor_diag.arquivo[0]||!strcmp(editor_diag.arquivo,caminho_doc);
        if(local){doc_cursor=editor_diag.pos>doc_len?doc_len:editor_diag.pos;editor_ancora=UINT32_MAX;}
        editor_diag_visivel=true;estado_editor=local?"Erro de compilação; consulte PROBLEMAS":"Erro em módulo; consulte PROBLEMAS";
    }
}
static void editor_verificar(void){
    if(!editor_e_codigo()){estado_editor="Verificação disponível para arquivos .lp";return;}
    editor_auto=false;editor_diag_visivel=true;
    programa_verificar_arquivo(caminho_doc,doc,&editor_diag);
    if(editor_diag.erro){editor_apontar_erro();serial_texto("EDITOR: diagnostico P: ");serial_linha(editor_diag.mensagem);}
    else{estado_editor="Verificação concluída, sem erros";serial_linha("EDITOR: verificacao P sem erros");}
}
static void editor_executar_modo(bool depurar){
    if(!editor_salvar())return;
    editor_auto=false;ambiente_processo ambiente;brsh_ambiente_exportar(&ambiente);
    if(editor_terminal&&editor_terminal_altura)editor_terminal_foco=true;else area_abrir(APP_TERMINAL);if(programa_iniciar_detalhado_ambiente(caminho_doc,doc,&editor_diag,&ambiente)&&depurar)programa_debug_pausar(programa_ultimo_pid());editor_apontar_erro();
}
static void editor_executar(void){editor_executar_modo(false);}
static const info_programa *editor_debug_info(void){
    if(!editor_debug_pid)return 0;
    for(unsigned i=0;i<PROG_MAX;i++){
        const info_programa *p=programa_info(i);
        if(p&&p->pid==editor_debug_pid&&p->estado==PROG_EXECUTANDO)return p;
    }return 0;
}
static void editor_depurar_integrado(void){
    if(editor_debug_info()){estado_editor="Encerre ou retome a sessão de depuração atual.";return;}
    if(!editor_e_codigo()||!editor_salvar())return;
    editor_terminal=editor_terminal_foco=true;editor_auto=editor_rapido=editor_busca=editor_ir=editor_troca=false;
    ambiente_processo ambiente;brsh_ambiente_exportar(&ambiente);
    if(programa_iniciar_detalhado_ambiente(caminho_doc,doc,&editor_diag,&ambiente)){
        uint32_t pid=programa_ultimo_pid();
        if(programa_debug_pausar(pid)){
            editor_debug_pid=pid;serial_texto("EDITOR: depuração integrada PID ");serial_numero(pid);serial_linha("");
        }
    }editor_apontar_erro();area_sujar();
}
static void editor_debug_acao(unsigned acao){
    const info_programa *p=editor_debug_info();if(!p)return;
    bool ok=false;const char *titulo="";
    if(acao==0){titulo="passo";ok=programa_debug_passo(p->pid,false);}
    else if(acao==1){titulo="linha";ok=programa_debug_passo(p->pid,true);}
    else if(acao==2){titulo=p->depuracao_pausada?"retomar":"pausar";ok=p->depuracao_pausada?programa_debug_continuar(p->pid):programa_debug_pausar(p->pid);}
    else if(acao==3){titulo="variáveis";ok=programa_debug_variaveis(p->pid,0);}
    else if(acao==4){titulo="parar";ok=programa_parar(p->pid);}
    if(ok){serial_texto("EDITOR DEP: ");serial_linha(titulo);}
    else brsh_linha("DEP: ação indisponível neste estado.");
    area_sujar();
}

static bool editor_e_codigo(void){size_t n=comprimento(caminho_doc);return n>3&&iguais_sem_caixa(caminho_doc+n-3,".lp");}
static bool letra_codigo(char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_';}
static bool digito_codigo(char c){return c>='0'&&c<='9';}
static uint32_t cor_token(unsigned i,unsigned *fim){
    const uint32_t palavra=TEMA_ACENTO,literal=RGB(238,183,115),numero=RGB(185,166,242);
    *fim=i+1;
    if(doc[i]=='#'||(doc[i]=='/'&&i+1<doc_len&&doc[i+1]=='/')){
        while(*fim<doc_len&&doc[*fim]!='\n')(*fim)++;
        return TEMA_SUAVE;
    }
    if(doc[i]=='/'&&i+1<doc_len&&doc[i+1]=='*'){
        *fim=i+2;while(*fim<doc_len){if(doc[*fim]=='*'&&*fim+1<doc_len&&doc[*fim+1]=='/'){*fim+=2;break;}(*fim)++;}return TEMA_SUAVE;
    }
    if(doc[i]=='"'){
        while(*fim<doc_len&&doc[*fim]!='\n'){
            char ch=doc[(*fim)++];if(ch=='\\'&&*fim<doc_len)(*fim)++;else if(ch=='"')break;
        }return literal;
    }
    if(digito_codigo(doc[i])){while(*fim<doc_len&&digito_codigo(doc[*fim]))(*fim)++;if(*fim+1<doc_len&&doc[*fim]=='.'&&digito_codigo(doc[*fim+1])){(*fim)++;while(*fim<doc_len&&digito_codigo(doc[*fim]))(*fim)++;}return numero;}
    if(letra_codigo(doc[i])){
        while(*fim<doc_len&&(letra_codigo(doc[*fim])||digito_codigo(doc[*fim]))) (*fim)++;
        unsigned n=*fim-i;if(n>=24)return tinta;
        char nome[24];memcpy(nome,doc+i,n);nome[n]=0;
        const char *keywords[]={"inicio","funcao","inteiro","texto","exibir","ler","retorne","enquanto","se","senao","pare","continue","verdadeiro","falso","cadeia","logico","constante","para","de","ate","sempre","escolha","caso","padrao","retorno","e","ou","nao","E","OU","NAO","real","vazio","registro","usar","efeitos","blood","test","prover","afirmar","mover","emprestar","modelo","estado","transicao","quando","invariante","verificar"};
        for(unsigned k=0;k<sizeof keywords/sizeof keywords[0];k++)if(!strcmp(nome,keywords[k]))return palavra;
    }return tinta;
}
static unsigned inicio_linha(unsigned i){while(i&&doc[i-1]!='\n')i--;return i;}
static unsigned fim_linha(unsigned i){while(i<doc_len&&doc[i]!='\n')i++;return i;}
static void mover_linha(bool baixo){
    unsigned inicio=inicio_linha(doc_cursor),col=doc_cursor-inicio;
    if(baixo){unsigned fim=fim_linha(inicio);if(fim==doc_len)return;inicio=fim+1;}
    else{if(!inicio)return;inicio=inicio_linha(inicio-1);}
    unsigned fim=fim_linha(inicio);doc_cursor=col>fim-inicio?fim:inicio+col;
}
static void editor_editar_estado(void){
    const entrada_arquivo *e=arquivos_obter(caminho_doc);
    doc_alterado=e?e->tipo!=1||e->tamanho!=doc_len:doc_len!=0;
    if(e&&!doc_alterado)for(unsigned i=0;i<doc_len;i++)if(e->dados[i]!=doc[i]){doc_alterado=true;break;}
    estado_editor=doc_alterado?"Documento alterado":"Documento sem alterações";
    busca_pos=UINT32_MAX;editor_diag.verificado=false;
}
static bool editor_selecao(unsigned *ini,unsigned *fim){
    if(editor_ancora==UINT32_MAX||editor_ancora==doc_cursor||editor_ancora>doc_len)return false;
    *ini=editor_ancora<doc_cursor?editor_ancora:doc_cursor;
    *fim=editor_ancora<doc_cursor?doc_cursor:editor_ancora;
    return true;
}
static bool editor_tamanho_valido(unsigned pos,unsigned retirar,unsigned inserir){
    return pos<=doc_len&&retirar<=doc_len-pos&&inserir<=EDITOR_MAX-1&&
           doc_len-retirar<=EDITOR_MAX-1-inserir&&doc_len-retirar+inserir<=arquivos_limite_bytes();
}
static bool editor_substituir_bruto(unsigned pos,unsigned retirar,const char *texto,unsigned n){
    if(!editor_tamanho_valido(pos,retirar,n)||(!texto&&n))return false;
    memmove(doc+pos+n,doc+pos+retirar,doc_len-pos-retirar+1);
    if(n)memcpy(doc+pos,texto,n);
    doc_len=doc_len-retirar+n;doc_cursor=pos+n;editor_ancora=UINT32_MAX;return true;
}
/* Cada operação (inclusive colagem/corte) ocupa uma única entrada no
 * histórico. Ao encher, remove apenas operações completas e mais antigas. */
static bool editor_substituir(unsigned pos,unsigned retirar,const char *texto,unsigned n){
    if(!editor_tamanho_valido(pos,retirar,n)||(!texto&&n)){estado_editor="Limite do volume atingido; consulte VOLUME";return false;}
    if(!retirar&&!n)return true;
    if(retirar>EDITOR_HIST_BYTES||n>EDITOR_HIST_BYTES-retirar){estado_editor="Seleção grande demais para desfazer; reduza o trecho";return false;}
    unsigned total=retirar+n;
    edicoes_total=edicoes_pos;
    edicoes_bytes=edicoes_total?edicoes[edicoes_total-1].offset+edicoes[edicoes_total-1].removidos+edicoes[edicoes_total-1].inseridos:0;
    while(edicoes_total&&(edicoes_total==EDITOR_EDICOES||edicoes_bytes+total>EDITOR_HIST_BYTES)){
        unsigned primeiro=edicoes[0].removidos+edicoes[0].inseridos;
        memmove(historico_editor,historico_editor+primeiro,edicoes_bytes-primeiro);
        memmove(edicoes,edicoes+1,(edicoes_total-1)*sizeof *edicoes);
        edicoes_total--;edicoes_pos--;edicoes_bytes-=primeiro;
        for(unsigned i=0;i<edicoes_total;i++)edicoes[i].offset-=primeiro;
    }
    unsigned off=edicoes_bytes;
    if(retirar)memcpy(historico_editor+off,doc+pos,retirar);
    if(n)memcpy(historico_editor+off+retirar,texto,n);
    if(!editor_substituir_bruto(pos,retirar,historico_editor+off+retirar,n))return false;
    edicoes[edicoes_total++]=(editor_edicao){pos,off,retirar,n};edicoes_pos=edicoes_total;edicoes_bytes+=total;
    editor_editar_estado();return true;
}
static void inserir_trecho(const char *s,unsigned n){
    unsigned ini=doc_cursor,fim=doc_cursor;(void)editor_selecao(&ini,&fim);
    editor_substituir(ini,fim-ini,s,n);
}
static void inserir_editor(char ch){inserir_trecho(&ch,1);}
static void remover_editor(unsigned pos){
    unsigned ini,fim;
    if(editor_selecao(&ini,&fim)){editor_substituir(ini,fim-ini,0,0);return;}
    if(pos<doc_len)editor_substituir(pos,1,0,0);
}
static void editor_desfazer(bool refazer){
    if((!refazer&&!edicoes_pos)||(refazer&&edicoes_pos>=edicoes_total))return;
    editor_edicao e=edicoes[refazer?edicoes_pos:edicoes_pos-1];
    unsigned retirar=refazer?e.removidos:e.inseridos,n=refazer?e.inseridos:e.removidos;
    const char *s=historico_editor+e.offset+(refazer?e.removidos:0);
    if(!editor_substituir_bruto(e.pos,retirar,s,n))return;
    if(refazer)edicoes_pos++;else edicoes_pos--;
    editor_editar_estado();serial_linha(refazer?"EDITOR: refazer":"EDITOR: desfazer");
}
static void editor_copiar(bool cortar){
    unsigned ini,fim;
    if(!editor_selecao(&ini,&fim)){estado_editor="Selecione texto antes de copiar ou cortar";return;}
    if(fim-ini>EDITOR_CLIP_BYTES){estado_editor="Seleção excede 8 KiB da área de transferência";return;}
    if(cortar&&!editor_tamanho_valido(ini,fim-ini,0))return;
    if(!clipboard_gravar(doc+ini,fim-ini)){estado_editor="Texto inválido para área de transferência";return;}
    if(cortar){if(!editor_substituir(ini,fim-ini,0,0))return;estado_editor="Trecho cortado";serial_linha("EDITOR: corte");}
    else{estado_editor="Trecho copiado";serial_linha("EDITOR: copia");}
}
static void editor_colar(void){
    unsigned clipboard_len;const char *clipboard_editor=clipboard_ler(&clipboard_len);
    if(!clipboard_len){estado_editor="Área de transferência vazia";return;}
    unsigned ini=doc_cursor,fim=doc_cursor;(void)editor_selecao(&ini,&fim);
    if(editor_substituir(ini,fim-ini,clipboard_editor,clipboard_len)){
        estado_editor="Trecho colado";serial_linha("EDITOR: colagem");
    }
}
static void editor_movimento(uint16_t t,bool selecionando){
    unsigned ini,fim;
    if(selecionando&&editor_ancora==UINT32_MAX)editor_ancora=doc_cursor;
    if(!selecionando){
        if(editor_selecao(&ini,&fim)&&(t==TECLA_ESQUERDA||t==TECLA_DIREITA)){
            doc_cursor=t==TECLA_ESQUERDA?ini:fim;editor_ancora=UINT32_MAX;return;
        }
        editor_ancora=UINT32_MAX;
    }
    if(t==TECLA_ESQUERDA&&doc_cursor)doc_cursor--;
    else if(t==TECLA_DIREITA&&doc_cursor<doc_len)doc_cursor++;
    else if(t==TECLA_HOME)doc_cursor=inicio_linha(doc_cursor);
    else if(t==TECLA_END)doc_cursor=fim_linha(doc_cursor);
    else if(t==TECLA_CIMA)mover_linha(false);
    else if(t==TECLA_BAIXO)mover_linha(true);
}
static void editor_nova_linha(void){
    if(!editor_e_codigo()||!editor_recuo){inserir_editor('\n');return;}
    unsigned ini=doc_cursor,fim=doc_cursor;(void)editor_selecao(&ini,&fim);
    unsigned base=inicio_linha(ini),espacos=0;
    while(base+espacos<ini&&doc[base+espacos]==' '&&espacos<124)espacos++;
    unsigned antes=ini;while(antes>base&&(doc[antes-1]==' '||doc[antes-1]=='\t'))antes--;
    bool abre=antes>base&&doc[antes-1]=='{';
    unsigned recuo=espacos+(abre?4u:0u);
    char bloco[260];unsigned n=0;bloco[n++]='\n';
    for(unsigned i=0;i<recuo;i++)bloco[n++]=' ';
    unsigned cursor_novo=ini+n;
    if(abre&&fim<doc_len&&doc[fim]=='}'){
        bloco[n++]='\n';for(unsigned i=0;i<espacos;i++)bloco[n++]=' ';
    }
    if(editor_substituir(ini,fim-ini,bloco,n))doc_cursor=cursor_novo;
}
static char editor_par_fechamento(char ch){return ch=='('?')':ch=='['?']':ch=='{'?'}':ch=='"'?'"':0;}
/* Estado léxico em um ponto do fonte, sem tratar texto/comentários como código. */
static unsigned editor_contexto_lexico(unsigned pos){
    bool cadeia=false,linha=false,bloco=false;
    for(unsigned i=0;i<pos;i++){
        char c=doc[i],prox=i+1<pos?doc[i+1]:0;
        if(linha){if(c=='\n')linha=false;continue;}
        if(bloco){if(c=='*'&&prox=='/'){bloco=false;i++;}continue;}
        if(cadeia){if(c=='\\'&&prox){i++;continue;}if(c=='"')cadeia=false;continue;}
        if(c=='"')cadeia=true;
        else if(c=='#'||(c=='/'&&prox=='/')){linha=true;if(c=='/')i++;}
        else if(c=='/'&&prox=='*'){bloco=true;i++;}
    }
    return cadeia?1u:linha?2u:bloco?3u:0u;
}
static bool editor_contexto_codigo(unsigned pos){return editor_contexto_lexico(pos)==0;}
static bool editor_digitar_par(char ch){
    if(!editor_pares||!editor_e_codigo())return false;
    unsigned ini=doc_cursor,fim=doc_cursor;bool sel=editor_selecao(&ini,&fim);
    char fecha=editor_par_fechamento(ch);
    if(!sel&&doc_cursor<doc_len&&doc[doc_cursor]==ch&&(ch==')'||ch==']'||ch=='}'||ch=='"')){
        unsigned ctx=editor_contexto_lexico(doc_cursor),escapes=0,p=doc_cursor;
        while(p&&doc[p-1]=='\\'){escapes++;p--;}
        if((ch=='"'&&ctx==1&&!(escapes&1u))||(ch!='"'&&ctx==0)){doc_cursor++;editor_ancora=UINT32_MAX;return true;}
    }
    if(!fecha||!editor_contexto_codigo(ini))return false;
    if(sel){
        unsigned n=fim-ini;if(n+2>sizeof indentacao_trabalho){estado_editor="Seleção grande demais para emparelhar";return true;}
        indentacao_trabalho[0]=ch;memcpy(indentacao_trabalho+1,doc+ini,n);indentacao_trabalho[n+1]=fecha;
        if(editor_substituir(ini,n,indentacao_trabalho,n+2)){editor_ancora=ini+1;doc_cursor=ini+n+1;}
        return true;
    }
    char prox=doc_cursor<doc_len?doc[doc_cursor]:0;
    if(prox&&prox!=' '&&prox!='\n'&&prox!='\t'&&prox!=';'&&prox!=','&&prox!=')'&&prox!=']'&&prox!='}')return false;
    char par[2]={ch,fecha};if(editor_substituir(doc_cursor,0,par,2))doc_cursor--;
    return true;
}
static void editor_apagar_antes(void){
    unsigned a,z;
    if(editor_pares&&editor_e_codigo()&&!editor_selecao(&a,&z)&&doc_cursor&&doc_cursor<doc_len&&
       editor_par_fechamento(doc[doc_cursor-1])==doc[doc_cursor]&&editor_contexto_codigo(doc_cursor-1)){
        editor_substituir(doc_cursor-1,2,0,0);return;
    }
    remover_editor(doc_cursor?doc_cursor-1:doc_len);
}
static void editor_digitar(char ch){
    if(ch=='\n'){editor_nova_linha();return;}
    if(editor_digitar_par(ch))return;
    if(ch=='}'&&editor_e_codigo()&&editor_recuo){
        unsigned a,z;
        if(!editor_selecao(&a,&z)){
            unsigned base=inicio_linha(doc_cursor),n=doc_cursor-base,i=0;
            while(i<n&&doc[base+i]==' ')i++;
            if(i==n&&n>=4){(void)editor_substituir(doc_cursor-4,4,&ch,1);return;}
        }
    }
    inserir_editor(ch);
}
static void editor_indentar(bool reduzir){
    unsigned ini,fim;
    if(!editor_selecao(&ini,&fim)){
        unsigned linha=inicio_linha(doc_cursor);
        if(reduzir){
            unsigned n=0;while(n<4&&linha+n<doc_len&&doc[linha+n]==' ')n++;
            if(n){unsigned cursor_antigo=doc_cursor;if(editor_substituir(linha,n,0,0))doc_cursor=cursor_antigo>=linha+n?cursor_antigo-n:linha;}
        }else{
            unsigned n=4-(doc_cursor-linha)%4;inserir_trecho("    ",n);
        }
        return;
    }
    ini=inicio_linha(ini);
    if(fim!=inicio_linha(fim))fim=fim_linha(fim);
    unsigned p=ini,n=0;
    while(p<fim){
        if(reduzir){unsigned n0=0;while(n0<4&&p<fim&&doc[p]==' '){p++;n0++;}}
        else{
            if(n+4>sizeof indentacao_trabalho){estado_editor="Seleção muito grande para recuar";return;}
            memcpy(indentacao_trabalho+n,"    ",4);n+=4;
        }
        while(p<fim){
            if(n==sizeof indentacao_trabalho){estado_editor="Seleção muito grande para recuar";return;}
            char ch=doc[p++];indentacao_trabalho[n++]=ch;if(ch=='\n')break;
        }
    }
    if(editor_substituir(ini,fim-ini,indentacao_trabalho,n)){
        editor_ancora=ini;doc_cursor=ini+n;estado_editor=reduzir?"Recuo reduzido":"Recuo aumentado";
        serial_linha(reduzir?"EDITOR: recuo reduzido":"EDITOR: recuo aumentado");
    }
}
/* Recuo estrutural conservador: só espaços no começo de linha de código.
 * Comentários multilinha e cadeias multilinha mantêm seu texto original. */
/* Alterna // nas linhas P selecionadas ou na linha atual; a edição é atômica. */
static void editor_comentar(void){
    if(!editor_e_codigo()){estado_editor="Comentar linhas: abra um arquivo P (.lp)";return;}
    unsigned ini=doc_cursor,fim=doc_cursor,antigo=doc_cursor;
    bool selecionado=editor_selecao(&ini,&fim);ini=inicio_linha(ini);
    if(!selecionado||fim!=inicio_linha(fim))fim=fim_linha(fim);
    bool todos=true,alguma=false;
    for(unsigned p=ini;p<fim;){
        unsigned e=p;while(e<fim&&doc[e]!='\n')e++;
        unsigned q=p;while(q<e&&(doc[q]==' '||doc[q]=='\t'))q++;
        if(q<e){alguma=true;if(q+1>=e||doc[q]!='/'||doc[q+1]!='/')todos=false;}
        p=e<fim?e+1:e;
    }
    if(!alguma){estado_editor="Nenhuma linha de código para comentar";return;}
    unsigned n=0,cursor=ini;
    for(unsigned p=ini;p<fim;){
        unsigned e=p;while(e<fim&&doc[e]!='\n')e++;
        unsigned q=p;while(q<e&&(doc[q]==' '||doc[q]=='\t'))q++;
        unsigned remove=(todos&&q<e)?2u:0u;
        if(remove&&q+remove<e&&doc[q+remove]==' ')remove++;
        unsigned ins=(!todos&&q<e)?3u:0u,linha_fim=e<fim?e+1:e;
        unsigned total=linha_fim-p-remove+ins;
        if(total>sizeof indentacao_trabalho-n){estado_editor="Seleção grande demais para comentar";return;}
        if(!selecionado&&antigo>=p&&antigo<=e){
            unsigned off=antigo-p;
            if(antigo>=q){if(remove)off=antigo<q+remove?q-p:off-remove;else off+=ins;}
            cursor=ini+n+off;
        }
        memcpy(indentacao_trabalho+n,doc+p,q-p);n+=q-p;
        if(ins){memcpy(indentacao_trabalho+n,"// ",ins);n+=ins;}
        memcpy(indentacao_trabalho+n,doc+q+remove,linha_fim-q-remove);
        n+=linha_fim-q-remove;p=linha_fim;
    }
    if(editor_substituir(ini,fim-ini,indentacao_trabalho,n)){
        if(selecionado){editor_ancora=ini;doc_cursor=ini+n;}
        else doc_cursor=cursor<=doc_len?cursor:doc_len;
        estado_editor=todos?"Comentários de linha removidos":"Linhas comentadas";
        serial_linha(todos?"EDITOR: comentarios removidos":"EDITOR: linhas comentadas");
    }
}
static void editor_formatar_recuo(void){
    if(!editor_e_codigo()){estado_editor="Formatação de recuo disponível em fonte .lp.";return;}
    if(doc_len>sizeof indentacao_trabalho){estado_editor="Formatação limitada a 8 KiB por documento.";return;}
    unsigned n=0,depth=0,pos=0,cursor_novo=0;bool cadeia=false,bloco=false;
    while(pos<doc_len){
        unsigned ini=pos,fim=pos;while(fim<doc_len&&doc[fim]!='\n')fim++;
        unsigned primeiro=ini,indent=0,inicio_saida=n;
        if(!cadeia&&!bloco){
            while(primeiro<fim&&(doc[primeiro]==' '||doc[primeiro]=='\t'))primeiro++;
            unsigned efetivo=depth,j=primeiro;
            while(j<fim&&doc[j]=='}'){if(efetivo)efetivo--;j++;while(j<fim&&(doc[j]==' '||doc[j]=='\t'))j++;}
            if(primeiro<fim&&doc[primeiro]!='\r')indent=efetivo*4;
        }
        unsigned copia=fim-primeiro+(fim<doc_len?1u:0u);
        if(indent>sizeof indentacao_trabalho-n||copia>sizeof indentacao_trabalho-n-indent){estado_editor="Resultado de formatação excede 8 KiB.";return;}
        for(unsigned j=0;j<indent;j++)indentacao_trabalho[n++]=' ';
        memcpy(indentacao_trabalho+n,doc+primeiro,copia);n+=copia;
        if(doc_cursor>=ini&&doc_cursor<=fim){
            if(doc_cursor<primeiro){unsigned k=doc_cursor-ini;cursor_novo=inicio_saida+(k<indent?k:indent);}
            else cursor_novo=inicio_saida+indent+doc_cursor-primeiro;
        }
        bool comentario=false;
        for(unsigned j=ini;j<fim;j++){
            char c=doc[j],prox=j+1<fim?doc[j+1]:0;
            if(comentario)break;
            if(bloco){if(c=='*'&&prox=='/'){bloco=false;j++;}continue;}
            if(cadeia){if(c=='\\'&&prox){j++;continue;}if(c=='"')cadeia=false;continue;}
            if(c=='"')cadeia=true;
            else if(c=='#'||(c=='/'&&prox=='/'))comentario=true;
            else if(c=='/'&&prox=='*'){bloco=true;j++;}
            else if(c=='{')depth++;
            else if(c=='}'&&depth)depth--;
        }
        pos=fim+(fim<doc_len?1u:0u);
    }
    if(doc_cursor==doc_len)cursor_novo=n;
    bool igual=n==doc_len;
    for(unsigned i=0;igual&&i<n;i++)if(indentacao_trabalho[i]!=doc[i])igual=false;
    if(igual){estado_editor="Recuo já está padronizado.";serial_linha("EDITOR: recuo já padronizado");return;}
    if(editor_substituir(0,doc_len,indentacao_trabalho,n)){
        doc_cursor=cursor_novo<=n?cursor_novo:n;estado_editor="Recuo formatado em uma única edição.";
        serial_linha("EDITOR: recuo formatado");
    }
}
static void editor_ir_abrir(void){
    editor_ir=!editor_ir;editor_busca=editor_auto=editor_troca=false;
    if(editor_ir){editor_linha_len=0;editor_linha_alvo[0]=0;estado_editor="Digite número da linha; Enter vai, Esc fecha";}
}
static void editor_ir_tecla(uint16_t t){
    if(t==TECLA_ESC){editor_ir=false;return;}
    if(t==8&&editor_linha_len){editor_linha_alvo[--editor_linha_len]=0;return;}
    if(t>='0'&&t<='9'&&editor_linha_len+1<sizeof editor_linha_alvo){
        editor_linha_alvo[editor_linha_len++]=(char)t;editor_linha_alvo[editor_linha_len]=0;return;
    }
    if(t!=10)return;
    unsigned alvo=0;
    for(unsigned i=0;i<editor_linha_len;i++){
        alvo=alvo*10u+(unsigned)(editor_linha_alvo[i]-'0');
        if(alvo>EDITOR_MAX){estado_editor="Linha fora do documento";return;}
    }
    if(!alvo){estado_editor="A primeira linha é 1";return;}
    unsigned p=0,linha=1;
    while(p<doc_len&&linha<alvo)if(doc[p++]=='\n')linha++;
    if(linha!=alvo){estado_editor="Linha fora do documento";return;}
    doc_cursor=p;editor_ancora=UINT32_MAX;editor_ir=false;estado_editor="Linha localizada";
    serial_texto("EDITOR: linha ");serial_numero(alvo);serial_linha("");
}
static bool identificador_editor(char c){return letra_codigo(c)||digito_codigo(c);}
static void sugestao_adicionar(const char *s,unsigned n,const char *prefixo,unsigned tam){
    if(sugestoes_n>=AUTO_MAX||n<=tam||n>=sizeof sugestoes[0])return;
    for(unsigned i=0;i<tam;i++)if(s[i]!=prefixo[i])return;
    for(unsigned i=0;i<sugestoes_n;i++)if(comprimento(sugestoes[i])==n){unsigned j=0;while(j<n&&sugestoes[i][j]==s[j])j++;if(j==n)return;}
    memcpy(sugestoes[sugestoes_n],s,n);sugestoes[sugestoes_n++][n]=0;
}
static void sugestao_modulos(const char *prefixo,unsigned tam);
static void editor_auto_atualizar(void){
    unsigned ini_sel,fim_sel;
    if(editor_selecao(&ini_sel,&fim_sel)){editor_auto=false;estado_editor="Remova a seleção para completar código";return;}
    sugestoes_n=sugestao_sel=0;memset(sugestoes_modulo,0,sizeof sugestoes_modulo);
    if(!editor_contexto_codigo(doc_cursor)){editor_auto=false;return;}
    if(doc_cursor<doc_len&&identificador_editor(doc[doc_cursor])){editor_auto=false;estado_editor="Posicione no fim do identificador";return;}
    unsigned ini=doc_cursor;while(ini&&identificador_editor(doc[ini-1]))ini--;
    sugestao_prefixo=doc_cursor-ini;if(sugestao_prefixo>=24||!editor_e_codigo()){editor_auto=false;return;}
    /* Não completar dentro de comentário ou literal. Procura nomes definidos
     * no texto e palavras da VM nativa, sem executar ou consultar o host. */
    if(!sugestao_prefixo)ini=doc_cursor;
    for(unsigned i=0;i<doc_len;){
        unsigned fim=i+1;
        if(doc[i]=='#'||doc[i]=='"'||(doc[i]=='/'&&i+1<doc_len&&(doc[i+1]=='/'||doc[i+1]=='*'))){
            (void)cor_token(i,&fim);
            if(doc_cursor>i&&doc_cursor<fim){editor_auto=false;return;}
            i=fim;continue;
        }
        if(letra_codigo(doc[i])){
            while(fim<doc_len&&identificador_editor(doc[fim]))fim++;
            if(sugestao_prefixo&&i!=ini)sugestao_adicionar(doc+i,fim-i,doc+ini,sugestao_prefixo);
        }
        i=fim;
    }
    if(sugestao_prefixo&&sugestoes_n<AUTO_MAX)sugestao_modulos(doc+ini,sugestao_prefixo);
    const char *palavras[]={"inicio","usar","registro","funcao","inteiro","real","cadeia","logico","constante","vazio","exibir","ler","retorne","se","senao","enquanto","para","de","ate","sempre","escolha","caso","padrao","pare","continue","verdadeiro","falso","juntar","tamanho_texto","iguais","inteiro_para_cadeia","cadeia_para_inteiro","cadeia_para_real","contem_texto","tamanho_caracteres","trecho_texto","maiusculo","minusculo","substituir_texto","aparar_texto","comeca_com","termina_com","repetir_texto","contar_partes","parte_texto","valor_absoluto","ambiente","quantidade_argumentos","argumento","ler_arquivo","escrever_arquivo","arquivo_existe","listar_arquivos","remover_arquivo","renomear_arquivo","anexar_arquivo","tamanho_arquivo","ler_trecho_arquivo","real_para_cadeia","arredondar","raiz","potencia","efeitos","agora","data_hora","ipc_publicar","ipc_localizar","ipc_enviar","ipc_enviar_hex","ipc_receber","ipc_receber_hex","ipc_status","ipc_origem","ipc_fechar","json_valido","json_tamanho","json_existe","json_obter","json_indice","esperar","aleatorio","requisitar","requisitar_trecho","cor_rgb","grafico_abrir","grafico_limpar","grafico_retangulo","grafico_texto","grafico_apresentar","grafico_tecla","grafico_fechar","grafico_linha","grafico_circulo","grafico_clique","grafico_ponteiro","blood","test","prover","afirmar","mover","emprestar","modelo","estado","transicao","quando","invariante","verificar"};
    for(unsigned i=0;i<sizeof palavras/sizeof *palavras;i++)sugestao_adicionar(palavras[i],(unsigned)comprimento(palavras[i]),doc+ini,sugestao_prefixo);
    if(!sugestoes_n){editor_auto=false;estado_editor="Nenhuma sugestão para o prefixo";}
    else{editor_auto=true;estado_editor="Sugestões: setas, Enter ou Tab";}
}
static void editor_auto_aplicar(void){
    if(!editor_auto||sugestao_sel>=sugestoes_n)return;
    char nome[24];copiar_texto(nome,sugestoes[sugestao_sel],sizeof nome);unsigned n=(unsigned)comprimento(nome);
    if(n-sugestao_prefixo>arquivos_limite_bytes()-doc_len||doc_len+n-sugestao_prefixo>=EDITOR_MAX){editor_auto=false;estado_editor="Limite do volume atingido";return;}
    inserir_trecho(nome+sugestao_prefixo,n-sugestao_prefixo);
    editor_auto=false;serial_texto("EDITOR: sugestao aplicada ");serial_linha(nome);
}
static void editor_localizar(void){
    if(!busca_len){busca_pos=UINT32_MAX;return;}
    unsigned inicio=busca_pos==UINT32_MAX?doc_cursor:busca_pos+1;
    if(inicio>doc_len)inicio=0;
    for(unsigned k=0;k<doc_len;k++){
        unsigned pos=(inicio+k)%doc_len;
        if(busca_len>doc_len-pos)continue;
        unsigned j=0;while(j<busca_len&&doc[pos+j]==busca_editor[j])j++;
        if(j==busca_len){busca_pos=pos;busca_tamanho=j;doc_cursor=pos;editor_ancora=UINT32_MAX;estado_editor="Ocorrência encontrada";serial_linha("EDITOR: busca encontrada");return;}
    }
    busca_pos=UINT32_MAX;estado_editor="Nenhuma ocorrência";
}
static bool editor_ocorrencia(unsigned pos){
    if(!busca_len||pos>doc_len||busca_len>doc_len-pos)return false;
    for(unsigned j=0;j<busca_len;j++)if(doc[pos+j]!=busca_editor[j])return false;
    return true;
}
static void editor_abrir_troca(void){
    editor_ir=editor_auto=false;
    if(editor_troca){editor_troca=editor_busca=false;busca_pos=UINT32_MAX;return;}
    editor_troca=editor_busca=true;troca_campo=false;busca_pos=UINT32_MAX;estado_editor="Tab alterna, Enter localiza/troca, Ctrl+Enter troca todas";
}
static void editor_trocar_atual(void){
    if(!editor_ocorrencia(busca_pos))editor_localizar();
    if(!editor_ocorrencia(busca_pos)){estado_editor="Nenhuma ocorrência";return;}
    unsigned pos=busca_pos;
    if(editor_substituir(pos,busca_len,troca_editor,troca_len)){
        serial_linha("EDITOR: ocorrência substituída");editor_localizar();
    }
}
static void editor_trocar_todas(void){
    if(!busca_len){estado_editor="Digite o texto a localizar";return;}
    unsigned total=0,primeiro=UINT32_MAX,ultimo=0;
    for(unsigned p=0;p<doc_len;){
        if(editor_ocorrencia(p)){
            if(primeiro==UINT32_MAX)primeiro=p;
            p+=busca_len;ultimo=p;total++;
        }else p++;
    }
    if(!total){estado_editor="Nenhuma ocorrência";return;}
    unsigned antigo=ultimo-primeiro;
    int64_t novo=(int64_t)antigo+((int64_t)troca_len-busca_len)*total;
    if(novo<0||novo>(int64_t)sizeof indentacao_trabalho||antigo+(unsigned)novo>EDITOR_HIST_BYTES||
       !editor_tamanho_valido(primeiro,antigo,(unsigned)novo)){estado_editor="Troca excede limite do volume/undo; reduza o trecho";return;}
    unsigned n=0;
    for(unsigned pos=primeiro;pos<ultimo;){
        if(editor_ocorrencia(pos)){
            memcpy(indentacao_trabalho+n,troca_editor,troca_len);n+=troca_len;pos+=busca_len;
        }else indentacao_trabalho[n++]=doc[pos++];
    }
    if(n!=(unsigned)novo||!editor_substituir(primeiro,antigo,indentacao_trabalho,n))return;
    char numero[12];numero_texto(total,numero);copiar_texto(troca_status,numero,sizeof troca_status);
    unsigned k=(unsigned)comprimento(troca_status);copiar_texto(troca_status+k," ocorrência(s) substituída(s)",sizeof troca_status-k);
    estado_editor=troca_status;serial_texto("EDITOR: troca total ");serial_numero(total);serial_linha("");
}
static char rapido_minusculo(char c){return c>='A'&&c<='Z'?(char)(c+32):c;}
static bool rapido_combina(const char *p,const char *f){
    if(!*f)return true;
    for(;*p;p++){unsigned i=0;while(f[i]&&p[i]&&rapido_minusculo(f[i])==rapido_minusculo(p[i]))i++;if(!f[i])return true;}return false;
}
typedef struct {const char *nome,*chave;uint16_t tecla;} editor_comando;
static const editor_comando paleta_comandos[]={
    {"Novo arquivo", "novo arquivo criar ctrl+n", TECLA_CTRL_N},
    {"Abrir arquivo", "abrir arquivo ctrl+p", TECLA_CTRL_P},
    {"Salvar documento", "salvar guardar ctrl+s", TECLA_CTRL_S},
    {"Executar programa P", "executar rodar f7", TECLA_F7},
    {"Depurar programa P", "depurar debug ctrl+d", TECLA_CTRL_D},
    {"Depurar no editor", "depurar integrado debug ctrl+shift+d", TECLA_CTRL_SHIFT_D},
    {"Terminal integrado", "terminal integrado ctrl+grave", TECLA_CTRL_GRAVE},
    {"Verificar código P", "verificar codigo diagnostico ctrl+j", TECLA_CTRL_J},
    {"Localizar texto", "localizar buscar ctrl+f", TECLA_CTRL_F},
    {"Buscar no projeto", "buscar texto projeto ctrl+shift+f", TECLA_CTRL_SHIFT_F},
    {"Substituir texto", "substituir trocar ctrl+h", TECLA_CTRL_H},
    {"Ir para linha", "ir para linha ctrl+g", TECLA_CTRL_G},
    {"Símbolos do arquivo", "simbolos do arquivo ctrl+shift+o", TECLA_CTRL_SHIFT_O},
    {"Ir para definição P", "ir para definicao p ctrl+shift+g", TECLA_CTRL_SHIFT_G},
    {"Alternar recuo automático", "alternar recuo automatico ctrl+i", TECLA_CTRL_I},
    {"Formatar recuo P", "formatar recuo p ctrl+shift+i", TECLA_CTRL_SHIFT_I},
    {"Comentar linhas P", "comentar descomentar linhas p ctrl+/", TECLA_CTRL_BARRA},
    {"Alternar pares automáticos", "alternar pares automaticos ctrl+shift+b", TECLA_CTRL_SHIFT_B},
    {"Alternar explorador", "alternar explorador ctrl+b", TECLA_CTRL_B},
    {"Sugestões de código", "sugestoes autocomplete ctrl+espaco", TECLA_CTRL_ESPACO},
    {"Próxima aba", "proxima aba ctrl+tab", TECLA_CTRL_TAB},
    {"Fechar aba", "fechar aba ctrl+w", TECLA_CTRL_W},
    {"Desfazer edição", "desfazer edicao ctrl+z", TECLA_CTRL_Z},
    {"Refazer edição", "refazer edicao ctrl+y", TECLA_CTRL_Y},
    {"Selecionar tudo", "selecionar tudo ctrl+a", TECLA_CTRL_A},
};
static unsigned rapido_acoes[sizeof paleta_comandos/sizeof *paleta_comandos];
#define EDITOR_SIMBOLOS 64u
typedef struct {char nome[24];const char *tipo;unsigned pos,linha;} editor_simbolo;
static editor_simbolo simbolos_editor[EDITOR_SIMBOLOS];
static unsigned simbolos_n,simbolos_resultados[EDITOR_SIMBOLOS];
static bool simbolos_incompleto;
typedef struct {unsigned p,linha;const char *fonte;unsigned tamanho;} editor_lex;
typedef struct {const char *txt;unsigned n,pos,linha;bool nome;} editor_token;
static editor_token simbolo_token(editor_lex *lex){
    unsigned p=lex->p;const char *doc=lex->fonte;unsigned doc_len=lex->tamanho;
    for(;;){
        while(p<doc_len&&(doc[p]==' '||doc[p]=='\t'||doc[p]=='\r'||doc[p]=='\n')){
            if(doc[p++]=='\n')lex->linha++;
        }
        if(p>=doc_len)break;
        if(doc[p]=='#'||(p+1<doc_len&&doc[p]=='/'&&doc[p+1]=='/')){
            while(p<doc_len&&doc[p]!='\n')p++;
        }else if(p+1<doc_len&&doc[p]=='/'&&doc[p+1]=='*'){
            p+=2;
            while(p<doc_len&&!(p+1<doc_len&&doc[p]=='*'&&doc[p+1]=='/'))if(doc[p++]=='\n')lex->linha++;
            if(p+1<doc_len)p+=2;
        }else break;
    }
    editor_token t={doc+p,0,p,lex->linha,false};
    if(p<doc_len){
        unsigned ini=p;char ch=doc[p++];
        if(letra_codigo(ch)){while(p<doc_len&&identificador_editor(doc[p]))p++;t.nome=true;}
        else if(ch=='"'){
            while(p<doc_len){char c=doc[p++];if(c=='\n')lex->linha++;if(c=='"')break;
                if(c=='\\'&&p<doc_len){if(doc[p++]=='\n')lex->linha++;}
            }
        }
        t.n=p-ini;
    }
    lex->p=p;return t;
}
static bool simbolo_igual(editor_token t,const char *s){
    if(t.n!=comprimento(s))return false;
    for(unsigned i=0;i<t.n;i++)if(t.txt[i]!=s[i])return false;
    return true;
}
static void simbolo_registrar(const char *tipo,editor_token t){
    if(!t.nome||!t.n||t.n>=24)return;
    if(simbolos_n>=EDITOR_SIMBOLOS){simbolos_incompleto=true;return;}
    editor_simbolo *s=&simbolos_editor[simbolos_n++];memcpy(s->nome,t.txt,t.n);s->nome[t.n]=0;
    s->tipo=tipo;s->linha=t.linha;s->pos=t.pos;
}
static void simbolos_ler_fonte(const char *fonte,unsigned tamanho){
    simbolos_n=0;simbolos_incompleto=false;editor_lex lex={0,1,fonte,tamanho};unsigned nivel=0,parenteses=0;
    for(;;){
        editor_token t=simbolo_token(&lex);if(!t.n)break;
        if(simbolo_igual(t,"{")){nivel++;continue;}
        if(simbolo_igual(t,"}")){if(nivel)nivel--;continue;}
        if(simbolo_igual(t,"(")){parenteses++;continue;}
        if(simbolo_igual(t,")")){if(parenteses)parenteses--;continue;}
        if(nivel||parenteses||!t.nome)continue;
        if(simbolo_igual(t,"inicio")){simbolo_registrar("entrada",t);continue;}
        const char *tipo=0;editor_token nome={0};
        if(simbolo_igual(t,"funcao")){
            tipo="função";editor_token retorno=simbolo_token(&lex);if(!retorno.nome)continue;
            nome=simbolo_token(&lex);
            if(simbolo_igual(nome,"{")){unsigned r=1;while(r){nome=simbolo_token(&lex);if(!nome.n)break;if(simbolo_igual(nome,"{"))r++;if(simbolo_igual(nome,"}"))r--;}
                if(r)break;
                nome=simbolo_token(&lex);
            }
        }else if(simbolo_igual(t,"registro")){tipo="registro";nome=simbolo_token(&lex);}
        else if(simbolo_igual(t,"modelo")){tipo="modelo";nome=simbolo_token(&lex);}
        else if(simbolo_igual(t,"blood")){editor_token teste=simbolo_token(&lex);if(simbolo_igual(teste,"test")){tipo="teste";nome=simbolo_token(&lex);}}
        else{
            if(simbolo_igual(t,"constante"))t=simbolo_token(&lex);
            if(simbolo_igual(t,"inteiro")||simbolo_igual(t,"real")||simbolo_igual(t,"logico")||simbolo_igual(t,"cadeia")||simbolo_igual(t,"texto")){
                tipo="global";nome=simbolo_token(&lex);
                if(simbolo_igual(nome,"{")){unsigned r=1;while(r){nome=simbolo_token(&lex);if(!nome.n)break;if(simbolo_igual(nome,"{"))r++;if(simbolo_igual(nome,"}"))r--;}
                    if(r)break;
                    nome=simbolo_token(&lex);
                }
            }
        }
        if(tipo)simbolo_registrar(tipo,nome);
    }
}
static void simbolos_ler(void){simbolos_ler_fonte(doc,doc_len);}
#define DEFINICAO_FONTES_MAX 8u
static const char *definicao_fonte(const char *p,unsigned *n){
    for(unsigned i=0;i<editor_abas;i++)if(!strcmp(abas_editor[i],p)){*n=buffers[i].len;return buffers[i].texto;}
    const entrada_arquivo *e=arquivos_obter(p);if(!e||e->tipo!=1||e->tamanho>=EDITOR_MAX||comprimento(e->dados)!=e->tamanho)return 0;
    *n=e->tamanho;return e->dados;
}
/* Reutiliza o resolvedor de módulos da Linguagem P e o índice léxico.
 * Apenas símbolos de fontes importadas; nunca consulta arquivos do host. */
static void sugestao_modulos(const char *prefixo,unsigned tam){
    char caminhos[DEFINICAO_FONTES_MAX][CAMINHO_MAX],raiz[CAMINHO_MAX];
    if(!caminho_resolver(caminho_doc,"..",raiz))return;
    copiar_texto(caminhos[0],caminho_doc,CAMINHO_MAX);
    unsigned total=1,bytes=0;
    for(unsigned i=0;i<total&&sugestoes_n<AUTO_MAX;i++){
        unsigned n=doc_len;const char *fonte=i?definicao_fonte(caminhos[i],&n):doc;
        if(!fonte||n>65535u-bytes)continue;
        bytes+=n;
        if(i){
            simbolos_ler_fonte(fonte,n);
            for(unsigned j=0;j<simbolos_n;j++){
                editor_simbolo *sym=&simbolos_editor[j];
                if(strcmp(sym->tipo,"função")&&strcmp(sym->tipo,"registro")&&strcmp(sym->tipo,"modelo")&&strcmp(sym->tipo,"global"))continue;
                unsigned antes=sugestoes_n;sugestao_adicionar(sym->nome,(unsigned)comprimento(sym->nome),prefixo,tam);
                if(sugestoes_n>antes)sugestoes_modulo[antes]=true;
                if(sugestoes_n==AUTO_MAX)break;
            }
        }
        char pasta[CAMINHO_MAX];if(!caminho_resolver(caminhos[i],"..",pasta))continue;
        editor_lex lex={0,1,fonte,n};editor_token t=simbolo_token(&lex);
        while(simbolo_igual(t,"usar")){
            editor_token path=simbolo_token(&lex);char rel[CAMINHO_MAX],caminho[CAMINHO_MAX];
            if(path.n<3||path.n-2>=sizeof rel||path.txt[0]!='"'||path.txt[path.n-1]!='"')break;
            memcpy(rel,path.txt+1,path.n-2);rel[path.n-2]=0;
            if(programa_resolver_modulo(pasta,raiz,rel,caminho)){
                bool existe=false;for(unsigned j=0;j<total;j++)if(!strcmp(caminhos[j],caminho)){existe=true;break;}
                if(!existe&&total<DEFINICAO_FONTES_MAX)copiar_texto(caminhos[total++],caminho,CAMINHO_MAX);
            }
            t=simbolo_token(&lex);if(simbolo_igual(t,";"))t=simbolo_token(&lex);
        }
    }
}
static void editor_definicao(void){
    if(!editor_e_codigo()){estado_editor="Definições disponíveis em fonte .lp.";return;}
    unsigned a=doc_cursor,z=doc_cursor;
    if(a==doc_len||!identificador_editor(doc[a])){if(!a||!identificador_editor(doc[a-1])){estado_editor="Posicione o cursor em função ou tipo P.";return;}a--;}
    z=a;while(a&&identificador_editor(doc[a-1]))a--;while(z<doc_len&&identificador_editor(doc[z]))z++;
    if(z-a>=24||!editor_contexto_codigo(a)){estado_editor="Identificador P inválido ou fora do código.";return;}
    char termo[24];memcpy(termo,doc+a,z-a);termo[z-a]=0;
    unsigned prox=z;while(prox<doc_len&&(doc[prox]==' '||doc[prox]=='\t'||doc[prox]=='\n'||doc[prox]=='\r'))prox++;
    bool chamada=prox<doc_len&&doc[prox]=='(';
    editor_cache_salvar();editor_rapido=editor_busca=editor_ir=editor_troca=editor_auto=false;
    char caminhos[DEFINICAO_FONTES_MAX][CAMINHO_MAX],raiz[CAMINHO_MAX],destino[CAMINHO_MAX]="";
    if(!caminho_resolver(caminho_doc,"..",raiz))return;
    copiar_texto(caminhos[0],caminho_doc,CAMINHO_MAX);
    unsigned total=1,bytes=0,achados=0,pos=0,linha=0;bool parcial=false;
    for(unsigned i=0;i<total;i++){
        unsigned n=0;const char *fonte=definicao_fonte(caminhos[i],&n);
        if(!fonte||n>65535u-bytes){parcial=true;continue;}bytes+=n;
        simbolos_ler_fonte(fonte,n);if(simbolos_incompleto)parcial=true;
        for(unsigned j=0;j<simbolos_n;j++){
            editor_simbolo *s=&simbolos_editor[j];if(strcmp(s->nome,termo))continue;
            if(chamada?strcmp(s->tipo,"função")!=0:strcmp(s->tipo,"registro")&&strcmp(s->tipo,"modelo"))continue;
            achados++;if(achados==1){copiar_texto(destino,caminhos[i],sizeof destino);pos=s->pos;linha=s->linha;}
        }
        char pasta[CAMINHO_MAX];if(!caminho_resolver(caminhos[i],"..",pasta)){parcial=true;continue;}
        editor_lex lex={0,1,fonte,n};editor_token t=simbolo_token(&lex);
        while(simbolo_igual(t,"usar")){
            editor_token path=simbolo_token(&lex);char rel[CAMINHO_MAX],caminho[CAMINHO_MAX];
            if(path.n<3||path.n-2>=sizeof rel||path.txt[0]!='"'||path.txt[path.n-1]!='"'){parcial=true;break;}
            memcpy(rel,path.txt+1,path.n-2);rel[path.n-2]=0;
            if(!programa_resolver_modulo(pasta,raiz,rel,caminho)){parcial=true;break;}
            bool existe=false;for(unsigned j=0;j<total;j++)if(!strcmp(caminhos[j],caminho)){existe=true;break;}
            if(!existe){if(total>=DEFINICAO_FONTES_MAX)parcial=true;else copiar_texto(caminhos[total++],caminho,CAMINHO_MAX);}
            t=simbolo_token(&lex);if(simbolo_igual(t,";"))t=simbolo_token(&lex);
        }
    }
    if(achados!=1){estado_editor=achados?"Definição ambígua; revise os módulos.":parcial?"Definição não encontrada; dependência incompleta.":"Definição não encontrada entre funções/tipos do projeto.";
        serial_linha(achados?"EDITOR: definição ambígua":"EDITOR: definição não encontrada");return;}
    if(!editor_caminho(destino)){estado_editor="Não foi possível abrir definição; guarde uma aba.";return;}
    if(pos>doc_len)return;
    doc_cursor=pos;editor_ancora=UINT32_MAX;estado_editor=parcial?"Definição encontrada; pesquisa parcial.":"Definição encontrada no projeto.";
    serial_texto("EDITOR: definição ");serial_texto(termo);serial_texto(" ");serial_texto(destino);serial_texto(" linha ");serial_numero(linha);serial_linha("");
}
static bool projeto_texto(const char *p){
    const char *exts[]={".lp",".brsh",".txt",".md",".html",".htm",".json"};
    unsigned n=comprimento(p);
    for(unsigned i=0;i<sizeof exts/sizeof *exts;i++){unsigned k=comprimento(exts[i]);if(n>=k&&iguais_sem_caixa(p+n-k,exts[i]))return true;}
    return false;
}
static bool projeto_igual(const char *s,unsigned n,unsigned pos){
    if(pos>n||rapido_len>n-pos)return false;
    for(unsigned j=0;j<rapido_len;j++)if(rapido_minusculo(s[pos+j])!=rapido_minusculo(rapido_filtro[j]))return false;
    return true;
}
static void projeto_ler(const char *caminho,const char *s,unsigned n,unsigned *bytes){
    if(!s||!arquivos_subarvore(projeto_raiz,caminho)||!projeto_texto(caminho))return;
    if(n>65535u-*bytes){projeto_parcial=true;return;}*bytes+=n;
    unsigned linha=1;
    for(unsigned i=0;i<n;i++){
        if(projeto_igual(s,n,i)){
            if(rapido_n==PROJETO_RESULTADOS){projeto_parcial=true;return;}
            projeto_resultado *r=&projeto_resultados[rapido_n++];
            copiar_texto(r->caminho,caminho,sizeof r->caminho);r->pos=i;r->linha=linha;
        }
        if(s[i]=='\n')linha++;
    }
}
static void projeto_indexar(void){
    if(!projeto_sujo)return;
    projeto_sujo=false;projeto_parcial=false;rapido_n=0;
    if(rapido_len<2)return;
    unsigned bytes=0;
    /* Primeiro buffers ativos/não salvos; depois arquivos virtuais do projeto. */
    for(unsigned i=0;i<editor_abas;i++)projeto_ler(abas_editor[i],buffers[i].texto,buffers[i].len,&bytes);
    for(unsigned i=0;i<ARQ_MAX;i++){
        const entrada_arquivo *e=arquivos_indice(i);
        if(!e||e->tipo!=1||!arquivos_subarvore(projeto_raiz,e->caminho)||!projeto_texto(e->caminho))continue;
        bool aberto=false;for(unsigned j=0;j<editor_abas;j++)if(!strcmp(abas_editor[j],e->caminho)){aberto=true;break;}
        if(aberto||comprimento(e->dados)!=e->tamanho)continue;
        projeto_ler(e->caminho,e->dados,e->tamanho,&bytes);
    }
}
static void rapido_atualizar(void){
    if(rapido_projeto){projeto_indexar();}
    else rapido_n=0;
    if(rapido_projeto){/* Resultado mantido até mudança da consulta. */}
    else if(rapido_novo){rapido_sel=rapido_inicio=0;return;}
    if(rapido_simbolos){
        for(unsigned i=0;i<simbolos_n;i++)if(rapido_combina(simbolos_editor[i].nome,rapido_filtro)||rapido_combina(simbolos_editor[i].tipo,rapido_filtro))simbolos_resultados[rapido_n++]=i;
    }else if(rapido_comandos){
        for(unsigned i=0;i<sizeof paleta_comandos/sizeof *paleta_comandos;i++)
            if(rapido_combina(paleta_comandos[i].nome,rapido_filtro)||rapido_combina(paleta_comandos[i].chave,rapido_filtro))rapido_acoes[rapido_n++]=i;
    }else for(unsigned i=0;i<ARQ_MAX;i++){
        const entrada_arquivo *e=arquivos_indice(i);
        if(!e||e->tipo!=1||e->tamanho>=EDITOR_MAX||app_extensao(e->caminho)||imagem_extensao(e->caminho)||!rapido_combina(e->caminho,rapido_filtro))continue;
        unsigned j=rapido_n;
        while(j&&strcmp(rapido_resultados[j-1]->caminho,e->caminho)>0){rapido_resultados[j]=rapido_resultados[j-1];j--;}
        rapido_resultados[j]=e;rapido_n++;
    }
    if(!rapido_n){rapido_sel=rapido_inicio=0;return;}
    if(rapido_sel>=rapido_n)rapido_sel=rapido_n-1;
    if(rapido_sel<rapido_inicio)rapido_inicio=rapido_sel;
    if(rapido_visiveis&&rapido_sel>=rapido_inicio+rapido_visiveis)rapido_inicio=rapido_sel-rapido_visiveis+1;
}
static void rapido_abrir(bool comandos){
    editor_rapido=!editor_rapido||rapido_projeto||rapido_novo||rapido_simbolos||rapido_comandos!=comandos;rapido_simbolos=rapido_novo=rapido_projeto=false;rapido_comandos=comandos;editor_busca=editor_ir=editor_troca=editor_auto=false;
    if(editor_rapido){rapido_filtro[0]=0;rapido_len=rapido_sel=rapido_inicio=0;rapido_atualizar();estado_editor=comandos?"Paleta de comandos: digite uma ação":"Abrir arquivo: digite parte do caminho";}
}
static void rapido_abrir_simbolos(void){
    if(!editor_e_codigo()){estado_editor="Símbolos disponíveis em fonte .lp.";return;}
    if(editor_rapido&&rapido_simbolos){editor_rapido=false;return;}
    editor_rapido=rapido_simbolos=true;rapido_projeto=rapido_novo=rapido_comandos=editor_busca=editor_ir=editor_troca=editor_auto=false;
    rapido_filtro[0]=0;rapido_len=rapido_sel=rapido_inicio=0;simbolos_ler();rapido_atualizar();
    estado_editor=simbolos_incompleto?"Símbolos: limite de 64 entradas.":"Símbolos do documento atual";
    serial_texto("EDITOR: símbolos ");serial_numero(simbolos_n);serial_linha("");
}
static void rapido_abrir_novo(void){
    if(editor_rapido&&rapido_novo){editor_rapido=rapido_novo=false;return;}
    editor_rapido=rapido_novo=true;rapido_projeto=rapido_comandos=rapido_simbolos=false;editor_busca=editor_ir=editor_troca=editor_auto=false;
    rapido_filtro[0]=0;rapido_len=rapido_sel=rapido_inicio=rapido_n=0;
    estado_editor="Novo arquivo: nome ou caminho no BRFS, sem sobrescrever.";
    serial_linha("EDITOR: novo arquivo");
}
static void rapido_abrir_projeto(void){
    if(editor_rapido&&rapido_projeto){editor_rapido=rapido_projeto=false;return;}
    editor_cache_salvar();copiar_texto(projeto_raiz,pasta_editor,sizeof projeto_raiz);
    editor_rapido=rapido_projeto=projeto_sujo=true;
    rapido_novo=rapido_comandos=rapido_simbolos=editor_busca=editor_ir=editor_troca=editor_auto=false;
    rapido_filtro[0]=0;rapido_len=rapido_sel=rapido_inicio=rapido_n=0;
    estado_editor="Busca textual nos arquivos do diretório BRFS atual.";
    serial_linha("EDITOR: busca no projeto");
}
static void rapido_escolher(void){
    if(rapido_projeto){
        rapido_atualizar();if(!rapido_n)return;
        projeto_resultado r=projeto_resultados[rapido_sel];
        unsigned n;const char *s=definicao_fonte(r.caminho,&n);
        if(!s||!projeto_igual(s,n,r.pos)){
            projeto_sujo=true;rapido_atualizar();estado_editor="Fonte alterado; resultados atualizados.";return;
        }
        if(!editor_caminho(r.caminho))return;
        doc_cursor=r.pos+rapido_len;editor_ancora=r.pos;editor_rapido=rapido_projeto=false;
        estado_editor="Ocorrência no projeto localizada.";
        serial_texto("EDITOR: resultado do projeto ");serial_texto(r.caminho);serial_texto(" linha ");serial_numero(r.linha);serial_linha("");return;
    }
    if(rapido_novo){
        char destino[CAMINHO_MAX];
        if(!rapido_len||rapido_filtro[rapido_len-1]=='/'||!caminho_resolver(pasta_editor,rapido_filtro,destino)||
           arquivos_diretorio(destino)||arquivos_obter(destino)||app_extensao(destino)||imagem_extensao(destino)){
            estado_editor="Nome inválido ou arquivo existente; nenhum dado alterado.";
            serial_linha("EDITOR: novo arquivo recusado");return;
        }
        for(unsigned i=0;i<editor_abas;i++)if(!strcmp(abas_editor[i],destino)){
            estado_editor="Já há uma aba para esse caminho.";serial_linha("EDITOR: novo arquivo recusado");return;
        }
        if(!editor_caminho(destino)){serial_linha("EDITOR: novo arquivo recusado");return;}
        editor_rapido=rapido_novo=false;doc_alterado=true;
        estado_editor="Novo buffer não salvo. Ctrl+S cria o arquivo.";
        serial_texto("EDITOR: novo buffer ");serial_linha(destino);return;
    }
    rapido_atualizar();if(!rapido_n)return;
    if(rapido_simbolos){
        editor_simbolo *s=&simbolos_editor[simbolos_resultados[rapido_sel]];
        doc_cursor=s->pos;editor_ancora=UINT32_MAX;editor_rapido=rapido_simbolos=false;
        estado_editor="Símbolo encontrado";serial_texto("EDITOR: símbolo ");serial_texto(s->nome);serial_texto(" linha ");serial_numero(s->linha);serial_linha("");return;
    }
    if(rapido_comandos){
        const editor_comando *c=&paleta_comandos[rapido_acoes[rapido_sel]];
        editor_rapido=false;rapido_comandos=false;serial_texto("EDITOR: paleta ");serial_linha(c->nome);
        aplicativo_tecla(APP_EDITOR,c->tecla);return;
    }
    char caminho[CAMINHO_MAX];copiar_texto(caminho,rapido_resultados[rapido_sel]->caminho,sizeof caminho);
    if(editor_caminho(caminho)){editor_rapido=false;serial_texto("EDITOR: abertura rápida ");serial_linha(caminho);}
}
static void rapido_tecla(uint16_t t){
    if(t==TECLA_ESC){editor_rapido=false;return;}
    if(t==10){rapido_escolher();return;}
    if(t==TECLA_CIMA&&rapido_n){rapido_sel=(rapido_sel+rapido_n-1)%rapido_n;}
    else if(t==TECLA_BAIXO&&rapido_n){rapido_sel=(rapido_sel+1)%rapido_n;}
    else if(t==8&&rapido_len){
        rapido_len--;if(rapido_projeto)while(rapido_len&&((uint8_t)rapido_filtro[rapido_len]&0xc0)==0x80)rapido_len--;
        rapido_filtro[rapido_len]=0;rapido_sel=rapido_inicio=0;if(rapido_projeto)projeto_sujo=true;
    }
    else if(rapido_projeto&&t>=160&&t<256&&rapido_len+2<sizeof rapido_filtro){
        rapido_filtro[rapido_len++]=(char)(0xc0|(t>>6));rapido_filtro[rapido_len++]=(char)(0x80|(t&63));rapido_filtro[rapido_len]=0;
        rapido_sel=rapido_inicio=0;projeto_sujo=true;
    }
    else if(t>=32&&t<256&&rapido_len+1<sizeof rapido_filtro){rapido_filtro[rapido_len++]=(char)t;rapido_filtro[rapido_len]=0;rapido_sel=rapido_inicio=0;if(rapido_projeto)projeto_sujo=true;}
    rapido_atualizar();
}
static void rapido_desenhar(int x,int y,int l,int a){
    rapido_l=l-48;if(rapido_l>494)rapido_l=494;
    rapido_visiveis=(unsigned)(a>160?(a-160)/24:1);if(rapido_visiveis>7)rapido_visiveis=7;
    rapido_atualizar();
    unsigned linhas=rapido_n<rapido_visiveis?rapido_n:rapido_visiveis;if(!linhas)linhas=1;
    rapido_x=(l-rapido_l)/2;rapido_y=78;rapido_a=77+(int)linhas*24;
    int xx=x+rapido_x,yy=y+rapido_y;
    retangulo_arredondado(xx-3,yy-3,rapido_l+6,rapido_a+6,6,TEMA_FUNDO);retangulo_arredondado(xx,yy,rapido_l,rapido_a,6,TEMA_SUPERFICIE2);moldura(xx,yy,rapido_l,rapido_a,borda);
    texto_grafico(xx+12,yy+7,rapido_projeto?"BUSCAR NO PROJETO":rapido_novo?"NOVO ARQUIVO":rapido_simbolos?"SÍMBOLOS DO ARQUIVO":rapido_comandos?"PALETA DE COMANDOS":"ABRIR ARQUIVO",verde);
    if(!rapido_novo){char cont[12];numero_texto(rapido_n,cont);texto_grafico(xx+rapido_l-42,yy+7,cont,muted);}
    retangulo_arredondado(xx+9,yy+27,rapido_l-18,26,4,TEMA_FUNDO);moldura(xx+9,yy+27,rapido_l-18,26,verde);
    texto_limitado(xx+16,yy+32,rapido_len?rapido_filtro:rapido_projeto?"Digite texto (2+ caracteres)":rapido_novo?"nome.lp ou caminho":rapido_simbolos?"Digite nome ou tipo":rapido_comandos?"Digite uma ação":"Digite parte do caminho",rapido_len?tinta:muted,(rapido_l-32)/8);
    if(rapido_projeto&&!rapido_n)texto_limitado(xx+16,yy+59,rapido_len<2?"Digite ao menos 2 caracteres":"Nenhuma ocorrência encontrada",muted,(rapido_l-32)/8);
    else if(rapido_novo)texto_limitado(xx+16,yy+59,pasta_editor,muted,(rapido_l-32)/8);
    else if(!rapido_n)texto_grafico(xx+16,yy+59,rapido_simbolos?"Nenhum símbolo encontrado":rapido_comandos?"Nenhum comando encontrado":"Nenhum arquivo encontrado",muted);
    for(unsigned i=rapido_inicio;i<rapido_n&&i<rapido_inicio+linhas;i++){
        int py=yy+56+(int)(i-rapido_inicio)*24;
        if(i==rapido_sel)retangulo_arredondado(xx+8,py,rapido_l-16,23,4,TEMA_DESTAQUE);
        if(rapido_projeto){
            projeto_resultado *r=&projeto_resultados[i];
            texto_limitado(xx+16,py+3,r->caminho,i==rapido_sel?verde:tinta,(rapido_l-96)/8);
            char ln[12];numero_texto(r->linha,ln);texto_grafico(xx+rapido_l-60,py+3,"Ln",muted);texto_grafico(xx+rapido_l-34,py+3,ln,muted);
        }else if(rapido_simbolos){
            editor_simbolo *s=&simbolos_editor[simbolos_resultados[i]];
            texto_limitado(xx+16,py+3,s->nome,i==rapido_sel?verde:tinta,(rapido_l-150)/8);
            texto_limitado(xx+rapido_l-144,py+3,s->tipo,muted,10);
            char ln[12];numero_texto(s->linha,ln);texto_grafico(xx+rapido_l-54,py+3,ln,muted);
        }else texto_limitado(xx+16,py+3,rapido_comandos?paleta_comandos[rapido_acoes[i]].nome:rapido_resultados[i]->caminho,i==rapido_sel?verde:tinta,(rapido_l-32)/8);
    }
    texto_limitado(xx+12,yy+rapido_a-17,rapido_projeto?(projeto_parcial?"Resultados parciais | Enter: abrir | Esc: sair":"Enter: abrir ocorrência | Esc: sair"):rapido_novo?"Enter: criar buffer | Ctrl+S salva | Esc cancela":rapido_simbolos?"Enter: ir ao símbolo | Esc: sair":rapido_comandos?"Enter: executar | setas: escolher | Esc: sair":"Enter: abrir | setas: escolher | Esc: sair",muted,(rapido_l-22)/8);
}
static int editor_painel_busca_altura(void){return editor_troca?58:(editor_busca||editor_ir)?30:0;}
static void editor_arquivos_ler(void){
    editor_n_arquivos=0;
    if(!arquivos_diretorio(pasta_editor))copiar_texto(pasta_editor,"/",sizeof pasta_editor);
    for(unsigned tipo=2;tipo>=1;tipo--)for(unsigned i=0;i<ARQ_MAX;i++){
        const entrada_arquivo *e=arquivos_indice(i);
        if(e&&e->tipo==tipo&&arquivos_filho(pasta_editor,e->caminho)&&
           (tipo==2||(!app_extensao(e->caminho)&&!imagem_extensao(e->caminho))))editor_arquivos[editor_n_arquivos++]=e;
    }
    if(editor_rolagem>=editor_n_arquivos)editor_rolagem=0;
}
static void numero_linha(int x,int y,unsigned real){
    char b[12];numero_texto(real,b);int n=(int)comprimento(b);texto_grafico(x+(4-n)*8,y,b,muted);
}
static void editor_desenhar(int x,int y,int l,int a){
    retangulo(x,y,l,a,fundo);retangulo(x,y,l,45,TEMA_SUPERFICIE);
    botao(x+8,y+7,124,31,"Guardar F5",azul);botao(x+140,y+7,124,31,"Reabrir F6",verde);
    botao(x+272,y+7,120,31,"Executar F7",azul);
    texto_limitado(x+404,y+13,"Ctrl+P | Ctrl+J",muted,(l-410)/8);
    int lado=editor_painel&&l>=580?174:0;
    editor_lado=lado;editor_texto_x=lado+61;editor_texto_y=84;
    if(lado){
        retangulo(x,y+45,26,a-72,TEMA_SUPERFICIE2);retangulo(x+26,y+45,lado-26,a-72,TEMA_SUPERFICIE);
        texto_grafico(x+8,y+56,"F",verde);texto_grafico(x+8,y+88,">",muted);
        texto_limitado(x+34,y+53,"EXPLORADOR",muted,16);
        texto_limitado(x+34,y+74,pasta_editor,azul,16);
        editor_arquivos_ler();editor_visiveis=(unsigned)((a-172)/22);
        if(!editor_visiveis)editor_visiveis=1;
        texto_grafico(x+34,y+94,".. subir",muted);
        for(unsigned i=editor_rolagem;i<editor_n_arquivos&&i<editor_rolagem+editor_visiveis;i++){
            const entrada_arquivo *e=editor_arquivos[i];int yy=y+116+(int)(i-editor_rolagem)*22;
            bool ativo=!strcmp(e->caminho,caminho_doc);
            if(ativo)retangulo_arredondado(x+30,yy-1,lado-34,22,4,TEMA_DESTAQUE);
            texto_grafico(x+34,yy,e->tipo==2?">":"·",e->tipo==2?RGB(235,190,96):verde);
            texto_limitado(x+50,yy,editor_nome(e->caminho),ativo?verde:tinta,(lado-55)/8);
        }
        if(editor_n_arquivos>editor_visiveis)texto_grafico(x+34,y+a-52,"mais / rolar",muted);
        retangulo(x+lado-1,y+45,1,a-72,borda);
    }
    if(!editor_abas)editor_aba(caminho_doc);
    retangulo(x+lado,y+45,l-lado,33,TEMA_SUPERFICIE2);
    int largura_aba=(l-lado-16)/(int)EDITOR_ABAS;
    if(largura_aba>148)largura_aba=148;
    for(unsigned i=0;i<editor_abas;i++){
        int xx=x+lado+5+(int)i*largura_aba;bool ativo=!strcmp(abas_editor[i],caminho_doc);
        if(ativo){retangulo(xx,y+45,largura_aba-2,31,TEMA_FUNDO);retangulo(xx,y+45,largura_aba-2,2,verde);}
        texto_limitado(xx+6,y+53,editor_nome(abas_editor[i]),ativo?tinta:muted,(largura_aba-22)/8);
        if(ativo?doc_alterado:buffers[i].alterado)circulo(xx+largura_aba-10,y+61,3,verde);
        else if(editor_abas>1)texto_grafico(xx+largura_aba-17,y+53,"x",muted);
    }
    int painel_diag=editor_diag_visivel?52:0,altura_busca=editor_painel_busca_altura(),painel_extra=altura_busca+painel_diag;
    int col=(l-lado-76)/8,rows=(a-108-painel_extra)/ALTURA_FONTE;if(col<1||rows<1)return;
    editor_colunas=col;
    retangulo(x+lado+12,y+80,l-lado-24,a-108-painel_extra,TEMA_FUNDO);
    retangulo(x+lado+13,y+81,42,a-110-painel_extra,TEMA_SUPERFICIE);
    unsigned linha_real=1,col_real=1,sel_ini=0,sel_fim=0;bool selecionado=editor_selecao(&sel_ini,&sel_fim);
    int auto_x=x+editor_texto_x,auto_y=y+84;
    if(doc){
        int cr=0,cc=0;
        for(unsigned i=0;i<doc_cursor;i++){
            if(doc[i]=='\n'){cr++;cc=0;linha_real++;col_real=1;}
            else{if(cc==col){cr++;cc=0;}cc++;col_real++;}
        }
        if(cc==col&&doc[doc_cursor]!='\n'){cr++;cc=0;}
        int total=1,vc=0;
        for(unsigned i=0;i<doc_len;i++){
            if(doc[i]=='\n'){total++;vc=0;}
            else{if(vc==col){total++;vc=0;}vc++;}
        }
        if(vc==col)total++;
        editor_view_total=total;editor_view_rows=rows;
        int max=total>rows?total-rows:0;
        int ocultas;
        if(editor_view_livre)ocultas=editor_view_topo<0?0:editor_view_topo>max?max:editor_view_topo;
        else{ocultas=cr>=rows?cr-rows+1:0;if(ocultas>max)ocultas=max;}
        editor_view_topo=ocultas;editor_linhas_ocultas=ocultas;
        auto_x=x+editor_texto_x+cc*8;auto_y=y+84+(cr-ocultas)*ALTURA_FONTE;
        if(cr>=ocultas&&cr-ocultas<rows)retangulo(x+lado+57,y+84+(cr-ocultas)*ALTURA_FONTE,l-lado-72,ALTURA_FONTE,TEMA_SUPERFICIE);
        int r=0,c=0;unsigned real=1,token_fim=0;uint32_t cor=tinta;bool nova=true,codigo=editor_e_codigo();
        for(unsigned i=0;i<=doc_len;i++){
            uint8_t ch=(uint8_t)doc[i];
            if(ch!='\n'&&c==col){r++;c=0;nova=false;}
            if(r>=ocultas&&r-ocultas<rows&&nova&&c==0){
                numero_linha(x+lado+17,y+84+(r-ocultas)*ALTURA_FONTE,real);
                if(editor_diag.verificado&&editor_diag.erro&&(!editor_diag.arquivo[0]||!strcmp(editor_diag.arquivo,caminho_doc))&&editor_diag.linha==real)retangulo(x+lado+13,y+84+(r-ocultas)*ALTURA_FONTE,3,ALTURA_FONTE,RGB(250,105,112));
            }
            nova=false;if(i==doc_len)break;
            if(codigo&&i>=token_fim)cor=cor_token(i,&token_fim);
            if(ch=='\n'){
                if(selecionado&&i>=sel_ini&&i<sel_fim&&r>=ocultas&&r-ocultas<rows&&c<col)
                    retangulo(x+editor_texto_x+c*8,y+84+(r-ocultas)*ALTURA_FONTE,8,ALTURA_FONTE,tema_variar(RGB(35,86,99)));
                r++;c=0;real++;nova=true;continue;
            }
            if(r>=ocultas&&r-ocultas<rows){
                int xx=x+editor_texto_x+c*8,yy=y+84+(r-ocultas)*ALTURA_FONTE;
                if(selecionado&&i>=sel_ini&&i<sel_fim)retangulo(xx,yy,8,ALTURA_FONTE,tema_variar(RGB(35,86,99)));
                else if(busca_pos!=UINT32_MAX&&i>=busca_pos&&i-busca_pos<busca_tamanho)retangulo(xx,yy,8,ALTURA_FONTE,TEMA_DESTAQUE);
                caractere_grafico(xx,yy,ch,cor);
                if(editor_diag.verificado&&editor_diag.erro&&(!editor_diag.arquivo[0]||!strcmp(editor_diag.arquivo,caminho_doc))&&editor_diag.pos==i)retangulo(xx,yy+15,8,2,RGB(250,105,112));
            }
            c++;
        }
        if((relogio_pulsos()/50)%2==0&&cr>=ocultas&&cr-ocultas<rows)retangulo(x+editor_texto_x+cc*8,y+84+(cr-ocultas)*ALTURA_FONTE+15,7,2,verde);
        if(max&&rows>0){
            int bh=rows*ALTURA_FONTE,h=bh*rows/total;if(h<12)h=12;
            int pos=ocultas*(bh-h)/max;
            retangulo(x+l-11,y+84,5,bh,TEMA_SUPERFICIE2);
            retangulo(x+l-11,y+84+pos,5,h,verde);
        }
    }
    if(altura_busca){
        int yy=y+a-28-painel_diag-altura_busca;
        retangulo(x+lado,yy,l-lado,altura_busca,TEMA_SUPERFICIE2);
        texto_grafico(x+lado+8,yy+6,editor_ir?"Linha:":"Buscar:",editor_troca&&troca_campo?muted:verde);
        texto_limitado(x+lado+72,yy+6,editor_ir?editor_linha_alvo:busca_editor,tinta,(l-lado-88)/8);
        if(editor_troca){
            retangulo(x+lado+4,yy+(troca_campo?29:1),2,25,verde);
            texto_grafico(x+lado+8,yy+34,"Trocar:",troca_campo?verde:muted);
            texto_limitado(x+lado+72,yy+34,troca_editor,tinta,(l-lado-88)/8);
        }
    }
    if(editor_diag_visivel){
        int yy=y+a-27-painel_diag;uint32_t alerta=editor_diag.verificado&&editor_diag.erro?RGB(250,105,112):verde;
        retangulo(x+lado,yy,l-lado,painel_diag,TEMA_SUPERFICIE2);
        retangulo(x+lado,yy,l-lado,2,alerta);
        texto_grafico(x+lado+8,yy+6,"PROBLEMAS",alerta);
        if(editor_diag.verificado&&editor_diag.arquivo[0]&&strcmp(editor_diag.arquivo,caminho_doc))
            texto_limitado(x+lado+96,yy+6,editor_nome(editor_diag.arquivo),muted,(l-lado-250)/8);
        else texto_grafico(x+lado+96,yy+6,"VM P",muted);
        if(editor_diag.verificado&&editor_diag.erro){
            char b[12];texto_grafico(x+l-155,yy+6,"Ln",muted);numero_texto(editor_diag.linha,b);texto_grafico(x+l-130,yy+6,b,tinta);
            texto_grafico(x+l-85,yy+6,"Col",muted);numero_texto(editor_diag.coluna,b);texto_grafico(x+l-51,yy+6,b,tinta);
        }
        texto_limitado(x+lado+8,yy+28,editor_diag.verificado?editor_diag.mensagem:"Documento alterado; Ctrl+J verifica",tinta,(l-lado-16)/8);
    }
    if(editor_auto&&sugestoes_n){
        int largura=226;if(l-lado-18<largura)largura=l-lado-18;
        int xx=auto_x,altura=30+(int)sugestoes_n*20;
        if(xx+largura>x+l-12)xx=x+l-largura-12;
        int yy=auto_y+ALTURA_FONTE;if(yy+altura>y+a-30-painel_extra)yy=auto_y-altura;
        if(yy<y+80)yy=y+80;
        retangulo_arredondado(xx,yy,largura,altura,5,TEMA_SUPERFICIE2);moldura(xx,yy,largura,altura,borda);
        texto_grafico(xx+8,yy+5,"SUGESTÕES P",verde);
        for(unsigned i=0;i<sugestoes_n;i++){
            int sy=yy+26+(int)i*20;if(i==sugestao_sel)retangulo(xx+3,sy-1,largura-6,20,TEMA_DESTAQUE);
            texto_limitado(xx+8,sy,sugestoes[i],tinta,(largura-16-(sugestoes_modulo[i]?20:0))/8);
            if(sugestoes_modulo[i])texto_grafico(xx+largura-17,sy,"M",verde);
        }
    }
    retangulo(x,y+a-27,l,27,tema_variar(RGB(16,64,61)));
    if(selecionado){
        char n[12],faixa[64];numero_texto(sel_fim-sel_ini,n);copiar_texto(faixa,"Seleção: ",sizeof faixa);
        unsigned k=(unsigned)comprimento(faixa);copiar_texto(faixa+k,n,sizeof faixa-k);k=(unsigned)comprimento(faixa);copiar_texto(faixa+k," B | Ctrl+C/X/V",sizeof faixa-k);
        texto_limitado(x+12,y+a-22,faixa,tinta,(l-224)/8);
    }else texto_limitado(x+12,y+a-22,estado_editor,tinta,(l-224)/8);
    char b[12];texto_grafico(x+l-211,y+a-22,editor_e_codigo()?"P":"TXT",verde);
    texto_grafico(x+l-158,y+a-22,"Ln",muted);numero_texto(linha_real,b);texto_grafico(x+l-134,y+a-22,b,tinta);
    texto_grafico(x+l-84,y+a-22,"Col",muted);numero_texto(col_real,b);texto_grafico(x+l-52,y+a-22,b,tinta);
    if(editor_rapido)rapido_desenhar(x,y,l,a);
}
static bool numero_ler(const char **p,int32_t *n){
    while(**p==' ')(*p)++;
    bool negativo=false;if(**p=='-'||**p=='+'){negativo=**p=='-';(*p)++;}
    uint32_t v=0,lim=negativo?2147483648u:2147483647u;unsigned cont=0;
    while(**p>='0'&&**p<='9'){unsigned d=(unsigned)(**p-'0');if(v>(lim-d)/10u)return false;v=v*10+d;(*p)++;cont++;}
    if(!cont)return false;
    *n=negativo?(int32_t)(0u-v):(int32_t)v;return true;
}
static void calcular(void){
    const char *p=expressao;int32_t a,b;if(!numero_ler(&p,&a)){copiar_texto(resultado,"Expressão inválida",sizeof resultado);return;}
    while(*p==' ')p++;
    if(!*p){inteiro_texto(a,resultado);return;}
    char op=*p++;if(!numero_ler(&p,&b)){copiar_texto(resultado,"Expressão inválida",sizeof resultado);return;}
    while(*p==' ')p++;
    if(*p){copiar_texto(resultado,"Use uma operação",sizeof resultado);return;}
    int64_t r=0;
    if(op=='+')r=(int64_t)a+b;else if(op=='-')r=(int64_t)a-b;else if(op=='*')r=(int64_t)a*b;
    else if(op=='/'){if(!b){copiar_texto(resultado,"Divisão por zero",sizeof resultado);return;}if(a==(-2147483647-1)&&b==-1)r=2147483648ll;else r=a/b;}
    else{copiar_texto(resultado,"Operador inválido",sizeof resultado);return;}
    if(r>2147483647ll||r<(-2147483647ll-1)){copiar_texto(resultado,"Valor fora do limite",sizeof resultado);return;}
    inteiro_texto((int32_t)r,resultado);serial_texto("CALCULADORA: ");serial_linha(resultado);
}
static void calc_tecla(uint16_t t){
    if(t=='c'||t=='C'){exp_len=0;expressao[0]=0;copiar_texto(resultado,"0",sizeof resultado);}
    else if(t=='='||t==10)calcular();
    else if(t==8&&exp_len){expressao[--exp_len]=0;}
    else if(((t>='0'&&t<='9')||t=='+'||t=='-'||t=='*'||t=='/'||t==' ')&&exp_len+1<sizeof expressao){expressao[exp_len++]=(char)t;expressao[exp_len]=0;}
}
static const char teclas[]="789/456*123-0C=+";
static void calc_desenhar(int x,int y,int l,int a){
    retangulo(x,y,l,a,fundo);retangulo(x+12,y+10,l-24,60,TEMA_SUPERFICIE2);moldura(x+12,y+10,l-24,60,borda);
    texto_limitado(x+20,y+14,expressao,muted,(l-40)/8);texto_limitado(x+20,y+40,resultado,tinta,(l-40)/8);
    int w=(l-28)/4,h=(a-84)/4;for(int i=0;i<16;i++){char s[2]={teclas[i],0};int xx=x+12+(i%4)*w,yy=y+77+(i/4)*h;botao(xx,yy,w-4,h-4,s,(i%4==3||teclas[i]=='=')?azul:RGB(32,47,59));}
}
static char pasta_visual[CAMINHO_MAX]="/",pasta_fat[CAMINHO_MAX]="/";
static unsigned selecionado,rolagem;
static bool externo,previa,limitado_fat,previa_imagem,busca_arq;
static char busca_arq_texto[64],busca_arq_resultados[ARQ_MAX][CAMINHO_MAX];
static unsigned busca_arq_n,busca_arq_len,busca_arq_sel,busca_arq_inicio,busca_arq_visiveis;
static imagem_info imagem_atual;
static uint8_t imagem_bruta[IMAGEM_MAX_BYTES];
static uint32_t imagem_pixels[IMAGEM_MAX_PIXELS];
static unsigned tipo_fat,n_fat,rolagem_previa,max_previa,linhas_previa;
static uint32_t inicio_fat;
static entrada_fat cache_fat[128];
static char texto_previa[4097],estado_visual[160]="Selecione um arquivo ou uma pasta.";
static char caminho_previa[CAMINHO_MAX];
enum gerencia_modo {GER_FECHADO,GER_MENU,GER_PASTA,GER_TEXTO,GER_RENOMEAR,GER_EXCLUIR};
static enum gerencia_modo gerencia;
static char gerencia_alvo[CAMINHO_MAX],gerencia_nome[CAMINHO_MAX],gerencia_pasta[CAMINHO_MAX],prancheta[CAMINHO_MAX];
static bool prancheta_mover;
static unsigned gerencia_cursor;
static uint32_t gerencia_assinatura,prancheta_assinatura;

#define LINHA_LISTA 94
static void estado(const char *msg,bool log){
    copiar_texto(estado_visual,msg,sizeof estado_visual);
    if(log){serial_texto("EXPLORADOR FAT: ");serial_linha(msg);}
}
static unsigned filhos(const entrada_arquivo **lista){
    unsigned n=0;
    for(unsigned tipo=2;tipo>=1;tipo--)for(unsigned i=0;i<ARQ_MAX;i++){
        const entrada_arquivo *e=arquivos_indice(i);
        if(e&&e->tipo==tipo&&arquivos_filho(pasta_visual,e->caminho))lista[n++]=e;
    }
    return n;
}
static bool coletar_fat(const entrada_fat *e,void *ctx){
    (void)ctx;
    if(n_fat>=128){limitado_fat=true;return false;}
    unsigned pos=n_fat;
    if(e->pasta){pos=0;while(pos<n_fat&&cache_fat[pos].pasta)pos++;
        memmove(cache_fat+pos+1,cache_fat+pos,(n_fat-pos)*sizeof *cache_fat);}
    cache_fat[pos]=*e;n_fat++;return true;
}
static void atualizar_fat(void){
    n_fat=0;tipo_fat=0;inicio_fat=0;limitado_fat=false;previa=false;selecionado=rolagem=0;
    entrada_fat pasta;
    if(!fat_montar()){estado(fat_erro(),true);return;}
    tipo_fat=fat_tipo();inicio_fat=fat_inicio();
    if(!fat_abrir(pasta_fat,&pasta)||!fat_listar(&pasta,coletar_fat,0)){n_fat=0;estado(fat_erro(),true);return;}
    estado(limitado_fat?"Até 128 entradas exibidas.":"Mídia externa somente leitura.",false);
    serial_texto(tipo_fat==32?"EXPLORADOR FAT32: ":"EXPLORADOR FAT16: ");serial_linha(pasta_fat);
}
static void validar_brfs(void){
    if(!arquivos_diretorio(pasta_visual)){copiar_texto(pasta_visual,"/",sizeof pasta_visual);if(!externo)selecionado=rolagem=0;}
}
static void escolher_volume(bool fat){
    externo=fat;previa=false;busca_arq=false;gerencia=GER_FECHADO;selecionado=rolagem=0;
    if(fat)atualizar_fat();else{validar_brfs();estado("Volume interno BRFS.",false);}
}
static bool caminho_fat(char *p){
    if(selecionado>=n_fat)return false;
    if(!caminho_resolver(pasta_fat,cache_fat[selecionado].nome,p)){estado("Caminho FAT excede o limite.",true);return false;}
    return true;
}
static void explorador_subir(void){
    if(previa){previa=previa_imagem=false;estado(externo?"Mídia externa somente leitura.":"Volume interno BRFS.",false);return;}
    if(externo){caminho_resolver(pasta_fat,"..",pasta_fat);atualizar_fat();}
    else{caminho_resolver(pasta_visual,"..",pasta_visual);selecionado=rolagem=0;estado("Volume interno BRFS.",false);}
}
static bool abrir_imagem(const char *p,const uint8_t *dados,unsigned tamanho){
    if(!imagem_decodificar(dados,tamanho,imagem_pixels,IMAGEM_MAX_PIXELS,&imagem_atual)){
        estado("Imagem inválida ou formato/dimensões não suportados (até 320x240).",true);return false;
    }
    copiar_texto(caminho_previa,p,sizeof caminho_previa);
    previa=previa_imagem=true;rolagem_previa=max_previa=0;
    estado("Visualização de imagem | sem alterar o arquivo.",false);
    serial_texto("EXPLORADOR: imagem ");serial_linha(p);return true;
}
static void explorador_abrir(void){
    if(previa){previa=previa_imagem=false;return;}
    if(externo){
        char p[CAMINHO_MAX];if(!caminho_fat(p))return;
        const entrada_fat *e=&cache_fat[selecionado];
        if(e->pasta){copiar_texto(pasta_fat,p,sizeof pasta_fat);atualizar_fat();return;}
        if(app_extensao(e->nome)){estado("Aplicativo externo: use Importar, depois abra no BRFS.",true);return;}
        if(imagem_extensao(e->nome)){
            entrada_fat f;
            if(!fat_montar()||!fat_abrir(p,&f)||!fat_ler(&f,imagem_bruta,sizeof imagem_bruta)){estado(fat_erro(),true);return;}
            abrir_imagem(p,imagem_bruta,f.tamanho);return;
        }
        previa_imagem=false;
        if(!midia_fat_texto(p,texto_previa,sizeof texto_previa)){estado(midia_fat_erro(),true);return;}
        copiar_texto(caminho_previa,p,sizeof caminho_previa);previa=true;rolagem_previa=max_previa=0;
        estado("Prévia de texto | sem edição ou gravação.",false);
        serial_texto("EXPLORADOR FAT: prévia ");serial_linha(p);return;
    }
    const entrada_arquivo *lista[ARQ_MAX];unsigned n=filhos(lista);if(selecionado>=n)return;
    const entrada_arquivo *e=lista[selecionado];
    if(e->tipo==2){copiar_texto(pasta_visual,e->caminho,sizeof pasta_visual);selecionado=rolagem=0;estado("Volume interno BRFS.",false);serial_texto("EXPLORADOR: ");serial_linha(pasta_visual);}
    else if(app_extensao(e->caminho)){area_abrir(APP_TERMINAL);nativo_iniciar_arquivo(e->caminho);}
    else if(imagem_extensao(e->caminho))abrir_imagem(e->caminho,(const uint8_t*)e->dados,e->tamanho);
    else if(editor_caminho(e->caminho))area_abrir(APP_EDITOR);
    else estado("Guarde o documento atual antes de abrir outro.",false);
}
static void minusculas(char *p){for(;*p;p++)if(*p>='A'&&*p<='Z')*p=(char)(*p+('a'-'A'));}
static bool destino_fat(char *p,char *nome){
    if(selecionado>=n_fat||cache_fat[selecionado].pasta)return false;
    copiar_texto(nome,cache_fat[selecionado].nome,13);minusculas(nome);
    if(app_extensao(nome)){
        size_t n=comprimento(nome);char ext[5];copiar_texto(ext,nome+n-4,sizeof ext);nome[n-4]=0;
        for(char *c=nome;*c;c++)if(*c=='~')*c='_';
        copiar_texto(p,BRX_PASTA "/",CAMINHO_MAX);size_t k=comprimento(p);
        copiar_texto(p+k,nome,CAMINHO_MAX-k);k=comprimento(p);copiar_texto(p+k,ext,CAMINHO_MAX-k);return true;
    }
    return caminho_resolver(pasta_visual,nome,p);
}
static void explorador_importar(void){
    if(!externo||selecionado>=n_fat||cache_fat[selecionado].pasta){estado("Selecione um arquivo da mídia FAT.",true);return;}
    validar_brfs();
    char origem[CAMINHO_MAX],destino[CAMINHO_MAX],nome[13];
    if(!caminho_fat(origem)||!destino_fat(destino,nome)){estado("Caminho de destino inválido.",true);return;}
    bool ok=app_extensao(origem)?midia_fat_instalar(origem,nome):midia_fat_copiar(origem,destino);
    if(!ok){estado(midia_fat_erro(),true);return;}
    char msg[100];copiar_texto(msg,"Importado: ",sizeof msg);copiar_texto(msg+11,destino,sizeof msg-11);estado(msg,true);
}
static unsigned quantidade_visual(void){
    if(externo)return n_fat;
    const entrada_arquivo *lista[ARQ_MAX];return filhos(lista);
}
static void explorador_atualizar(void){
    if(externo)atualizar_fat();else{validar_brfs();estado("Volume interno atualizado.",false);}
}
static uint32_t assinatura_visual(const char *p){
    uint32_t h=2166136261u;
    if(!*p||!arquivos_obter(p))return 0;
    for(unsigned i=0;i<ARQ_MAX;i++){
        const entrada_arquivo *e=arquivos_indice(i);
        if(!e||!arquivos_subarvore(p,e->caminho))continue;
        for(unsigned k=0;e->caminho[k];k++)h=(h^(uint8_t)e->caminho[k])*16777619u;
        h=(h^e->tipo)*16777619u;h=(h^e->tamanho)*16777619u;
        for(unsigned k=0;k<e->tamanho;k++)h=(h^(uint8_t)e->dados[k])*16777619u;
    }
    return h?h:1;
}
static void gerencia_aviso(const char *msg){estado(msg,false);serial_texto("EXPLORADOR: ");serial_linha(msg);}
static bool reservado_visual(const char *p){
    return arquivos_subarvore(BRX_PASTA,p)||arquivos_subarvore(BRX_DADOS,p)||
           arquivos_subarvore(ELF_DADOS,p)||arquivos_subarvore(PE_DADOS,p)||app_extensao(p);
}
static const char *nome_visual(const char *p){const char *n=p;for(;*p;p++)if(*p=='/')n=p+1;return n;}
static void gerencia_abrir(void){
    if(externo||previa){gerencia_aviso("Gerenciamento disponível apenas na lista do BRFS.");return;}
    validar_brfs();gerencia=GER_MENU;
    copiar_texto(gerencia_pasta,pasta_visual,sizeof gerencia_pasta);gerencia_alvo[0]=0;
    const entrada_arquivo *lista[ARQ_MAX];unsigned n=filhos(lista);
    if(selecionado<n)copiar_texto(gerencia_alvo,lista[selecionado]->caminho,sizeof gerencia_alvo);
    gerencia_assinatura=assinatura_visual(gerencia_alvo);
}
static void gerencia_fechar(void){gerencia=GER_FECHADO;validar_brfs();}
static void selecionar_caminho(const char *p){
    const entrada_arquivo *lista[ARQ_MAX];unsigned n=filhos(lista);
    for(unsigned i=0;i<n;i++)if(!strcmp(lista[i]->caminho,p)){selecionado=i;return;}
}
static bool gerencia_destino(char *p,const char *nome){
    if(!*nome||!strcmp(nome,".")||!strcmp(nome,".."))return false;
    for(unsigned i=0;nome[i];i++)if((uint8_t)nome[i]<33||nome[i]=='/'||nome[i]=='\\'||nome[i]==':')return false;
    return arquivos_diretorio(gerencia_pasta)&&caminho_resolver(gerencia_pasta,nome,p)&&!reservado_visual(p);
}
static bool gerencia_origem(const char *p,bool mover){
    if(!*p||!arquivos_obter(p)){gerencia_aviso("Selecione um arquivo ou pasta existente.");return false;}
    if(reservado_visual(p)){gerencia_aviso("Operação indisponível para arquivos ou pastas do sistema.");return false;}
    if(mover&&brsh_pasta_em_uso(p)){gerencia_aviso("Saia da pasta atual do terminal antes de movê-la.");return false;}
    return true;
}
static void gerencia_status(const char *acao,const char *p){
    char msg[160];copiar_texto(msg,acao,sizeof msg);unsigned n=(unsigned)comprimento(msg);
    copiar_texto(msg+n,p,sizeof msg-n);estado(msg,false);
    serial_texto("EXPLORADOR: ");serial_linha(msg);
}
static bool gerencia_transferir(const char *origem,const char *destino,bool mover){
    if(!gerencia_origem(origem,mover))return false;
    if(!editor_pode_mover(mover?origem:0,destino)){gerencia_aviso("Guarde o documento atual ou escolha outro destino.");return false;}
    if(!(mover?arquivos_mover(origem,destino):arquivos_copiar(origem,destino))){gerencia_aviso(arquivos_erro());return false;}
    editor_atualizar_mudanca(mover?origem:0,destino);
    gerencia_status(mover?"Movido: ":"Copiado: ",destino);selecionar_caminho(destino);return true;
}
static void gerencia_colar(void){
    if(prancheta[0]&&assinatura_visual(prancheta)!=prancheta_assinatura){gerencia_aviso("Item alterado desde a seleção. Copie ou recorte novamente.");return;}
    if(!prancheta[0]){gerencia_aviso("Nenhum item copiado ou recortado.");return;}
    char destino[CAMINHO_MAX];
    if(!gerencia_destino(destino,nome_visual(prancheta))){gerencia_aviso("Destino indisponível ou protegido.");return;}
    if(gerencia_transferir(prancheta,destino,prancheta_mover)){
        if(prancheta_mover)prancheta[0]=0;
        gerencia_fechar();
    }
}
static void gerencia_confirmar_nome(void){
    char destino[CAMINHO_MAX];
    if(!gerencia_destino(destino,gerencia_nome)){gerencia_aviso("Nome inválido, longo ou reservado.");return;}
    if(arquivos_obter(destino)){estado("Nome já existe; nenhuma sobrescrita.",false);return;}
    if(gerencia==GER_RENOMEAR){
        if(assinatura_visual(gerencia_alvo)!=gerencia_assinatura){gerencia_aviso("Item alterado. Reabra o painel.");return;}
        if(!gerencia_transferir(gerencia_alvo,destino,true))return;
    }
    else{
        if(gerencia==GER_TEXTO&&!editor_pode_mover(0,destino)){gerencia_aviso("Guarde o documento atual antes de criar.");return;}
        bool ok=gerencia==GER_PASTA?arquivos_criar_pasta(destino):arquivos_gravar(destino,"",0);
        if(!ok){gerencia_aviso(arquivos_erro());return;}
        if(gerencia==GER_TEXTO)editor_atualizar_mudanca(0,destino);
        gerencia_status(gerencia==GER_PASTA?"Pasta criada: ":"Arquivo criado: ",destino);selecionar_caminho(destino);
    }
    gerencia_fechar();
}
static void gerencia_excluir(void){
    if(assinatura_visual(gerencia_alvo)!=gerencia_assinatura){gerencia_aviso("Item alterado. Reabra o painel.");return;}
    if(!gerencia_origem(gerencia_alvo,true))return;
    if(editor_arquivo_em_uso(gerencia_alvo)){
        gerencia_aviso("Feche a aba do documento antes de excluir.");return;
    }
    if(!arquivos_apagar(gerencia_alvo)){gerencia_aviso(arquivos_erro());return;}
    if(prancheta[0]&&arquivos_subarvore(gerencia_alvo,prancheta))prancheta[0]=0;
    gerencia_status("Removido: ",gerencia_alvo);gerencia_fechar();
}
static void gerencia_acao(uint16_t t){
    if(t=='n'||t=='N'||t=='t'||t=='T'){
        gerencia=(t=='n'||t=='N')?GER_PASTA:GER_TEXTO;
        gerencia_nome[0]=0;gerencia_cursor=0;return;
    }
    if(t=='r'||t=='R'||t==TECLA_DELETE||t=='c'||t=='C'||t=='m'||t=='M'){
        bool mover=t!='c'&&t!='C';
        if(assinatura_visual(gerencia_alvo)!=gerencia_assinatura){gerencia_aviso("Item alterado. Reabra o painel.");return;}
        if(!gerencia_origem(gerencia_alvo,mover))return;
        if(t=='r'||t=='R'){
            gerencia=GER_RENOMEAR;copiar_texto(gerencia_nome,nome_visual(gerencia_alvo),sizeof gerencia_nome);
            gerencia_cursor=(unsigned)comprimento(gerencia_nome);return;
        }
        if(t==TECLA_DELETE){gerencia=GER_EXCLUIR;return;}
        const entrada_arquivo *e=arquivos_obter(gerencia_alvo);
        if(!mover&&e->tipo!=1){gerencia_aviso("Cópia disponível apenas para arquivos.");return;}
        copiar_texto(prancheta,gerencia_alvo,sizeof prancheta);prancheta_mover=mover;prancheta_assinatura=gerencia_assinatura;
        gerencia_aviso(mover?"Item recortado. Entre na pasta de destino e use Colar.":"Arquivo copiado. Entre na pasta de destino e use Colar.");gerencia_fechar();return;
    }
    if(t=='p'||t=='P')gerencia_colar();
}
static void gerencia_tecla(uint16_t t){
    if(t==TECLA_ESC||t==TECLA_F7){gerencia_fechar();return;}
    if(gerencia==GER_MENU){gerencia_acao(t);return;}
    if(gerencia==GER_EXCLUIR){
        if(t=='s'||t=='S')gerencia_excluir();
        else if(t=='n'||t=='N')gerencia_fechar();
        return;
    }
    if(t==10){gerencia_confirmar_nome();return;}
    unsigned n=(unsigned)comprimento(gerencia_nome);
    if(t==TECLA_ESQUERDA&&gerencia_cursor)gerencia_cursor--;
    else if(t==TECLA_DIREITA&&gerencia_cursor<n)gerencia_cursor++;
    else if(t==TECLA_HOME)gerencia_cursor=0;
    else if(t==TECLA_END)gerencia_cursor=n;
    else if(t==8&&gerencia_cursor){memmove(gerencia_nome+gerencia_cursor-1,gerencia_nome+gerencia_cursor,n-gerencia_cursor+1);gerencia_cursor--;}
    else if(t==TECLA_DELETE&&gerencia_cursor<n)memmove(gerencia_nome+gerencia_cursor,gerencia_nome+gerencia_cursor+1,n-gerencia_cursor);
    else if(t>=33&&t<=126&&t!='/'&&t!='\\'&&t!=':'&&n+1<sizeof gerencia_nome){
        memmove(gerencia_nome+gerencia_cursor+1,gerencia_nome+gerencia_cursor,n-gerencia_cursor+1);
        gerencia_nome[gerencia_cursor++]=(char)t;
    }
}
static void busca_arq_atualizar(void){
    busca_arq_n=0;
    for(unsigned i=0;i<ARQ_MAX;i++){
        const entrada_arquivo *e=arquivos_indice(i);
        if(!e||!busca_arq_len||!rapido_combina(e->caminho,busca_arq_texto))continue;
        unsigned j=busca_arq_n++;
        while(j&&strcmp(busca_arq_resultados[j-1],e->caminho)>0){copiar_texto(busca_arq_resultados[j],busca_arq_resultados[j-1],CAMINHO_MAX);j--;}
        copiar_texto(busca_arq_resultados[j],e->caminho,CAMINHO_MAX);
    }
    if(!busca_arq_n){busca_arq_sel=busca_arq_inicio=0;return;}
    if(busca_arq_sel>=busca_arq_n)busca_arq_sel=busca_arq_n-1;
    if(busca_arq_sel<busca_arq_inicio)busca_arq_inicio=busca_arq_sel;
    if(busca_arq_visiveis&&busca_arq_sel>=busca_arq_inicio+busca_arq_visiveis)busca_arq_inicio=busca_arq_sel-busca_arq_visiveis+1;
}
static void busca_arq_abrir(void){
    if(externo||previa){estado("Busca disponível no volume interno BRFS, fora da prévia.",false);return;}
    busca_arq=true;busca_arq_texto[0]=0;busca_arq_len=busca_arq_sel=busca_arq_inicio=busca_arq_n=0;
    estado("Digite parte de um nome ou caminho.",false);serial_linha("EXPLORADOR: busca aberta");
}
static void busca_arq_revelar(void){
    if(busca_arq_sel>=busca_arq_n)return;
    char alvo[CAMINHO_MAX],pai[CAMINHO_MAX];copiar_texto(alvo,busca_arq_resultados[busca_arq_sel],sizeof alvo);
    if(!arquivos_obter(alvo)||!caminho_resolver(alvo,"..",pai)||!arquivos_diretorio(pai)){
        estado("Resultado não existe mais; atualize a busca.",true);busca_arq_atualizar();return;
    }
    copiar_texto(pasta_visual,pai,sizeof pasta_visual);busca_arq=false;selecionado=rolagem=0;
    const entrada_arquivo *lista[ARQ_MAX];unsigned n=filhos(lista);
    for(unsigned i=0;i<n;i++)if(!strcmp(lista[i]->caminho,alvo)){selecionado=i;break;}
    estado("Resultado selecionado. Enter abre; F7 mostra ações.",false);serial_texto("EXPLORADOR: localizado ");serial_linha(alvo);
}
static bool extensao_para_web(const char *p){
    static const char *ext[]={".html",".htm",".txt",".md",".json",".lp",".brsh"};
    unsigned n=(unsigned)comprimento(p);
    if(imagem_extensao(p))return true;
    for(unsigned i=0;i<sizeof ext/sizeof *ext;i++){
        unsigned k=(unsigned)comprimento(ext[i]);if(n>=k&&iguais_sem_caixa(p+n-k,ext[i]))return true;
    }return false;
}
static const entrada_arquivo *explorador_web_alvo(void){
    if(externo||gerencia!=GER_FECHADO)return 0;
    const entrada_arquivo *e=0;
    if(busca_arq){if(busca_arq_sel<busca_arq_n)e=arquivos_obter(busca_arq_resultados[busca_arq_sel]);}
    else if(previa)e=arquivos_obter(caminho_previa);
    else{const entrada_arquivo *lista[ARQ_MAX];unsigned n=filhos(lista);if(selecionado<n)e=lista[selecionado];}
    return e&&e->tipo==1&&extensao_para_web(e->caminho)?e:0;
}
static void explorador_abrir_web(void){
    const entrada_arquivo *e=explorador_web_alvo();
    if(!e){estado("Selecione HTML, texto/JSON ou imagem interna BRFS.",false);return;}
    char alvo[CAMINHO_MAX+6];copiar_texto(alvo,"brfs:",sizeof alvo);
    copiar_texto(alvo+5,e->caminho,sizeof alvo-5);
    if(navegador_ir(alvo,false)){serial_linha("EXPLORADOR: aberto no Furya Web");}
    else estado("Documento não pôde ser aberto no navegador.",false);
}
static void busca_arq_tecla(uint16_t t){
    if(t==TECLA_CTRL_ENTER){explorador_abrir_web();return;}
    if(t==TECLA_CTRL_SHIFT_C){if(busca_arq_sel<busca_arq_n&&clipboard_gravar(busca_arq_resultados[busca_arq_sel],comprimento(busca_arq_resultados[busca_arq_sel])))serial_linha("EXPLORADOR: caminho copiado");return;}
    if(t==TECLA_ESC||t==TECLA_CTRL_F){busca_arq=false;estado("Volume interno BRFS.",false);return;}
    if(t==10){busca_arq_revelar();return;}
    if(t==TECLA_CIMA&&busca_arq_sel)busca_arq_sel--;
    else if(t==TECLA_BAIXO&&busca_arq_sel+1<busca_arq_n)busca_arq_sel++;
    else if(t==TECLA_HOME)busca_arq_sel=0;
    else if(t==TECLA_END&&busca_arq_n)busca_arq_sel=busca_arq_n-1;
    else if(t==8&&busca_arq_len){busca_arq_texto[--busca_arq_len]=0;busca_arq_sel=busca_arq_inicio=0;busca_arq_atualizar();}
    else if(t>=32&&t<256&&busca_arq_len+1<sizeof busca_arq_texto){busca_arq_texto[busca_arq_len++]=(char)t;busca_arq_texto[busca_arq_len]=0;busca_arq_sel=busca_arq_inicio=0;busca_arq_atualizar();}
    else if(t==TECLA_F5)busca_arq_atualizar();
    if(busca_arq_sel<busca_arq_inicio)busca_arq_inicio=busca_arq_sel;
    if(busca_arq_visiveis&&busca_arq_sel>=busca_arq_inicio+busca_arq_visiveis)busca_arq_inicio=busca_arq_sel-busca_arq_visiveis+1;
}
static void explorador_tecla(uint16_t t){
    if(gerencia!=GER_FECHADO){gerencia_tecla(t);return;}
    if(busca_arq){busca_arq_tecla(t);return;}
    if(t==TECLA_CTRL_F){busca_arq_abrir();return;}
    if(t==TECLA_CTRL_ENTER){explorador_abrir_web();return;}
    if(t==TECLA_CTRL_SHIFT_C&&!externo&&!previa){
        const entrada_arquivo *lista[ARQ_MAX];unsigned n=filhos(lista);
        if(selecionado<n&&clipboard_gravar(lista[selecionado]->caminho,comprimento(lista[selecionado]->caminho))){estado("Caminho copiado para a sessão.",false);serial_linha("EXPLORADOR: caminho copiado");}
        return;
    }
    if(t==TECLA_F7){gerencia_abrir();return;}
    if(t==9){escolher_volume(!externo);return;}
    if(t==TECLA_F5){explorador_atualizar();return;}
    if(t==TECLA_F6){explorador_importar();return;}
    if(t==8||(t==TECLA_ESC&&previa)){explorador_subir();return;}
    if(previa){
        if(previa_imagem){if(t==10)explorador_abrir();return;}
        if(t==TECLA_CIMA&&rolagem_previa)rolagem_previa--;
        else if(t==TECLA_BAIXO&&rolagem_previa<max_previa)rolagem_previa++;
        else if(t==TECLA_PGUP)rolagem_previa=rolagem_previa>linhas_previa?rolagem_previa-linhas_previa:0;
        else if(t==TECLA_PGDN){rolagem_previa+=linhas_previa;if(rolagem_previa>max_previa)rolagem_previa=max_previa;}
        else if(t==TECLA_HOME)rolagem_previa=0;
        else if(t==TECLA_END)rolagem_previa=max_previa;
        else if(t==10)explorador_abrir();
        return;
    }
    unsigned n=quantidade_visual();
    if(t==TECLA_CIMA&&selecionado)selecionado--;
    else if(t==TECLA_BAIXO&&selecionado+1<n)selecionado++;
    else if(t==TECLA_HOME)selecionado=0;
    else if(t==TECLA_END)selecionado=n?n-1:0;
    else if(t==10)explorador_abrir();
}
static int linhas_explorador(int a){int n=(a-157)/26;return n>0?n:1;}
static void botao_explorador(int x,int y,int l,const char *s,bool ativo){
    retangulo_arredondado(x,y,l,30,5,ativo?RGB(30,113,125):TEMA_SUPERFICIE2);
    texto_grafico(x+7,y+6,s,ativo?RGB(255,255,255):muted);
}
static void previa_desenhar(int x,int y,int l,int a){
    retangulo_arredondado(x+10,y+75,l-20,a-140,6,TEMA_SUPERFICIE);
    texto_limitado(x+20,y+82,caminho_previa,azul,(l-40)/8);
    retangulo(x+20,y+105,l-40,1,borda);
    if(previa_imagem){
        int w=(int)imagem_atual.largura,h=(int)imagem_atual.altura;
        int maxw=l-52,maxh=a-210;
        if(w<=0||h<=0||maxw<=0||maxh<=0)return;
        int dw=maxw,dh=dw*h/w;if(dh>maxh){dh=maxh;dw=dh*w/h;}
        if(dw<=0||dh<=0)return;
        int xx=x+(l-dw)/2,yy=y+116+(maxh-dh)/2;
        retangulo_arredondado(xx-4,yy-4,dw+8,dh+8,4,TEMA_BORDA);
        if(imagem_atual.bits==8)video_imagem_suave(xx,yy,dw,dh,imagem_pixels,(unsigned)w,(unsigned)h);
        else for(int j=0;j<dh;j++)for(int k=0;k<dw;k++)
            pixel(xx+k,yy+j,imagem_pixels[(j*h/dh)*w+(k*w/dw)]);
        char b[12],c[12];numero_texto(imagem_atual.largura,b);numero_texto(imagem_atual.altura,c);
        int by=y+a-87;texto_grafico(x+20,by,imagem_atual.tipo==IMAGEM_BMP?(imagem_atual.bits==8?"BMP / 8 BITS":"BMP / RGB"):"PPM / RGB",azul);
        texto_grafico(x+144,by,b,tinta);texto_grafico(x+184,by,"x",muted);texto_grafico(x+200,by,c,tinta);
        return;
    }
    unsigned col=(unsigned)((l-40)/8),vis=(unsigned)((a-180)/ALTURA_FONTE);if(!col||!vis)return;
    linhas_previa=vis;
    for(int fase=0;fase<2;fase++){
        const char *p=texto_previa;unsigned linha=0,c=0;
        while(*p){
            if(*p=='\r'){p++;continue;}
            if(*p=='\n'){p++;linha++;c=0;continue;}
            if(c>=col){linha++;c=0;}
            uint8_t ch=*p=='\t'?(p++,' '):ler_grafema(&p);
            if(fase==1&&linha>=rolagem_previa&&linha-rolagem_previa<vis)
                caractere_grafico(x+20+(int)c*8,y+113+(int)(linha-rolagem_previa)*ALTURA_FONTE,ch,tinta);
            c++;
        }
        if(fase==0){max_previa=linha+1>vis?linha+1-vis:0;if(rolagem_previa>max_previa)rolagem_previa=max_previa;}
    }
    if(!texto_previa[0])texto_grafico(x+20,y+113,"Arquivo vazio.",muted);
}
static void gerencia_desenhar(int x,int y,int l,int a){
    const int bx=x+16,by=y+77,w=l-32;
    retangulo_arredondado(bx,by,w,a-145,8,TEMA_SUPERFICIE);
    texto_grafico(bx+16,by+12,"GERENCIAR ARQUIVOS",verde);
    botao_explorador(bx+w-100,by+6,84,"Fechar",true);
    texto_limitado(bx+16,by+40,gerencia_pasta,muted,(w-32)/8);
    if(gerencia==GER_MENU){
        texto_limitado(bx+16,by+64,gerencia_alvo[0]?gerencia_alvo:"Nenhum item selecionado",tinta,(w-32)/8);
        const char *b[]={"N   Nova pasta","T   Novo texto","C   Copiar","M   Recortar","P   Colar","R   Renomear","Del Excluir"};
        for(unsigned i=0;i<7;i++){
            bool ativo=i<2||(i==4?prancheta[0]!=0:gerencia_alvo[0]!=0);
            botao_explorador(bx+16+(int)(i%2)*260,by+91+(int)(i/2)*38,246,b[i],ativo);
        }
        texto_limitado(bx+16,by+249,prancheta[0]?prancheta:"Prancheta vazia",muted,(w-32)/8);
    }else if(gerencia==GER_EXCLUIR){
        texto_grafico(bx+16,by+75,"Excluir este item permanentemente?",RGB(248,125,136));
        texto_limitado(bx+16,by+108,gerencia_alvo,tinta,(w-32)/8);
        texto_grafico(bx+16,by+144,"Pastas não vazias não podem ser removidas.",muted);
        botao_explorador(bx+16,by+184,180,"S   Confirmar",true);
        botao_explorador(bx+208,by+184,160,"N   Cancelar",false);
    }else{
        texto_grafico(bx+16,by+75,gerencia==GER_PASTA?"Nome da nova pasta":gerencia==GER_TEXTO?"Nome do novo arquivo de texto":"Novo nome",tinta);
        int fw=w-32;retangulo_arredondado(bx+16,by+108,fw,34,5,TEMA_FUNDO);moldura(bx+16,by+108,fw,34,verde);
        unsigned col=(unsigned)((fw-16)/8),desloc=gerencia_cursor>=col?gerencia_cursor-col+1:0;
        texto_limitado(bx+24,by+115,gerencia_nome+desloc,tinta,(int)col);
        retangulo(bx+24+(int)(gerencia_cursor-desloc)*8,by+135,7,1,verde);
        botao_explorador(bx+16,by+164,180,"Enter   Confirmar",true);
        botao_explorador(bx+208,by+164,160,"Esc   Cancelar",false);
    }
}
static void busca_arq_desenhar(int x,int y,int l,int a){
    retangulo(x,y,l,a,fundo);retangulo(x,y,l,43,TEMA_SUPERFICIE);
    texto_grafico(x+16,y+12,"BUSCAR NO VOLUME BRFS",verde);
    botao_explorador(x+l-90,y+6,80,"Fechar",true);
    retangulo_arredondado(x+12,y+53,l-24,28,5,TEMA_SUPERFICIE2);moldura(x+12,y+53,l-24,28,verde);
    texto_limitado(x+20,y+59,busca_arq_len?busca_arq_texto:"Nome ou caminho",busca_arq_len?tinta:muted,(l-40)/8);
    busca_arq_visiveis=(unsigned)(a>145?(a-145)/26:1);if(busca_arq_sel>=busca_arq_inicio+busca_arq_visiveis)busca_arq_inicio=busca_arq_sel-busca_arq_visiveis+1;
    for(unsigned i=busca_arq_inicio;i<busca_arq_n&&i<busca_arq_inicio+busca_arq_visiveis;i++){
        int yy=y+94+(int)(i-busca_arq_inicio)*26;const entrada_arquivo *e=arquivos_obter(busca_arq_resultados[i]);
        retangulo_arredondado(x+10,yy,l-20,24,4,i==busca_arq_sel?TEMA_DESTAQUE:TEMA_SUPERFICIE);
        texto_grafico(x+17,yy+3,e&&e->tipo==2?"PASTA":"ARQ",e&&e->tipo==2?RGB(235,190,96):azul);
        texto_limitado(x+76,yy+3,busca_arq_resultados[i],tinta,(l-90)/8);
    }
    if(!busca_arq_n)texto_grafico(x+16,y+104,busca_arq_len?"Nenhum resultado":"Digite para pesquisar.",muted);
    retangulo(x,y+a-48,l,48,TEMA_SUPERFICIE);
    char n[12];numero_texto(busca_arq_n,n);texto_grafico(x+16,y+a-44,"Resultados:",muted);texto_grafico(x+115,y+a-44,n,verde);
    texto_limitado(x+16,y+a-23,"Enter: revelar | Ctrl+Enter: Web | F5: atualizar | Esc: fechar",muted,(l-32)/8);
}
static void explorador_desenhar(int x,int y,int l,int a){
    validar_brfs();
    if(busca_arq){busca_arq_desenhar(x,y,l,a);return;}
    const entrada_arquivo *lista[ARQ_MAX];unsigned n=externo?n_fat:filhos(lista),visiveis=(unsigned)linhas_explorador(a);
    if(selecionado>=n)selecionado=n?n-1:0;
    if(selecionado<rolagem)rolagem=selecionado;
    if(selecionado>=rolagem+visiveis)rolagem=selecionado-visiveis+1;
    retangulo(x,y,l,a,fundo);retangulo(x,y,l,43,TEMA_SUPERFICIE);
    botao_explorador(x+8,y+6,76,"Subir",true);botao_explorador(x+92,y+6,76,previa?"Voltar":"Abrir",n>0);
    botao_explorador(x+176,y+6,64,"BRFS",!externo);botao_explorador(x+248,y+6,64,"FAT",externo);
    botao_explorador(x+320,y+6,112,"Importar F6",externo&&n&& !cache_fat[selecionado].pasta);
    botao_explorador(x+440,y+6,120,"Atualizar F5",true);
    botao_explorador(x+568,y+6,102,"Ações F7",!externo&&!previa);
    retangulo_arredondado(x+10,y+47,l-20,24,5,TEMA_SUPERFICIE2);
    texto_grafico(x+17,y+50,externo?(tipo_fat==32?"FAT32":tipo_fat==16?"FAT16":"FAT"):"BRFS",azul);
    texto_limitado(x+76,y+50,externo?pasta_fat:pasta_visual,tinta,(l-224)/8);
    if(!externo&&!previa&&gerencia==GER_FECHADO){retangulo_arredondado(x+l-139,y+48,127,22,4,TEMA_DESTAQUE);texto_grafico(x+l-132,y+49,"Buscar Ctrl+F",verde);}
    if(gerencia!=GER_FECHADO)gerencia_desenhar(x,y,l,a);
    else if(previa)previa_desenhar(x,y,l,a);
    else{
        texto_grafico(x+16,y+75,"NOME",muted);texto_grafico(x+l-100,y+75,"TAMANHO",muted);
        for(unsigned i=rolagem;i<n&&i<rolagem+visiveis;i++){
            int yy=y+LINHA_LISTA+(int)(i-rolagem)*26;
            bool pasta;const char *nome;uint32_t tam;
            if(externo){pasta=cache_fat[i].pasta;nome=cache_fat[i].nome;tam=cache_fat[i].tamanho;}
            else{const entrada_arquivo *e=lista[i];pasta=e->tipo==2;nome=e->caminho+comprimento(pasta_visual);if(*nome=='/')nome++;tam=e->tamanho;}
            bool app=!pasta&&app_extensao(nome),imagem=!pasta&&imagem_extensao(nome);
            retangulo_arredondado(x+10,yy,l-20,24,4,i==selecionado?TEMA_DESTAQUE:TEMA_SUPERFICIE);
            uint32_t cor=pasta?RGB(235,190,96):app?RGB(177,155,242):imagem?verde:azul;
            retangulo_arredondado(x+18,yy+5,16,14,3,cor);
            if(pasta)retangulo(x+19,yy+3,8,4,cor);else retangulo(x+21,yy+8,10,2,RGB(255,255,255));
            texto_grafico(x+42,yy+3,pasta?"PASTA":app?"APP":imagem?"IMG":"ARQ",cor);
            texto_limitado(x+103,yy+3,nome,tinta,(l-210)/8);
            if(!pasta){char b[12];numero_texto(tam,b);texto_grafico(x+l-92,yy+3,b,tinta);texto_grafico(x+l-29,yy+3,"B",muted);}
        }
        if(!n)texto_limitado(x+16,y+105,externo&&!tipo_fat?"Nenhuma mídia FAT acessível.":"Pasta vazia ou indisponível.",muted,(l-32)/8);
    }
    retangulo(x,y+a-60,l,60,TEMA_SUPERFICIE);
    char faixa[100],b[12];
    if(externo){
        char destino[CAMINHO_MAX],nome[13];
        if(tipo_fat&&destino_fat(destino,nome)){
            copiar_texto(faixa,"Importar para BRFS: ",sizeof faixa);
            copiar_texto(faixa+20,destino,sizeof faixa-20);
        }else copiar_texto(faixa,inicio_fat?"Partição MBR | somente leitura":"Mídia FAT | somente leitura",sizeof faixa);
    }else{
        copiar_texto(faixa,arquivos_versao()==3?"BRFS3 | ":arquivos_versao()==2?"BRFS2 | ":"BRFS1 | ",sizeof faixa);
        size_t pos=comprimento(faixa);numero_texto(arquivos_entradas_usadas(),b);copiar_texto(faixa+pos,b,sizeof faixa-pos);
        pos=comprimento(faixa);copiar_texto(faixa+pos,"/",sizeof faixa-pos);pos=comprimento(faixa);
        numero_texto(arquivos_entradas_limite(),b);copiar_texto(faixa+pos,b,sizeof faixa-pos);pos=comprimento(faixa);
        copiar_texto(faixa+pos,arquivos_persistentes()?" entradas | Disco persistente":" entradas | Sem gravação persistente",sizeof faixa-pos);
    }
    bool web_botao=l>=740&&explorador_web_alvo()!=0;
    int largura_rodape=l-24-(web_botao?135:0);
    texto_limitado(x+12,y+a-57,faixa,azul,largura_rodape/8);
    texto_limitado(x+12,y+a-38,estado_visual,tinta,largura_rodape/8);
    if(web_botao)botao_explorador(x+l-132,y+a-54,122,"Abrir Web",true);
    texto_limitado(x+12,y+a-19,gerencia!=GER_FECHADO?"F7/Esc: fechar | sem sobrescrita":previa?(previa_imagem?"Enter/Esc: voltar | Imagem somente leitura":"Setas/PgUp/PgDn: rolar | Esc: voltar"):"Ctrl+F: buscar | Tab: volume | Enter: abrir | Ctrl+Enter: Web",(uint32_t)muted,(l-24)/8);
}
static void explorador_clicar(int x,int y,int l,int a){
    if(!busca_arq&&l>=740&&x>=l-132&&x<l-10&&y>=a-54&&y<a-24&&explorador_web_alvo()){explorador_abrir_web();return;}
    if(busca_arq){
        if(y>=6&&y<36&&x>=l-90){busca_arq=false;estado("Volume interno BRFS.",false);}
        else if(y>=94&&y<94+(int)busca_arq_visiveis*26&&y<a-48){
            unsigned i=busca_arq_inicio+(unsigned)(y-94)/26;
            if(i<busca_arq_n){if(busca_arq_sel==i)busca_arq_revelar();else busca_arq_sel=i;}
        }
        return;
    }
    if(gerencia!=GER_FECHADO){
        int rx=x-16,ry=y-77,w=l-32;
        if((ry>=6&&ry<36&&rx>=w-100&&rx<w-16)||(y>=6&&y<36&&x>=568)){gerencia_fechar();return;}
        if(gerencia==GER_MENU&&ry>=91&&ry<91+4*38){
            unsigned linha=(unsigned)(ry-91)/38,col=rx>=276?1u:0u,i=linha*2+col;
            static const uint16_t acoes[]={'n','t','c','m','p','r',TECLA_DELETE};
            if(i<sizeof acoes/sizeof *acoes&&rx>=16&&rx<522&&(ry-91)%38<30)gerencia_acao(acoes[i]);
        }else if(gerencia==GER_EXCLUIR&&ry>=184&&ry<214){
            if(rx>=16&&rx<196)gerencia_excluir();else if(rx>=208&&rx<368)gerencia_fechar();
        }else if(gerencia!=GER_MENU&&gerencia!=GER_EXCLUIR&&ry>=164&&ry<194){
            if(rx>=16&&rx<196)gerencia_confirmar_nome();else if(rx>=208&&rx<368)gerencia_fechar();
        }
        return;
    }
    if(y>=6&&y<36){
        if(x>=8&&x<84)explorador_subir();else if(x>=92&&x<168)explorador_abrir();
        else if(x>=176&&x<240)escolher_volume(false);else if(x>=248&&x<312)escolher_volume(true);
        else if(x>=320&&x<432&&externo)explorador_importar();else if(x>=440&&x<560)explorador_atualizar();else if(x>=568&&x<670)gerencia_abrir();
        return;
    }
    if(!previa&&!externo&&y>=47&&y<71&&x>=l-139){busca_arq_abrir();return;}
    if(!previa&&y>=LINHA_LISTA&&y<LINHA_LISTA+26*linhas_explorador(a)){
        unsigned n=quantidade_visual(),i=rolagem+(unsigned)(y-LINHA_LISTA)/26;
        if(i<n){if(selecionado==i)explorador_abrir();else selecionado=i;}
    }
}
static void indicador(int x,int y,int l,const char *rotulo,uint32_t valor,const char *unidade){
    char b[12];numero_texto(valor,b);texto_grafico(x,y,rotulo,muted);texto_grafico(x+l-116,y,b,tinta);texto_grafico(x+l-28,y,unidade,tinta);
}
void monitor_atualizar(void){monitor_pulsos=relogio_pulsos();}
static bool monitor_p;static unsigned monitor_inicio,monitor_total,monitor_visiveis;
static void monitor_aba(bool p){
    monitor_p=p;monitor_inicio=0;
    serial_linha(p?"MONITOR: Linguagem P":"MONITOR: Nativos");area_sujar();
}
static void monitor_tecla(uint16_t t){
    if(t=='1')monitor_aba(false);
    else if(t=='2')monitor_aba(true);
    else if(t==9)monitor_aba(!monitor_p);
    else if(t==TECLA_CIMA&&monitor_inicio)monitor_inicio--;
    else if(t==TECLA_BAIXO&&monitor_inicio+monitor_visiveis<monitor_total)monitor_inicio++;
    else if(t==TECLA_HOME)monitor_inicio=0;
    else if(t==TECLA_END)monitor_inicio=monitor_total>monitor_visiveis?monitor_total-monitor_visiveis:0;
    else if(t==TECLA_PGUP)monitor_inicio=monitor_inicio>monitor_visiveis?monitor_inicio-monitor_visiveis:0;
    else if(t==TECLA_PGDN&&monitor_inicio+monitor_visiveis<monitor_total)monitor_inicio+=monitor_visiveis;
}
static void monitor_desenhar(int x,int y,int l,int a){
    retangulo(x,y,l,a,fundo);texto_grafico(x+16,y+12,"RECURSOS DO FURYA",azul);
    int metade=(l-48)/2;
    indicador(x+16,y+38,metade,"RAM informada",memoria_ram_kib(),"KiB");
    indicador(x+16,y+61,metade,"Heap utilizado",memoria_usada(),"B");
    indicador(x+16,y+84,metade,"Heap livre",memoria_livre(),"B");
    int heap=(int)((memoria_usada()*(uint32_t)metade)/CAPACIDADE_HEAP);
    if(heap>metade)heap=metade;
    retangulo_arredondado(x+16,y+108,metade,9,4,TEMA_SUPERFICIE2);
    if(heap>0)retangulo_arredondado(x+16,y+108,heap,9,4,verde);
    int xx=x+metade+32;
    indicador(xx,y+38,metade,"Tempo",monitor_pulsos/FREQUENCIA_RELOGIO,"s");
    indicador(xx,y+61,metade,"Núcleo tarefas",tarefas_quantidade(),"");
    indicador(xx,y+84,metade,"Apps ativos",programas_ativos()+nativos_ativos(),"");
    uint32_t total=paginacao_quadros_total(),livres=paginacao_quadros_livres();
    int memoria=total?(int)(((total>=livres?total-livres:0)*(uint32_t)metade)/total):0;
    if(memoria>metade)memoria=metade;
    if(!memoria&&total>livres)memoria=1;
    retangulo_arredondado(xx,y+108,metade,9,4,TEMA_SUPERFICIE2);
    if(memoria>0)retangulo_arredondado(xx,y+108,memoria,9,4,TEMA_AZUL);
    texto_limitado(xx,y+119,"Quadros físicos ocupados",muted,metade/8);
    retangulo(x+16,y+145,l-32,1,borda);
    retangulo_arredondado(x+16,y+152,164,27,5,monitor_p?TEMA_SUPERFICIE2:TEMA_DESTAQUE);
    texto_grafico(x+24,y+158,"1 Nativos x86",monitor_p?muted:verde);
    retangulo_arredondado(x+188,y+152,164,27,5,monitor_p?TEMA_DESTAQUE:TEMA_SUPERFICIE2);
    texto_grafico(x+196,y+158,"2 Linguagem P",monitor_p?verde:muted);
    if(l>=520){
        char nr[12];numero_texto(monitor_p?programas_ativos():nativos_ativos(),nr);texto_grafico(x+l-156,y+158,"Ativos:",muted);texto_grafico(x+l-84,y+158,nr,verde);
    }
    if(monitor_p){
        texto_grafico(x+16,y+186,"PID",muted);texto_grafico(x+80,y+186,"ESTADO",muted);
        texto_grafico(x+192,y+186,"PROGRAMA",muted);texto_grafico(x+l-176,y+186,"PASSOS",muted);
        texto_grafico(x+l-74,y+186,"RETORNO",muted);
    }else texto_limitado(x+16,y+186,"PID     ESTADO        PROGRAMA          FATIAS    SYS         IPC    PPID",muted,(l-32)/8);
    const char *en[]={"Livre","Pronto","Executando","Finalizado","Falhou","Parado","Dormindo"};
    const char *ep[]={"Livre","Executando","Finalizado","Falhou","Parado"};
    monitor_total=0;
    for(unsigned i=0;i<(monitor_p?PROG_MAX:NATIVOS_MAX);i++){
        if(monitor_p){const info_programa *p=programa_info(i);if(p&&p->estado!=PROG_LIVRE)monitor_total++;}
        else if(nativo_info(i))monitor_total++;
    }
    int linhas=(a-48-207)/25;monitor_visiveis=linhas>0?(unsigned)linhas:0;
    if(monitor_inicio>monitor_total||monitor_inicio+monitor_visiveis>monitor_total)monitor_inicio=monitor_total>monitor_visiveis?monitor_total-monitor_visiveis:0;
    unsigned ordem=0,linha=0;
    for(unsigned i=0;i<(monitor_p?PROG_MAX:NATIVOS_MAX)&&linha<monitor_visiveis;i++){
        const info_programa *p=monitor_p?programa_info(i):0;const info_nativo *n=monitor_p?0:nativo_info(i);
        if(monitor_p?(!p||p->estado==PROG_LIVRE):!n)continue;
        if(ordem++<monitor_inicio)continue;
        int yy=y+207+(int)linha++*25;char b[12];
        retangulo(x+12,yy,l-24,23,linha%2?TEMA_SUPERFICIE2:TEMA_SUPERFICIE);
        numero_texto(monitor_p?p->pid:n->pid,b);texto_grafico(x+16,yy+3,b,tinta);
        if(monitor_p){
            texto_grafico(x+80,yy+3,p->depuracao_pausada?"Pausado":ep[p->estado],p->estado==PROG_FALHOU?TEMA_ERRO:verde);
            texto_limitado(x+192,yy+3,editor_nome(p->nome),tinta,(l-384)/8);
            numero_texto(p->passos,b);texto_grafico(x+l-176,yy+3,b,tinta);
            if(p->estado==PROG_EXECUTANDO)texto_grafico(x+l-74,yy+3,"—",muted);
            else{inteiro_texto(p->retorno,b);texto_grafico(x+l-74,yy+3,b,tinta);}
        }else{
            texto_grafico(x+80,yy+3,en[n->estado],n->estado==NAT_FALHOU?TEMA_ERRO:verde);
            texto_limitado(x+192,yy+3,n->nome,tinta,16);
            numero_texto(n->fatias,b);texto_grafico(x+336,yy+3,b,tinta);
            numero_texto(n->chamadas,b);texto_grafico(x+416,yy+3,b,tinta);
            if(l>=600){numero_texto(n->ipc_pendentes,b);texto_grafico(x+512,yy+3,b,tinta);}
            if(l>=640){numero_texto(n->pai,b);texto_grafico(x+568,yy+3,b,tinta);}
        }
    }
    if(!monitor_total&&monitor_visiveis)texto_limitado(x+16,y+207,monitor_p?"Nenhum programa P. Use P arquivo.lp.":"Nenhum processo nativo. Use NATIVO OLA.",muted,(l-32)/8);
    if(a>=300){
        char faixa[128],b[12];copiar_texto(faixa,"Quadros livres: ",sizeof faixa);unsigned pos=comprimento(faixa);
        numero_texto(livres,b);copiar_texto(faixa+pos,b,sizeof faixa-pos);pos=comprimento(faixa);
        copiar_texto(faixa+pos," / ",sizeof faixa-pos);pos=comprimento(faixa);
        numero_texto(total,b);copiar_texto(faixa+pos,b,sizeof faixa-pos);
        texto_limitado(x+16,y+a-48,faixa,verde,(l-32)/8);
        texto_limitado(x+16,y+a-24,monitor_p?"Tab: abas | Setas: rolar | PARAR <pid> no BRSH":"Tab: abas | Setas: rolar | ENCERRAR <pid> no BRSH",muted,(l-32)/8);
    }
}
void aplicativo_desenhar(enum aplicativo_id id,int x,int y,int l,int a){
    if(id==APP_EDITOR){
        editor_terminal_altura=editor_terminal&&a>=300?a/3:0;
        if(editor_terminal_altura){
            int topo=a-editor_terminal_altura;
            editor_desenhar(x,y,l,topo);
            retangulo(x,y+topo,l,editor_terminal_altura,TEMA_SUPERFICIE);
            retangulo(x,y+topo,l,2,TEMA_BORDA);
            const info_programa *dep=editor_debug_info();
            if(dep&&l>=544){
                char id[12];numero_texto(dep->pid,id);texto_grafico(x+9,y+topo+4,"DEP P",TEMA_ACENTO);texto_grafico(x+57,y+topo+4,id,TEMA_TEXTO);
                const char *acoes[]={"Passo","Linha",dep->depuracao_pausada?"Retomar":"Pausar","Vars","Parar"};
                for(unsigned i=0;i<5;i++){
                    int bx=x+115+(int)i*82;bool habilitado=dep->depuracao_pausada||i==2||i==4;
                    retangulo_arredondado(bx,y+topo+2,78,20,4,TEMA_DESTAQUE);
                    texto_limitado(bx+6,y+topo+4,acoes[i],habilitado?(i==4?TEMA_ERRO:TEMA_ACENTO):TEMA_SUAVE,9);
                }
            }else{
                texto_grafico(x+9,y+topo+4,"TERMINAL BRSH",editor_terminal_foco?TEMA_ACENTO:TEMA_SUAVE);
                texto_limitado(x+l-202,y+topo+4,"Ctrl+` fecha | clique",TEMA_SUAVE,24);
            }
            brsh_desenhar(x+2,y+topo+24,l-4,editor_terminal_altura-26,editor_terminal_foco);
        }else editor_desenhar(x,y,l,a);
    }else if(id==APP_CALCULADORA)calc_desenhar(x,y,l,a);else if(id==APP_MONITOR)monitor_desenhar(x,y,l,a);else if(id==APP_ARQUIVOS)explorador_desenhar(x,y,l,a);}
void aplicativo_tecla(enum aplicativo_id id,uint16_t t){
    if(id==APP_EDITOR&&doc){
        if(t==TECLA_CTRL_GRAVE){
            editor_terminal=!editor_terminal;editor_terminal_foco=editor_terminal;
            editor_rapido=editor_auto=editor_busca=editor_ir=editor_troca=false;
            serial_linha(editor_terminal?"EDITOR: terminal integrado aberto":"EDITOR: terminal integrado fechado");area_sujar();return;
        }
        if(t==TECLA_CTRL_SHIFT_D){editor_depurar_integrado();return;}
        if((t==TECLA_CTRL_SHIFT_F||t==TECLA_CTRL_N||t==TECLA_CTRL_P||t==TECLA_CTRL_SHIFT_P||t==TECLA_CTRL_SHIFT_O||t==TECLA_CTRL_SHIFT_G)&&editor_terminal_foco)editor_terminal_foco=false;
        if(t==TECLA_CTRL_TAB&&editor_terminal_foco){editor_terminal_foco=false;editor_proxima();area_sujar();return;}
        if(editor_terminal&&editor_terminal_altura&&editor_terminal_foco){
            if(t==TECLA_F7)editor_executar();else if(t==TECLA_CTRL_D)editor_executar_modo(true);
            else brsh_tecla(t);
            area_sujar();return;
        }
        if(t!=TECLA_CTRL_TAB&&t!=TECLA_CTRL_W&&t!=TECLA_CTRL_S&&t!=TECLA_F5&&t!=TECLA_CTRL_C)editor_view_livre=false;
        if(t==TECLA_CTRL_SHIFT_F){rapido_abrir_projeto();area_sujar();return;}
        if(t==TECLA_CTRL_N){rapido_abrir_novo();area_sujar();return;}
        if(t==TECLA_CTRL_SHIFT_G){editor_definicao();area_sujar();return;}
        if(t==TECLA_CTRL_SHIFT_O){rapido_abrir_simbolos();area_sujar();return;}
        if(t==TECLA_CTRL_P||t==TECLA_CTRL_SHIFT_P){rapido_abrir(t==TECLA_CTRL_SHIFT_P);area_sujar();return;}
        if(editor_rapido){rapido_tecla(t);area_sujar();return;}
        if(editor_auto&&t!=TECLA_CTRL_ESPACO){
            if(t==TECLA_CIMA){sugestao_sel=(sugestao_sel+sugestoes_n-1)%sugestoes_n;area_sujar();return;}
            if(t==TECLA_BAIXO){sugestao_sel=(sugestao_sel+1)%sugestoes_n;area_sujar();return;}
            if(t==10||t==9){editor_auto_aplicar();area_sujar();return;}
            if(t==TECLA_ESC){editor_auto=false;area_sujar();return;}
            if(t==8&&doc_cursor){remover_editor(doc_cursor-1);editor_auto_atualizar();area_sujar();return;}
            if(t<256&&identificador_editor((char)t)){inserir_editor((char)t);editor_auto_atualizar();area_sujar();return;}
            editor_auto=false;
        }
        if(t==TECLA_CTRL_J){editor_busca=editor_ir=editor_troca=false;editor_verificar();}
        else if(t==TECLA_CTRL_ESPACO){if(editor_auto)editor_auto=false;else{editor_busca=editor_ir=editor_troca=false;editor_auto_atualizar();}}
        else if(t==TECLA_CTRL_G)editor_ir_abrir();
        else if(t==TECLA_CTRL_SHIFT_B){editor_pares=!editor_pares;estado_editor=editor_pares?"Pares automáticos P ativados":"Pares automáticos P desativados";serial_linha(estado_editor);}
        else if(t==TECLA_CTRL_SHIFT_I)editor_formatar_recuo();
        else if(t==TECLA_CTRL_BARRA)editor_comentar();
        else if(t==TECLA_CTRL_I){editor_recuo=!editor_recuo;estado_editor=editor_recuo?"Recuo automático P ativado":"Recuo automático P desativado";serial_linha(estado_editor);}
        else if(t==TECLA_ESC&&!editor_busca&&!editor_ir){if(editor_ancora!=UINT32_MAX)editor_ancora=UINT32_MAX;else editor_diag_visivel=false;}
        else if(t==TECLA_CTRL_H)editor_abrir_troca();
        else if(t==TECLA_CTRL_F){editor_ir=editor_troca=false;editor_busca=!editor_busca;if(editor_busca){busca_pos=UINT32_MAX;estado_editor="Digite a busca; Enter encontra, Esc fecha";}}
        else if(t==TECLA_CTRL_B||t==TECLA_F12){editor_painel=!editor_painel;}
        else if(t==TECLA_CTRL_TAB)editor_proxima();
        else if(t==TECLA_CTRL_W)editor_fechar_aba();
        else if(editor_ir)editor_ir_tecla(t);
        else if(editor_busca){
            if(t==TECLA_ESC){editor_busca=editor_troca=false;busca_pos=UINT32_MAX;}
            else if(editor_troca&&t==9)troca_campo=!troca_campo;
            else if(editor_troca&&t==TECLA_CTRL_ENTER)editor_trocar_todas();
            else if(t==10){if(editor_troca&&troca_campo)editor_trocar_atual();else editor_localizar();}
            else if(editor_troca&&troca_campo){
                if(t==8&&troca_len)troca_editor[--troca_len]=0;
                else if(t>=32&&t<256&&troca_len+1<sizeof troca_editor){troca_editor[troca_len++]=(char)t;troca_editor[troca_len]=0;}
            }else if(t==8&&busca_len){busca_editor[--busca_len]=0;busca_pos=UINT32_MAX;}
            else if(t>=32&&t<256&&busca_len+1<sizeof busca_editor){busca_editor[busca_len++]=(char)t;busca_editor[busca_len]=0;busca_pos=UINT32_MAX;}
        }
        else if(t==TECLA_F5||t==TECLA_CTRL_S)editor_salvar();else if(t==TECLA_F6)editor_abrir();else if(t==TECLA_F7)editor_executar();else if(t==TECLA_CTRL_D)editor_executar_modo(true);
        else if(t==TECLA_CTRL_Z)editor_desfazer(false);else if(t==TECLA_CTRL_Y)editor_desfazer(true);
        else if(t==TECLA_CTRL_A){editor_ancora=0;doc_cursor=doc_len;}
        else if(t==TECLA_CTRL_C)editor_copiar(false);
        else if(t==TECLA_CTRL_X)editor_copiar(true);
        else if(t==TECLA_CTRL_V)editor_colar();
        else if(t==TECLA_SHIFT_ESQUERDA)editor_movimento(TECLA_ESQUERDA,true);
        else if(t==TECLA_SHIFT_DIREITA)editor_movimento(TECLA_DIREITA,true);
        else if(t==TECLA_SHIFT_CIMA)editor_movimento(TECLA_CIMA,true);
        else if(t==TECLA_SHIFT_BAIXO)editor_movimento(TECLA_BAIXO,true);
        else if(t==TECLA_SHIFT_HOME)editor_movimento(TECLA_HOME,true);
        else if(t==TECLA_SHIFT_END)editor_movimento(TECLA_END,true);
        else if(t==TECLA_ESQUERDA||t==TECLA_DIREITA||t==TECLA_HOME||t==TECLA_END||t==TECLA_CIMA||t==TECLA_BAIXO)editor_movimento(t,false);
        else if(t==8)editor_apagar_antes();
        else if(t==TECLA_DELETE)remover_editor(doc_cursor);
        else if(t==9)editor_indentar(false);
        else if(t==TECLA_SHIFT_TAB)editor_indentar(true);
        else if(t==10||(t>=32&&t<256))editor_digitar((char)t);
    }else if(id==APP_CALCULADORA)calc_tecla(t);else if(id==APP_MONITOR)monitor_tecla(t);else if(id==APP_ARQUIVOS)explorador_tecla(t);
    area_sujar();
}
static unsigned editor_posicao_mouse(int x,int y,int a){
    int baixo=a-30-(editor_diag_visivel?52:0)-editor_painel_busca_altura()-1;
    if(x<editor_texto_x)x=editor_texto_x;
    if(y<editor_texto_y)y=editor_texto_y;
    if(y>baixo)y=baixo;
    int rr=editor_linhas_ocultas+(y-editor_texto_y)/ALTURA_FONTE,cc=(x-editor_texto_x)/8,r=0,c=0;
    for(unsigned i=0;i<=doc_len;i++){
        char ch=doc[i];if(ch!='\n'&&c==editor_colunas){r++;c=0;}
        if(r>rr||(r==rr&&(c>=cc||ch=='\n'||i==doc_len)))return i;
        if(i==doc_len)break;
        if(ch=='\n'){r++;c=0;}else c++;
    }
    return doc_len;
}
void editor_arrastar(int x,int y,int a,bool ativo){
    if(!ativo){editor_mouse_selecionando=false;return;}
    if(editor_mouse_selecionando&&doc&&editor_colunas>0){doc_cursor=editor_posicao_mouse(x,y,a-editor_terminal_altura);area_sujar();}
}
void aplicativo_rolar(enum aplicativo_id id,int x,int y,int a,int passos){
    if(!passos)return;
    if(id==APP_EDITOR&&doc){
        if(editor_terminal_altura&&y>=a-editor_terminal_altura){brsh_rolar(passos);return;}
        if(editor_rapido||editor_auto)return;
        if(editor_lado&&x<editor_lado){
            int max=editor_n_arquivos>editor_visiveis?(int)(editor_n_arquivos-editor_visiveis):0;
            int n=(int)editor_rolagem+passos*3;editor_rolagem=n<0?0:n>max?(unsigned)max:(unsigned)n;
        }else if(y>=editor_texto_y&&editor_view_rows>0){
            int max=editor_view_total>editor_view_rows?editor_view_total-editor_view_rows:0;
            int n=editor_linhas_ocultas+passos*3;editor_view_topo=n<0?0:n>max?max:n;editor_view_livre=true;
            serial_texto("EDITOR: rolagem visual ");serial_numero((unsigned)editor_view_topo);serial_linha("");
        }
    }else if(id==APP_ARQUIVOS&&gerencia==GER_FECHADO){
        unsigned n=(unsigned)(passos<0?-passos:passos)*3;
        for(unsigned i=0;i<n;i++)explorador_tecla(passos<0?TECLA_CIMA:TECLA_BAIXO);
    }else if(id==APP_MONITOR){
        unsigned n=(unsigned)(passos<0?-passos:passos)*3;
        for(unsigned i=0;i<n;i++)monitor_tecla(passos<0?TECLA_CIMA:TECLA_BAIXO);
    }
    area_sujar();
}
void aplicativo_clicar(enum aplicativo_id id,int x,int y,int l,int a){
    if(id==APP_MONITOR){if(y>=152&&y<179){if(x>=16&&x<180)monitor_aba(false);else if(x>=188&&x<352)monitor_aba(true);}return;}
    if(id==APP_EDITOR){editor_mouse_selecionando=false;
        if(editor_terminal_altura&&y>=a-editor_terminal_altura){
            editor_terminal_foco=true;editor_rapido=editor_auto=false;
            if(editor_debug_info()&&l>=544&&y<a-editor_terminal_altura+24&&x>=115&&x<115+5*82){
                unsigned i=(unsigned)(x-115)/82;if((x-115)%82<78)editor_debug_acao(i);
            }
            area_sujar();return;
        }
        editor_terminal_foco=false;a-=editor_terminal_altura;
        if(editor_rapido){
            if(x>=rapido_x&&x<rapido_x+rapido_l&&y>=rapido_y+56&&y<rapido_y+rapido_a-17){
                unsigned i=rapido_inicio+(unsigned)(y-rapido_y-56)/24;
                if(i<rapido_n){rapido_sel=i;rapido_escolher();}
            }else if(x<rapido_x||x>=rapido_x+rapido_l||y<rapido_y||y>=rapido_y+rapido_a)editor_rapido=false;
            area_sujar();return;
        }
        if(y>=7&&y<38&&x>=8&&x<132)editor_salvar();else if(y>=7&&y<38&&x>=140&&x<264)editor_abrir();else if(y>=7&&y<38&&x>=272&&x<392)editor_executar();
        else if(editor_lado&&x<editor_lado&&y>=45){
            if(x<26){editor_painel=false;}
            else if(y>=92&&y<115){caminho_resolver(pasta_editor,"..",pasta_editor);editor_rolagem=0;}
            else if(y>=116&&y<a-62){unsigned i=editor_rolagem+(unsigned)(y-116)/22;if(i<editor_n_arquivos){
                const entrada_arquivo *e=editor_arquivos[i];
                if(e->tipo==2){copiar_texto(pasta_editor,e->caminho,sizeof pasta_editor);editor_rolagem=0;}
                else (void)editor_caminho(e->caminho);
            }}else if(y>=a-62&&editor_n_arquivos>editor_visiveis){editor_rolagem+=editor_visiveis;if(editor_rolagem>=editor_n_arquivos)editor_rolagem=0;}
        }
        else if(y>=45&&y<78&&x>=editor_lado+5){
            int w=(l-editor_lado-16)/(int)EDITOR_ABAS;if(w>148)w=148;
            unsigned i=(unsigned)(x-editor_lado-5)/(unsigned)w;
            if(i<editor_abas){
                int local=x-editor_lado-5-(int)i*w;
                bool fechar=local>=w-22&&editor_abas>1&&!(i==aba_ativa?doc_alterado:buffers[i].alterado);
                editor_cache_salvar();editor_cache_ativar(i);if(fechar)editor_fechar_aba();
            }
        }
        else if(editor_troca&&x>=editor_lado&&y>=a-28-(editor_diag_visivel?52:0)-58&&y<a-28-(editor_diag_visivel?52:0)){
            troca_campo=y>=a-28-(editor_diag_visivel?52:0)-29;
        }
        else if(doc&&x>=l-13&&y>=editor_texto_y&&y<editor_texto_y+editor_view_rows*ALTURA_FONTE&&editor_view_total>editor_view_rows){
            int max=editor_view_total-editor_view_rows;
            editor_view_topo=(y-editor_texto_y)*max/(editor_view_rows*ALTURA_FONTE);editor_view_livre=true;
        }
        else if(doc&&x>=editor_texto_x&&y>=editor_texto_y&&y<a-30-(editor_diag_visivel?52:0)-editor_painel_busca_altura()&&editor_colunas>0){
            editor_auto=false;doc_cursor=editor_posicao_mouse(x,y,a);editor_ancora=doc_cursor;editor_mouse_selecionando=true;editor_view_livre=true;editor_view_topo=editor_linhas_ocultas;
        }}
    else if(id==APP_ARQUIVOS)explorador_clicar(x,y,l,a);
    else if(id==APP_CALCULADORA&&x>=12&&y>=77){int w=(l-28)/4,h=(a-84)/4;if(w>0&&h>0){int c=(x-12)/w,r=(y-77)/h;if(c>=0&&c<4&&r>=0&&r<4)calc_tecla(teclas[r*4+c]);}}
    area_sujar();
}
