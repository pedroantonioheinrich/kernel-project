#include "nativos.h"
#include "arquitetura.h"
#include "brsh.h"
#include "brx.h"
#include "executavel.h"
#include "win32.h"
#include "arquivos.h"
#include "grafico_nativo.h"
#include "rede.h"
#include "ipc.h"
#include "programas.h"
#include "arquivo_fd.h"
#include "fpu.h"
#include "nativos_dados.h"
#include "area_trabalho.h"
#include "entrada.h"
#include "console_usuario.h"
#include "aplicativos.h"
#include "rtc.h"
#include "p_rede.h"
#include "web.h"
#define FATIAS_MAX 3000u
#define CHAMADAS_MAX 1000000u
#define FILHOS_MAX 4u
#define ARGUMENTOS_MAX 127u
typedef struct {int32_t retorno;uint32_t tipo,vetor,erro;} resultado_filho;
typedef struct {uint32_t pid;bool terminou;resultado_filho resultado;} registro_filho;
_Static_assert(sizeof(resultado_filho)==16,"ABI filho incompatível");
_Static_assert(BRX_COD_MAX_P==8u*PAGINA,"Limite BRX2 e paginação devem coincidir");
typedef struct {info_nativo info;contexto_usuario contexto;uint32_t acordar,filho_espera;registro_filho filhos[FILHOS_MAX];unsigned tipo;const char *base_dados;bool win_dialogo,ipc_espera;uint32_t win_erro,win_modo,win_pos;char win_caminho[CAMINHO_MAX];char nome[BRX_NOME_MAX],pasta[CAMINHO_MAX],argumentos[ARGUMENTOS_MAX+1];ambiente_processo ambiente;} processo;
static processo lista[NATIVOS_MAX];
static int atual=-1;
static unsigned rodada=0;
static uint32_t proximo_pid=100;
extern void entrar_usuario(contexto_usuario *ctx,uint32_t cr3);
static void prefixo(const processo *p){brsh_escrever("[NATIVO ");brsh_numero(p->info.pid);brsh_escrever("] ");}
static bool vivo(estado_nativo e){return e==NAT_PRONTO||e==NAT_EXECUTANDO||e==NAT_DORMINDO;}
static registro_filho *buscar_filho(processo *p,uint32_t pid){
    if(!pid)return 0;
    for(unsigned i=0;i<FILHOS_MAX;i++)if(p->filhos[i].pid==pid)return &p->filhos[i];
    return 0;
}
static void liberar_recursos(unsigned slot){
    processo *p=&lista[slot];
    // O resultado pertence ao pai e sobrevive à reutilização do slot do filho.
    for(unsigned i=0;i<NATIVOS_MAX;i++){
        processo *outro=&lista[i];if(!vivo(outro->info.estado))continue;
        if(outro->info.pid==p->info.pai){
            registro_filho *f=buscar_filho(outro,p->info.pid);
            if(f){f->terminou=true;f->resultado=(resultado_filho){p->info.retorno,
                p->info.estado==NAT_FINALIZADO?1u:p->info.estado==NAT_FALHOU?2u:3u,p->info.vetor,p->info.erro};}
        }
        // Pai que sai não mata filhos ainda ativos: passam a ser independentes.
        if(outro->info.pai==p->info.pid)outro->info.pai=0;
    }
    memset(p->filhos,0,sizeof p->filhos);p->filho_espera=0;memset(&p->ambiente,0,sizeof p->ambiente);
    console_usuario_liberar(CONSOLE_DONO_NATIVO,slot);
    p_http_cancelar(P_HTTP_DONO_BRX|p->info.pid);
    rede_socket_liberar(slot);arquivo_fd_resetar(slot);ipc_resetar(slot);fpu_limpar(slot);paginacao_encerrar(slot);
}

static void finalizar(processo *p,estado_nativo estado,int32_t r){
    p->info.estado=estado;p->info.retorno=r;char b[12];inteiro_texto(r,b);
    prefixo(p);brsh_escrever(estado==NAT_FINALIZADO?"Encerrado, retorno ":"Interrompido, código ");brsh_linha(b);
}
static const binario_nativo *buscar_binario(const char *nome){
    for(unsigned i=0;i<sizeof binarios/sizeof binarios[0];i++)if(iguais_sem_caixa(nome,binarios[i].nome))return &binarios[i];
    return 0;
}
static bool argumentos_validos(const char *s){
    if(!s)return false;
    for(unsigned i=0;s[i];i++)if(i>=ARGUMENTOS_MAX||(uint8_t)s[i]<32||(uint8_t)s[i]>126)return false;
    return true;
}
static int32_t iniciar_codigo(const char *nome,const void *codigo,size_t tamanho,uint32_t entrada,bool disco,bool extenso,const imagem_exec *img,uint32_t pai,const char *argumentos,const ambiente_processo *ambiente){
    if(!argumentos_validos(argumentos))return -22;
    unsigned slot=0;while(slot<NATIVOS_MAX&&vivo(lista[slot].info.estado))slot++;
    if(slot>=NATIVOS_MAX){brsh_linha("Limite de processos nativos.");return -11;}
    if(proximo_pid>=IPC_PID_P_BASE){brsh_linha("Limite de PIDs atingido; reinicie o sistema.");return -11;}
    if(entrada>=tamanho)return -8;
    const uint8_t stub[]={0x0f,0x0b}; // janela legada, nunca entrada BRX2
    if(!paginacao_processo(slot,extenso?stub:codigo,extenso?sizeof stub:tamanho))return -12;
    if(extenso&&!paginacao_carregar_codigo(slot,codigo,tamanho)){paginacao_encerrar(slot);brsh_linha("Memória insuficiente para BRX2.");return -12;}
    if(img&&!paginacao_carregar_imagem(slot,img->dados,img->permissoes)){paginacao_encerrar(slot);brsh_linha("Memória insuficiente para a imagem.");return -12;}
    grafico_resetar(slot);arquivo_fd_resetar(slot);ipc_resetar(slot);fpu_novo(slot);processo *p=&lista[slot];memset(p,0,sizeof *p);p->info.pid=proximo_pid++;p->info.pai=pai;
    copiar_texto(p->nome,nome,sizeof p->nome);p->info.nome=p->nome;p->info.estado=NAT_PRONTO;
    copiar_texto(p->argumentos,argumentos,sizeof p->argumentos);
    if(ambiente&&ambiente->n<=AMBIENTE_MAX)p->ambiente=*ambiente;
    p->tipo=img?img->tipo:0;
    if(disco){p->base_dados=p->tipo==EXEC_ELF?ELF_DADOS:p->tipo==EXEC_PE?PE_DADOS:BRX_DADOS;copiar_texto(p->pasta,p->base_dados,sizeof p->pasta);size_t n=comprimento(p->pasta);p->pasta[n++]='/';copiar_texto(p->pasta+n,nome,sizeof p->pasta-n);}
    p->contexto.eip=img?img->entrada:(extenso?USUARIO_IMAGEM:USUARIO_CODIGO)+entrada;p->contexto.cs=0x1b;p->contexto.eflags=0x202;p->contexto.esp=USUARIO_TOPO-4u;p->contexto.ss=0x23;
    // O último dword da pilha recém-zerada é o retorno fictício do _start C.
    // Prólogos de alinhamento do GCC podem ler [ESP] mesmo sem CALL inicial.
    if(img&&img->tipo==EXEC_PE&&img->base_preferida!=USUARIO_IMAGEM){brsh_escrever("PE32: referências realocadas: ");brsh_numero(img->realocacoes);brsh_linha("");}
    prefixo(p);brsh_escrever(img?(img->tipo==EXEC_ELF?"Carregado do disco ELF32: ":"Carregado do disco PE32: "):disco?"Carregado do disco BRX: ":"Criado em modo usuário: ");brsh_linha(nome);return (int32_t)p->info.pid;
}
bool nativo_iniciar_ambiente(const char *nome,const ambiente_processo *ambiente){const binario_nativo *b=buscar_binario(nome);return b&&iniciar_codigo(b->nome,b->codigo,b->tamanho,0,false,false,0,0,"",ambiente)>0;}
bool nativo_iniciar(const char *nome){return nativo_iniciar_ambiente(nome,0);}
bool nativo_instalar(const char *nome){
    const binario_nativo *b=buscar_binario(nome);
    if(!b){brsh_linha("Aplicativo não encontrado no catálogo.");return false;}
    if(!brx_instalar(b->nome,b->codigo,b->tamanho)){brsh_linha(brx_erro());return false;}return true;
}
static int32_t iniciar_arquivo_pid(const char *caminho,uint32_t pai,const char *argumentos,const ambiente_processo *ambiente){
    char nome[BRX_NOME_MAX];
    if(!app_identidade(caminho,nome)){brsh_linha("Executáveis devem estar em /apps/<nome>.brx|.elf|.exe");return -22;}
    const entrada_arquivo *e=arquivos_obter(caminho);
    if(!e||e->tipo!=1){brsh_linha("Aplicativo BRX não encontrado.");return -2;}
    unsigned tipo=executavel_tipo(caminho);
    if(tipo){const imagem_exec *img=executavel_preparar(tipo,e->dados,e->tamanho);if(!img){brsh_linha(executavel_erro());return -8;}const uint8_t vazio[]={0x0f,0x0b};return iniciar_codigo(nome,vazio,sizeof vazio,0,true,false,img,pai,argumentos,ambiente);}
    const uint8_t *codigo;uint32_t n,entrada;unsigned versao;
    if(!brx_validar_versao(e->dados,e->tamanho,&codigo,&n,&entrada,&versao)){brsh_linha(brx_erro());return -8;}
    return iniciar_codigo(nome,codigo,n,entrada,true,versao==2,0,pai,argumentos,ambiente);
}
bool nativo_iniciar_arquivo(const char *caminho){return iniciar_arquivo_pid(caminho,0,"",0)>0;}
bool nativo_iniciar_arquivo_args_ambiente(const char *caminho,const char *args,const ambiente_processo *ambiente){
    if(!argumentos_validos(args)){brsh_linha("Argumentos inválidos ou acima de 127 bytes ASCII.");return false;}
    return iniciar_arquivo_pid(caminho,0,args,ambiente)>0;
}
bool nativo_iniciar_arquivo_args(const char *caminho,const char *args){return nativo_iniciar_arquivo_args_ambiente(caminho,args,0);}
static int32_t criar_filho_args(processo *p,uint32_t endereco,uint32_t n,const char *argumentos){
    if(!n||n>=CAMINHO_MAX)return -22;
    if(!paginacao_leitura_usuario(endereco,n))return -14;
    char caminho[CAMINHO_MAX];memcpy(caminho,(const void*)(uintptr_t)endereco,n);caminho[n]=0;
    for(unsigned i=0;i<n;i++)if(!caminho[i])return -22;
    unsigned i=0;while(i<FILHOS_MAX&&p->filhos[i].pid)i++;
    if(i==FILHOS_MAX)return -11;
    int32_t pid=iniciar_arquivo_pid(caminho,p->info.pid,argumentos,&p->ambiente);
    if(pid>0)p->filhos[i]=(registro_filho){.pid=(uint32_t)pid};
    return pid;
}
static int32_t criar_filho(processo *p,uint32_t endereco,uint32_t n){return criar_filho_args(p,endereco,n,"");}
static int32_t argumentos_filho(processo *p,uint32_t req){
    uint32_t dados[4];
    if(!paginacao_leitura_usuario(req,sizeof dados))return -14;
    memcpy(dados,(const void*)(uintptr_t)req,sizeof dados);
    uint32_t n=dados[3];char args[ARGUMENTOS_MAX+1];
    if(n>ARGUMENTOS_MAX)return -22;
    if(n&&!paginacao_leitura_usuario(dados[2],n))return -14;
    if(n)memcpy(args,(const void*)(uintptr_t)dados[2],n);
    args[n]=0;
    for(unsigned i=0;i<n;i++)if(!args[i])return -22;
    if(!argumentos_validos(args))return -22;
    return criar_filho_args(p,dados[0],dados[1],args);
}
void nativos_executar(void){
    // Fatias determinadas pelo PIT: aplicativos em anel 3 podem rodar sem ceder.
    for(unsigned i=0;i<NATIVOS_MAX;i++){
        unsigned s=rodada;rodada=(rodada+1)%NATIVOS_MAX;
        processo *p=&lista[s];
        if(p->info.estado==NAT_DORMINDO){
            if(p->win_dialogo){int32_t tecla=grafico_ler_tecla(s);if(tecla==10||tecla==13||tecla==32||tecla==265){p->win_dialogo=false;p->info.estado=NAT_PRONTO;}}
            else if(p->ipc_espera){
                bool recebeu=ipc_pendentes(s)!=0;
                if(recebeu||(int32_t)(relogio_pulsos()-p->acordar)>=0){p->ipc_espera=false;p->contexto.eax=recebeu?0:(uint32_t)-110;p->info.estado=NAT_PRONTO;}
            }else if(p->filho_espera){
                registro_filho *f=buscar_filho(p,p->filho_espera);
                bool terminou=f&&f->terminou;
                if(!f||terminou||(int32_t)(relogio_pulsos()-p->acordar)>=0){
                    p->filho_espera=0;p->contexto.eax=!f?(uint32_t)-10:terminou?0:(uint32_t)-110;p->info.estado=NAT_PRONTO;
                }
            }else if((int32_t)(relogio_pulsos()-p->acordar)>=0)p->info.estado=NAT_PRONTO;
        }
        if(p->info.estado!=NAT_PRONTO)continue;
        atual=(int)s;p->info.estado=NAT_EXECUTANDO;
        fpu_restaurar(s);
        entrar_usuario(&p->contexto,paginacao_diretorio(s));
        fpu_salvar(s);
        atual=-1;if(!vivo(p->info.estado))liberar_recursos(s);return;
    }
}
void nativo_relogio(contexto_usuario *ctx){
    if(atual<0)return;
    processo *p=&lista[atual];p->contexto=*ctx;p->info.fatias++;
    if(p->info.fatias>=FATIAS_MAX)finalizar(p,NAT_FALHOU,-2);
    else p->info.estado=NAT_PRONTO;
}
static bool nome_dados_valido(const char *nome){
    unsigned n=0;
    while(nome[n]){
        char c=nome[n];
        if(n>=31||!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||(c=='.'&&n&&nome[n-1]!='.')))return false;
        n++;
    }
    return n&&nome[n-1]!='.'&&!app_extensao(nome)&&!(n>=3&&iguais_sem_caixa(nome+n-3,".lp"));
}
static int32_t nome_dados(const processo *p,uint32_t e,char *caminho){
    if(!p->pasta[0])return -13;
    char nome[32];unsigned i;
    for(i=0;i<sizeof nome;i++){
        if(e>UINT32_MAX-i||!paginacao_leitura_usuario(e+i,1))return -14;
        nome[i]=*(const char*)(uintptr_t)(e+i);
        if(!nome[i])break;
    }
    if(i==sizeof nome||!nome_dados_valido(nome))return -22;
    size_t n=comprimento(p->pasta);if(n+1+i>=CAMINHO_MAX)return -22;
    copiar_texto(caminho,p->pasta,CAMINHO_MAX);caminho[n++]='/';copiar_texto(caminho+n,nome,CAMINHO_MAX-n);return 0;
}
/* A ABI básica valida no máximo 256 bytes por chamada. Para os utilitários
 * de texto, validar todos os blocos antes de copiar qualquer byte. */
static bool dados_intervalo(uint32_t endereco,unsigned n,bool escrever){
    if(!n||n>1024||endereco>UINT32_MAX-(n-1))return false;
    for(unsigned off=0;off<n;){
        unsigned k=n-off;if(k>256)k=256;
        if(!(escrever?paginacao_escrita_usuario(endereco+off,k):paginacao_leitura_usuario(endereco+off,k)))return false;
        off+=k;
    }
    return true;
}
static int32_t dados_listar(const processo *p,uint32_t endereco,uint32_t cap){
    if(!p->pasta[0])return -13;
    if(!cap||cap>512)return -22;
    char saida[512]="";unsigned n=0,prefixo=(unsigned)comprimento(p->pasta)+1;
    if(!arquivos_diretorio(p->pasta)&&arquivos_obter(p->pasta))return -22;
    const entrada_arquivo *anterior=0;
    for(unsigned j=0;j<ARQ_MAX;j++){
        const entrada_arquivo *melhor=0;
        for(unsigned i=0;i<ARQ_MAX;i++){
            const entrada_arquivo *e=arquivos_indice(i);
            if(!e||e->tipo!=1||!arquivos_filho(p->pasta,e->caminho)||!nome_dados_valido(e->caminho+prefixo))continue;
            if(anterior&&strcmp(e->caminho,anterior->caminho)<=0)continue;
            if(!melhor||strcmp(e->caminho,melhor->caminho)<0)melhor=e;
        }
        if(!melhor)break;
        const char *nome=melhor->caminho+prefixo;unsigned k=(unsigned)comprimento(nome);
        if(n>=cap||k+1>=cap-n)return -28;
        memcpy(saida+n,nome,k);n+=k;saida[n++]='\n';saida[n]=0;anterior=melhor;
    }
    if(!dados_intervalo(endereco,n+1,true))return -14;
    memcpy((void*)(uintptr_t)endereco,saida,n+1);return (int32_t)n;
}
static int32_t dados_mudar(processo *p,uint32_t origem,uint32_t destino,bool mover){
    char a[CAMINHO_MAX],b[CAMINHO_MAX];int32_t r=nome_dados(p,origem,a);if(r<0)return r;
    const entrada_arquivo *e=arquivos_obter(a);if(!e||e->tipo!=1)return -2;
    if(!mover){
        if(editor_arquivo_em_uso(a))return -16;
        return arquivos_apagar(a)?0:-5;
    }
    r=nome_dados(p,destino,b);if(r<0)return r;
    if(!strcmp(a,b))return -22;
    if(arquivos_obter(b))return -17;
    if(!editor_pode_mover(a,b))return -16;
    if(!arquivos_mover(a,b))return -5;
    editor_atualizar_mudanca(a,b);return 0;
}
static int32_t dados_anexar(processo *p,uint32_t nome,uint32_t endereco,uint32_t n){
    char a[CAMINHO_MAX];int32_t r=nome_dados(p,nome,a);if(r<0)return r;
    if(n>=512)return -22;
    if(n&&!dados_intervalo(endereco,n,false))return -14;
    char b[512];if(n)memcpy(b,(const void*)(uintptr_t)endereco,n);
    for(unsigned i=0;i<n;i++)if(!b[i])return -22;
    const entrada_arquivo *e=arquivos_obter(a);
    if(e&&(e->tipo!=1||comprimento(e->dados)!=e->tamanho))return -22;
    if(!editor_pode_mover(0,a))return -16;
    int32_t fd=arquivo_fd_abrir((unsigned)atual,a,FD_ATUALIZAR);if(fd<0)return fd;
    for(unsigned off=0;off<n;){
        unsigned k=n-off;if(k>ARQUIVO_FD_BLOCO)k=ARQUIVO_FD_BLOCO;
        r=arquivo_fd_gravar((unsigned)atual,(uint32_t)fd,b+off,k);
        if(r!=(int32_t)k){arquivo_fd_abortar((unsigned)atual,(uint32_t)fd);return r<0?r:-5;}
        off+=k;
    }
    int32_t tam=arquivo_fd_tamanho((unsigned)atual,(uint32_t)fd);
    r=arquivo_fd_fechar((unsigned)atual,(uint32_t)fd,p->base_dados,p->pasta);
    if(r<0){arquivo_fd_abortar((unsigned)atual,(uint32_t)fd);return r;}
    return tam;
}
extern int32_t p_fs_texto_trecho(const char *,unsigned,unsigned,unsigned,char *,unsigned);
static int32_t dados_tamanho_texto(processo *p,uint32_t nome){
    char a[CAMINHO_MAX];int32_t r=nome_dados(p,nome,a);if(r<0)return r;
    const entrada_arquivo *e=arquivos_obter(a);if(!e||e->tipo!=1)return -2;
    if(comprimento(e->dados)!=e->tamanho)return -22;
    return (int32_t)e->tamanho;
}
static int32_t dados_trecho_texto(processo *p,uint32_t nome,uint32_t pedido){
    char a[CAMINHO_MAX];int32_t r=nome_dados(p,nome,a);if(r<0)return r;
    uint32_t req[3];if(!paginacao_leitura_usuario(pedido,sizeof req))return -14;
    memcpy(req,(const void*)(uintptr_t)pedido,sizeof req);
    if(req[1]>=512)return -22;
    const entrada_arquivo *e=arquivos_obter(a);if(!e||e->tipo!=1)return -2;
    char b[512];r=p_fs_texto_trecho(e->dados,e->tamanho,req[0],req[1],b,sizeof b);if(r<0)return r;
    if(!dados_intervalo(req[2],(unsigned)r+1,true))return -14;
    memcpy((void*)(uintptr_t)req[2],b,(unsigned)r+1);return r;
}
static int32_t arquivo_chamada(processo *p,contexto_usuario *ctx,bool gravar){
    char caminho[CAMINHO_MAX];int32_t r=nome_dados(p,ctx->ebx,caminho);if(r<0)return r;
    uint32_t e=ctx->ecx,n=ctx->edx;
    if(gravar){
        if(!paginacao_leitura_usuario(e,n))return -14;
        // Copia dados antes de modificar a tabela do volume.
        char texto[256];memcpy(texto,(const void*)(uintptr_t)e,n);
        for(unsigned i=0;i<n;i++)if(!texto[i])return -22;
        if(!arquivos_diretorio(p->base_dados)&&!arquivos_criar_pasta(p->base_dados))return -5;
        if(!arquivos_diretorio(p->pasta)&&!arquivos_criar_pasta(p->pasta))return -5;
        return arquivos_gravar(caminho,texto,n)?(int32_t)n:-5;
    }
    if(!paginacao_escrita_usuario(e,n))return -14;
    const entrada_arquivo *a=arquivos_obter(caminho);
    if(!a||a->tipo!=1)return -2;
    if(n>a->tamanho)n=a->tamanho;
    memcpy((void*)(uintptr_t)e,a->dados,n);return (int32_t)n;
}
static bool win_string(uint32_t e,char *s,unsigned cap){
    for(unsigned i=0;i<cap;i++){
        if(!paginacao_leitura_usuario(e+i,1))return false;
        unsigned char c=*(const uint8_t*)(uintptr_t)(e+i);s[i]=(char)c;
        if(!c)return i!=0;
        if(c<32||c>126)return false;
    }return false;
}
static int32_t win_alocar_paginas(unsigned slot,uint32_t n){
    if(n<=USUARIO_HEAP_PAGINAS){int32_t e=paginacao_alocar(slot,n);if(e!=-12)return e;}
    return paginacao_alocar_grande(slot,n);
}
static uint32_t win_falha(processo *p,contexto_usuario *ctx,uint32_t erro,uint32_t ret){
    p->win_erro=erro;ctx->eax=ret;return 0;
}
static uint32_t win_chamada(processo *p,contexto_usuario *ctx){
    const win_api *api=win32_api(ctx->eax-WIN_EXIT);unsigned slot=(unsigned)atual;
    if(p->tipo!=EXEC_PE||!api){ctx->eax=(uint32_t)-38;return 0;}
    uint32_t a[7]={0};unsigned narg=api->argumentos;
    if(narg&& (ctx->ebx>0xfffffffbu||!paginacao_leitura_usuario(ctx->ebx+4,narg*4)))return win_falha(p,ctx,998,0);
    if(narg)memcpy(a,(const void*)(uintptr_t)(ctx->ebx+4),narg*4);
    uint32_t numero=ctx->eax;ctx->eax=0;
    if(numero==WIN_ERROR){ctx->eax=p->win_erro;return 0;}
    p->win_erro=0;
    switch(numero){
        case WIN_EXIT:finalizar(p,NAT_FINALIZADO,(int32_t)a[0]);return 1;
        case WIN_STD:if(a[0]==(uint32_t)-11||a[0]==(uint32_t)-12){ctx->eax=a[0]==(uint32_t)-11?1:2;return 0;}
            return win_falha(p,ctx,6,0xffffffffu);
        case WIN_TICK:ctx->eax=relogio_pulsos()*10u;return 0;
        case WIN_PID:ctx->eax=p->info.pid;return 0;
        case WIN_SLEEP:
            if(a[0]>10000u)a[0]=10000u;
            p->contexto=*ctx;
            if(a[0]){p->acordar=relogio_pulsos()+(a[0]+9)/10;p->info.estado=NAT_DORMINDO;}
            else p->info.estado=NAT_PRONTO;
            return 1;
        case WIN_ALLOC:{
            if(a[0]||!a[1]||a[1]>USUARIO_GRANDE_PAGINAS*PAGINA||a[2]!=0x3000||a[3]!=4)return win_falha(p,ctx,87,0);
            int32_t e=win_alocar_paginas(slot,(a[1]+PAGINA-1)/PAGINA);
            if(e<0)return win_falha(p,ctx,8,0);
            ctx->eax=(uint32_t)e;return 0;
        }
        case WIN_FREE:
            if(a[1]||a[2]!=0x8000||paginacao_liberar_bloco(slot,a[0]))return win_falha(p,ctx,87,0);
            ctx->eax=1;return 0;
        case WIN_CREATE:{
            if(p->win_modo||a[2]||a[3]||(a[5]&&a[5]!=128)||a[6]||
                !((a[1]==0x80000000u&&a[4]==3)||(a[1]==0x40000000u&&a[4]==2)))return win_falha(p,ctx,87,0xffffffffu);
            char caminho[CAMINHO_MAX];if(nome_dados(p,a[0],caminho)<0)return win_falha(p,ctx,123,0xffffffffu);
            if(a[1]==0x80000000u){
                const entrada_arquivo *e=arquivos_obter(caminho);if(!e||e->tipo!=1)return win_falha(p,ctx,2,0xffffffffu);
                p->win_modo=1;
            }else{
                if((!arquivos_diretorio(p->base_dados)&&!arquivos_criar_pasta(p->base_dados))||
                   (!arquivos_diretorio(p->pasta)&&!arquivos_criar_pasta(p->pasta))||!arquivos_gravar(caminho,"",0))
                    return win_falha(p,ctx,5,0xffffffffu);
                p->win_modo=2;
            }
            p->win_pos=0;copiar_texto(p->win_caminho,caminho,sizeof p->win_caminho);ctx->eax=3;return 0;
        }
        case WIN_CLOSE:
            if(a[0]!=3||!p->win_modo)return win_falha(p,ctx,6,0);
            p->win_modo=0;p->win_pos=0;ctx->eax=1;return 0;
        case WIN_WRITE:case WIN_READ:{
            bool gravar=numero==WIN_WRITE;uint32_t bytes=a[2];
            if(a[4]||bytes>256||!paginacao_escrita_usuario(a[3],4)||
               (bytes&&!(gravar?paginacao_leitura_usuario(a[1],bytes):paginacao_escrita_usuario(a[1],bytes))))
                return win_falha(p,ctx,998,0);
            if(gravar&&(a[0]==1||a[0]==2)){
                char b[257];if(bytes)memcpy(b,(const void*)(uintptr_t)a[1],bytes);b[bytes]=0;
                for(unsigned i=0;i<bytes;i++)if(!b[i])return win_falha(p,ctx,87,0);
                brsh_escrever(b);
            }else{
                if(a[0]!=3||p->win_modo!=(gravar?2u:1u))return win_falha(p,ctx,6,0);
                const entrada_arquivo *e=arquivos_obter(p->win_caminho);
                if(!e||e->tipo!=1||p->win_pos>e->tamanho)return win_falha(p,ctx,5,0);
                if(gravar){
                    if(p->win_pos!=e->tamanho||bytes>arquivos_limite_bytes()-e->tamanho)return win_falha(p,ctx,112,0);
                    static char buf[ARQ_BYTES];memcpy(buf,e->dados,e->tamanho);
                    if(bytes)memcpy(buf+e->tamanho,(const void*)(uintptr_t)a[1],bytes);
                    if(bytes&&!arquivos_gravar(p->win_caminho,buf,p->win_pos+bytes))return win_falha(p,ctx,5,0);
                }else{
                    if(bytes>e->tamanho-p->win_pos)bytes=e->tamanho-p->win_pos;
                    if(bytes)memcpy((void*)(uintptr_t)a[1],e->dados+p->win_pos,bytes);
                }
                p->win_pos+=bytes;
            }
            memcpy((void*)(uintptr_t)a[3],&bytes,4);ctx->eax=1;return 0;
        }
        case WIN_SETERROR:p->win_erro=a[0];return 0;
        case WIN_MODULE:case WIN_LOAD:{
            if(!a[0]&&numero==WIN_MODULE){ctx->eax=USUARIO_IMAGEM;return 0;}
            char dll[64];if(!win_string(a[0],dll,sizeof dll))return win_falha(p,ctx,87,0);
            if(iguais_sem_caixa(dll,"kernel32.dll")||iguais_sem_caixa(dll,"kernel32"))ctx->eax=0x10001;
            else if(iguais_sem_caixa(dll,"user32.dll")||iguais_sem_caixa(dll,"user32"))ctx->eax=0x10002;
            else return win_falha(p,ctx,126,0);
            return 0;
        }
        case WIN_FREELIB:
            if(a[0]!=0x10001&&a[0]!=0x10002)return win_falha(p,ctx,6,0);
            ctx->eax=1;return 0;
        case WIN_PROC:{
            const char *dll=a[0]==0x10001?"kernel32.dll":a[0]==0x10002?"user32.dll":0;
            char nome[64];if(!dll||!win_string(a[1],nome,sizeof nome))return win_falha(p,ctx,127,0);
            int i=win32_buscar(dll,nome);if(i<0)return win_falha(p,ctx,127,0);
            ctx->eax=USUARIO_IMAGEM+(USUARIO_IMAGEM_PAGINAS-1)*PAGINA+(uint32_t)i*16;return 0;
        }
        case WIN_MODFILE:case WIN_CMDLINE:{
            // Nome virtual do processo, sem acesso ao sistema de arquivos do host.
            char caminho[192];copiar_texto(caminho,"C:\\apps\\",sizeof caminho);
            size_t n=comprimento(caminho);copiar_texto(caminho+n,p->nome,sizeof caminho-n);
            n=comprimento(caminho);copiar_texto(caminho+n,".exe",sizeof caminho-n);n=comprimento(caminho);
            if(numero==WIN_CMDLINE){
                if(p->argumentos[0]){caminho[n++]=' ';copiar_texto(caminho+n,p->argumentos,sizeof caminho-n);n=comprimento(caminho);}
                memcpy((void*)(uintptr_t)USUARIO_DADOS,caminho,n+1);ctx->eax=USUARIO_DADOS;return 0;
            }
            if(a[0]&&a[0]!=USUARIO_IMAGEM)return win_falha(p,ctx,6,0);
            if(!a[2]||a[2]>256||!paginacao_escrita_usuario(a[1],a[2]))return win_falha(p,ctx,998,0);
            unsigned copiar=n<a[2]? (unsigned)n:a[2]-1;
            memcpy((void*)(uintptr_t)a[1],caminho,copiar);*(char*)(uintptr_t)(a[1]+copiar)=0;
            if(n>=a[2])return win_falha(p,ctx,122,a[2]);
            ctx->eax=(uint32_t)n;return 0;
        }
        case WIN_FILESIZE:{
            if(a[0]!=3||!p->win_modo)return win_falha(p,ctx,6,0xffffffffu);
            if(a[1]&&!paginacao_escrita_usuario(a[1],4))return win_falha(p,ctx,998,0xffffffffu);
            const entrada_arquivo *e=arquivos_obter(p->win_caminho);if(!e||e->tipo!=1)return win_falha(p,ctx,5,0xffffffffu);
            if(a[1]){uint32_t tam=0;memcpy((void*)(uintptr_t)a[1],&tam,4);}
            ctx->eax=e->tamanho;return 0;
        }
        case WIN_SEEK:{
            if(a[0]!=3||p->win_modo!=1)return win_falha(p,ctx,6,0xffffffffu);
            if(a[2]||a[3]>2)return win_falha(p,ctx,87,0xffffffffu);
            const entrada_arquivo *e=arquivos_obter(p->win_caminho);if(!e||e->tipo!=1)return win_falha(p,ctx,5,0xffffffffu);
            int64_t pos=(int64_t)(a[3]==0?0:a[3]==1?p->win_pos:e->tamanho)+(int32_t)a[1];
            if(pos<0||pos>(int64_t)e->tamanho)return win_falha(p,ctx,87,0xffffffffu);
            p->win_pos=(uint32_t)pos;ctx->eax=p->win_pos;return 0;
        }
        case WIN_HEAP:ctx->eax=0x10003;return 0;
        case WIN_HEAPALLOC:{
            if(a[0]!=0x10003||(a[1]&~8u)||!a[2]||a[2]>USUARIO_GRANDE_PAGINAS*PAGINA)return win_falha(p,ctx,87,0);
            int32_t e=win_alocar_paginas(slot,(a[2]+PAGINA-1)/PAGINA);
            if(e<0)return win_falha(p,ctx,8,0);
            ctx->eax=(uint32_t)e;return 0;
        }
        case WIN_HEAPFREE:
            if(a[0]!=0x10003||a[1]||paginacao_liberar_bloco(slot,a[2]))return win_falha(p,ctx,87,0);
            ctx->eax=1;return 0;
        case WIN_MSG:{
            char titulo[64],texto[64];
            if(a[0]||a[3]||!win_string(a[1],texto,sizeof texto)||!win_string(a[2],titulo,sizeof titulo))
                return win_falha(p,ctx,87,0);
            if(!grafico_dialogo(slot,titulo,texto))return win_falha(p,ctx,8,0);
            brsh_linha("WIN32: MessageBoxA aguardando Enter.");
            ctx->eax=1;p->contexto=*ctx;p->win_dialogo=true;p->info.estado=NAT_DORMINDO;return 1;
        }
    }
    return win_falha(p,ctx,120,0);
}

static void nativo_http_erro(const processo *p,int32_t r){
    char b[12];inteiro_texto(r,b);brsh_linha("");prefixo(p);
    brsh_escrever("P REDE: solicitação indisponível (");brsh_escrever(b);brsh_linha(")");
}
uint32_t nativo_chamada(contexto_usuario *ctx){
    if(atual<0){ctx->eax=(uint32_t)-38;return 0;}
    processo *p=&lista[atual];
    if(++p->info.chamadas>CHAMADAS_MAX){finalizar(p,NAT_FALHOU,-3);return 1;}
    if(ctx->eax>=WIN_EXIT&&ctx->eax<=WIN_HEAPFREE)return win_chamada(p,ctx);
    switch(ctx->eax){
        case 0:finalizar(p,NAT_FINALIZADO,(int32_t)ctx->ebx);return 1;
        case 1:{
            uint32_t e=ctx->ebx,n=ctx->ecx;
            if(n>256){ctx->eax=(uint32_t)-22;return 0;}
            if(!n){ctx->eax=0;return 0;}
            if(!paginacao_leitura_usuario(e,n)){ctx->eax=(uint32_t)-14;return 0;}
            char texto[257];memcpy(texto,(const void*)(uintptr_t)e,n);texto[n]=0;
            for(uint32_t i=0;i<n;i++)if(!texto[i]){ctx->eax=(uint32_t)-22;return 0;}
            brsh_escrever(texto);ctx->eax=n;return 0;
        }
        case 2:ctx->eax=0;p->contexto=*ctx;p->info.estado=NAT_PRONTO;return 1;
        case 3:ctx->eax=p->info.pid;return 0;
        case 4:ctx->eax=relogio_pulsos();return 0;
        case 5:ctx->eax=(uint32_t)arquivo_chamada(p,ctx,false);return 0;
        case 6:ctx->eax=(uint32_t)arquivo_chamada(p,ctx,true);return 0;
        case 7:ctx->eax=(uint32_t)grafico_abrir((unsigned)atual);return 0;
        case 8:ctx->eax=(uint32_t)grafico_retangulo((unsigned)atual,ctx->ebx,ctx->ecx,ctx->edx);return 0;
        case 9:ctx->eax=(uint32_t)grafico_apresentar((unsigned)atual);return 0;
        case 10:ctx->eax=(uint32_t)grafico_ler_tecla((unsigned)atual);return 0;
        case 11:ctx->eax=(uint32_t)grafico_texto((unsigned)atual,ctx->ebx);return 0;
        case 12:
            if(!ctx->ebx||ctx->ebx>1000){ctx->eax=(uint32_t)-22;return 0;}
            p->acordar=relogio_pulsos()+ctx->ebx;ctx->eax=0;p->contexto=*ctx;p->info.estado=NAT_DORMINDO;return 1;
        case 13:ctx->eax=(uint32_t)paginacao_alocar((unsigned)atual,ctx->ebx);return 0;
        case 14:ctx->eax=(uint32_t)paginacao_liberar((unsigned)atual,ctx->ebx,ctx->ecx);return 0;
        case 15:ctx->eax=(uint32_t)rede_socket_abrir((unsigned)atual);return 0;
        case 16:ctx->eax=(uint32_t)rede_socket_estado((unsigned)atual,ctx->ebx);return 0;
        case 17:{
            if(!ctx->edx||ctx->edx>1024){ctx->eax=(uint32_t)-22;return 0;}
            if(!dados_intervalo(ctx->ecx,ctx->edx,false)){ctx->eax=(uint32_t)-14;return 0;}
            ctx->eax=(uint32_t)rede_socket_enviar((unsigned)atual,ctx->ebx,(const uint8_t*)(uintptr_t)ctx->ecx,ctx->edx);return 0;
        }
        case 18:{
            if(!ctx->edx||ctx->edx>256){ctx->eax=(uint32_t)-22;return 0;}
            if(!paginacao_escrita_usuario(ctx->ecx,ctx->edx)){ctx->eax=(uint32_t)-14;return 0;}
            ctx->eax=(uint32_t)rede_socket_ler((unsigned)atual,ctx->ebx,(uint8_t*)(uintptr_t)ctx->ecx,ctx->edx);return 0;
        }
        case 19:ctx->eax=(uint32_t)rede_socket_fechar((unsigned)atual,ctx->ebx);return 0;
        case 20:case 21:{
            uint32_t n=ctx->ecx,e=ctx->ebx;
            if(!n||n>IPC_NOME_MAX){ctx->eax=(uint32_t)-22;return 0;}
            if(!paginacao_leitura_usuario(e,n)){ctx->eax=(uint32_t)-14;return 0;}
            ctx->eax=(uint32_t)(ctx->eax==20?ipc_publicar((unsigned)atual,p->info.pid,(const char*)(uintptr_t)e,n):ipc_localizar((const char*)(uintptr_t)e,n));return 0;
        }
        case 22:{
            uint32_t n=ctx->edx,e=ctx->ecx;
            if(!n||n>IPC_MENSAGEM_MAX){ctx->eax=(uint32_t)-22;return 0;}
            if(!paginacao_leitura_usuario(e,n)){ctx->eax=(uint32_t)-14;return 0;}
            ctx->eax=(uint32_t)ipc_enviar((unsigned)atual,ctx->ebx,(const void*)(uintptr_t)e,n);return 0;
        }
        case 23:{
            uint32_t e=ctx->ebx,cap=ctx->ecx,o=ctx->edx,origem;
            if(!cap||cap>IPC_MENSAGEM_MAX){ctx->eax=(uint32_t)-22;return 0;}
            if(!paginacao_escrita_usuario(e,cap)||!paginacao_escrita_usuario(o,4)){ctx->eax=(uint32_t)-14;return 0;}
            if(e<o+4&&o<e+cap){ctx->eax=(uint32_t)-22;return 0;}
            int32_t n=ipc_receber((unsigned)atual,(void*)(uintptr_t)e,cap,&origem);
            if(n>=0)memcpy((void*)(uintptr_t)o,&origem,4);
            ctx->eax=(uint32_t)n;return 0;
        }
        case 24:ctx->eax=(uint32_t)ipc_fechar((unsigned)atual);return 0;
        case 25:
            if(!ctx->ebx||ctx->ebx>1000){ctx->eax=(uint32_t)-22;return 0;}
            if(!ipc_aberto((unsigned)atual)){ctx->eax=(uint32_t)-13;return 0;}
            if(ipc_pendentes((unsigned)atual)){ctx->eax=0;return 0;}
            p->acordar=relogio_pulsos()+ctx->ebx;p->ipc_espera=true;ctx->eax=0;p->contexto=*ctx;p->info.estado=NAT_DORMINDO;return 1;
        case 26:ctx->eax=fpu_recursos();return 0;
        case 27:ctx->eax=(uint32_t)paginacao_alocar_grande((unsigned)atual,ctx->ebx);return 0;
        case 28:ctx->eax=(uint32_t)paginacao_liberar_grande((unsigned)atual,ctx->ebx,ctx->ecx);return 0;
        case 29:ctx->eax=(uint32_t)criar_filho(p,ctx->ebx,ctx->ecx);return 0;
        case 30:{
            uint32_t pid=ctx->ebx,tempo=ctx->ecx;registro_filho *f=buscar_filho(p,pid);
            if(!f){ctx->eax=(uint32_t)-10;return 0;}
            if(tempo>1000){ctx->eax=(uint32_t)-22;return 0;}
            if(f->terminou){ctx->eax=0;return 0;}
            if(!tempo){ctx->eax=(uint32_t)-11;return 0;}
            p->filho_espera=pid;p->acordar=relogio_pulsos()+tempo;ctx->eax=0;p->contexto=*ctx;p->info.estado=NAT_DORMINDO;return 1;
        }
        case 31:{
            registro_filho *f=buscar_filho(p,ctx->ebx);
            if(!f){ctx->eax=(uint32_t)-10;return 0;}
            if(!f->terminou){ctx->eax=(uint32_t)-11;return 0;}
            if(!paginacao_escrita_usuario(ctx->ecx,sizeof f->resultado)){ctx->eax=(uint32_t)-14;return 0;}
            memcpy((void*)(uintptr_t)ctx->ecx,&f->resultado,sizeof f->resultado);memset(f,0,sizeof *f);ctx->eax=0;return 0;
        }
        case 64:{
            char caminho[CAMINHO_MAX];int32_t r=nome_dados(p,ctx->ebx,caminho);
            ctx->eax=(uint32_t)(r<0?r:arquivo_fd_abrir((unsigned)atual,caminho,ctx->ecx));return 0;
        }
        case 65:case 66:{
            uint32_t n=ctx->edx,e=ctx->ecx;
            if(!n||n>ARQUIVO_FD_BLOCO){ctx->eax=(uint32_t)-22;return 0;}
            bool ler=ctx->eax==65;
            if(!(ler?paginacao_escrita_usuario(e,n):paginacao_leitura_usuario(e,n))){ctx->eax=(uint32_t)-14;return 0;}
            ctx->eax=(uint32_t)(ler?arquivo_fd_ler((unsigned)atual,ctx->ebx,(void*)(uintptr_t)e,n):
                arquivo_fd_gravar((unsigned)atual,ctx->ebx,(const void*)(uintptr_t)e,n));return 0;
        }
        case 67:ctx->eax=(uint32_t)arquivo_fd_buscar((unsigned)atual,ctx->ebx,(int32_t)ctx->ecx,ctx->edx);return 0;
        case 68:ctx->eax=(uint32_t)arquivo_fd_tamanho((unsigned)atual,ctx->ebx);return 0;
        case 69:ctx->eax=(uint32_t)arquivo_fd_fechar((unsigned)atual,ctx->ebx,p->base_dados,p->pasta);return 0;
        case 70:ctx->eax=(uint32_t)arquivo_fd_abortar((unsigned)atual,ctx->ebx);return 0;
        case 71:{
            uint32_t n=(uint32_t)comprimento(p->argumentos),cap=ctx->ecx;
            if(!cap){ctx->eax=n;return 0;}
            if(cap<=n){ctx->eax=(uint32_t)-34;return 0;}
            if(cap>ARGUMENTOS_MAX+1){ctx->eax=(uint32_t)-22;return 0;}
            if(!paginacao_escrita_usuario(ctx->ebx,n+1)){ctx->eax=(uint32_t)-14;return 0;}
            memcpy((void*)(uintptr_t)ctx->ebx,p->argumentos,n+1);ctx->eax=n;return 0;
        }
        case 72:ctx->eax=(uint32_t)argumentos_filho(p,ctx->ebx);return 0;
        case 73:{
            int32_t r=console_usuario_abrir(CONSOLE_DONO_NATIVO,(unsigned)atual);
            if(!r){brsh_linha("");prefixo(p);brsh_linha("Entrada solicitada. Digite no campo APP> (Enter confirma, Esc cancela).");}
            ctx->eax=(uint32_t)r;return 0;
        }
        case 74:{
            int32_t n=console_usuario_status(CONSOLE_DONO_NATIVO,(unsigned)atual);
            if(n<0){if(n==-125)console_usuario_liberar(CONSOLE_DONO_NATIVO,(unsigned)atual);ctx->eax=(uint32_t)n;return 0;}
            if(ctx->ecx<(unsigned)n+1||ctx->ecx>CONSOLE_MAX+1){ctx->eax=(uint32_t)-34;return 0;}
            if(!paginacao_escrita_usuario(ctx->ebx,(unsigned)n+1)){ctx->eax=(uint32_t)-14;return 0;}
            ctx->eax=(uint32_t)console_usuario_ler(CONSOLE_DONO_NATIVO,(unsigned)atual,(char*)(uintptr_t)ctx->ebx,ctx->ecx);return 0;
        }
        case 75:ctx->eax=console_usuario_liberar(CONSOLE_DONO_NATIVO,(unsigned)atual)?0:(uint32_t)-13;return 0;
        case 76:{
            char nome[AMBIENTE_NOME];unsigned i=0;uint32_t e=ctx->ebx,cap=ctx->edx;
            for(;i<AMBIENTE_NOME;i++){
                if(e>UINT32_MAX-i||!paginacao_leitura_usuario(e+i,1)){ctx->eax=(uint32_t)-14;return 0;}
                nome[i]=*(const char*)(uintptr_t)(e+i);if(!nome[i])break;
            }
            if(i==AMBIENTE_NOME||!ambiente_nome_valido(nome)){ctx->eax=(uint32_t)-22;return 0;}
            const char *v=ambiente_obter(&p->ambiente,nome);if(!v){ctx->eax=(uint32_t)-2;return 0;}
            unsigned n=(unsigned)comprimento(v);if(!cap){ctx->eax=n;return 0;}
            if(cap>AMBIENTE_VALOR){ctx->eax=(uint32_t)-22;return 0;}
            if(cap<=n){ctx->eax=(uint32_t)-34;return 0;}
            if(!paginacao_escrita_usuario(ctx->ecx,n+1)){ctx->eax=(uint32_t)-14;return 0;}
            memcpy((void*)(uintptr_t)ctx->ecx,v,n+1);ctx->eax=n;return 0;
        }

        case 77:ctx->eax=(uint32_t)grafico_ler_clique((unsigned)atual);return 0;
        case 78:ctx->eax=(uint32_t)grafico_fechar_slot((unsigned)atual);return 0;
        case 79:ctx->eax=(uint32_t)grafico_linha_slot((unsigned)atual,ctx->ebx,ctx->ecx,ctx->edx);return 0;
        case 80:ctx->eax=(uint32_t)grafico_circulo_slot((unsigned)atual,ctx->ebx,ctx->ecx,ctx->edx);return 0;
        case 81:{
            unsigned n=(unsigned)comprimento(p->nome),cap=ctx->ecx;
            if(!cap){ctx->eax=n;return 0;}
            if(cap>BRX_NOME_MAX){ctx->eax=(uint32_t)-22;return 0;}
            if(cap<=n){ctx->eax=(uint32_t)-34;return 0;}
            if(!paginacao_escrita_usuario(ctx->ebx,n+1)){ctx->eax=(uint32_t)-14;return 0;}
            memcpy((void*)(uintptr_t)ctx->ebx,p->nome,n+1);ctx->eax=n;return 0;
        }
        case 82:ctx->eax=(uint32_t)dados_listar(p,ctx->ebx,ctx->ecx);return 0;
        case 83:ctx->eax=(uint32_t)dados_mudar(p,ctx->ebx,0,false);return 0;
        case 84:ctx->eax=(uint32_t)dados_mudar(p,ctx->ebx,ctx->ecx,true);return 0;
        case 85:ctx->eax=(uint32_t)dados_anexar(p,ctx->ebx,ctx->ecx,ctx->edx);return 0;
        case 86:ctx->eax=(uint32_t)dados_tamanho_texto(p,ctx->ebx);return 0;
        case 87:ctx->eax=(uint32_t)dados_trecho_texto(p,ctx->ebx,ctx->ecx);return 0;
        case 88:{
            if(ctx->ecx<20||ctx->ecx>256){ctx->eax=(uint32_t)-22;return 0;}
            if(!paginacao_escrita_usuario(ctx->ebx,20)){ctx->eax=(uint32_t)-14;return 0;}
            data_rtc d;char b[20];if(!rtc_agora(&d)){ctx->eax=(uint32_t)-5;return 0;}
            rtc_formatar(&d,b);memcpy((void*)(uintptr_t)ctx->ebx,b,sizeof b);ctx->eax=19;return 0;
        }
        case 89:ctx->eax=(uint32_t)grafico_ler_ponteiro((unsigned)atual);return 0;
        case 90:{ /* GET: URL copiada e validada antes de abrir recurso. */
            char url[WEB_URL_MAX];uint32_t n=ctx->ecx,e=ctx->ebx;int32_t r=-22;
            if(n&&n<sizeof url){
                if(!paginacao_leitura_usuario(e,n))r=-14;
                else{
                    memcpy(url,(const void*)(uintptr_t)e,n);url[n]=0;
                    if(comprimento(url)==n)r=p_http_iniciar(P_HTTP_DONO_BRX|p->info.pid,url);
                }
            }
            if(r<0)nativo_http_erro(p,r);
            ctx->eax=(uint32_t)r;return 0;
        }
        case 91:{
            uint32_t cap=ctx->ecx,e=ctx->ebx,trecho=ctx->edx;
            if(cap!=512||trecho>1){ctx->eax=(uint32_t)-22;return 0;}
            if(!dados_intervalo(e,cap,true)){ctx->eax=(uint32_t)-14;return 0;}
            char dados[512];bool parcial=false;
            int32_t r=p_http_atualizar(P_HTTP_DONO_BRX|p->info.pid,dados,sizeof dados,trecho!=0,&parcial);
            if(r>=0){
                if((unsigned)r>=sizeof dados){p_http_cancelar(P_HTTP_DONO_BRX|p->info.pid);r=-75;}
                else{
                    memcpy((void*)(uintptr_t)e,dados,(size_t)r+1);
                    if(parcial){brsh_linha("");prefixo(p);brsh_linha("P REDE: trecho parcial (limite de 511 bytes)");}
                }
            }
            if(r<0&&r!=-11)nativo_http_erro(p,r);
            ctx->eax=(uint32_t)r;return 0;
        }
        case 92:p_http_cancelar(P_HTTP_DONO_BRX|p->info.pid);ctx->eax=0;return 0;
        default:ctx->eax=(uint32_t)-38;return 0;
    }
}
void nativo_excecao(uint32_t vetor,uint32_t erro,uint32_t eip){
    if(atual<0){falha_processador();return;}
    processo *p=&lista[atual];p->info.vetor=vetor;p->info.erro=erro;p->info.referencia=eip;
    if(vetor==14)__asm__ volatile("mov %%cr2,%0":"=r"(p->info.referencia));
    prefixo(p);brsh_escrever("Falha isolada: vetor ");brsh_numero(vetor);brsh_escrever(" código ");brsh_numero(erro);brsh_linha("");
    p->info.estado=NAT_FALHOU;p->info.retorno=-1;
}
uint32_t nativo_ultimo_pid(void){return proximo_pid-100?proximo_pid-1:0;}
uint32_t nativos_ativos(void){uint32_t n=0;for(unsigned i=0;i<NATIVOS_MAX;i++)if(vivo(lista[i].info.estado))n++;return n;}
const info_nativo *nativo_info(unsigned i){
    if(i>=NATIVOS_MAX||lista[i].info.estado==NAT_LIVRE)return 0;
    lista[i].info.ipc_pendentes=ipc_pendentes(i);return &lista[i].info;
}
void nativos_ipc_status(void){
    brsh_linha("IPC: canais públicos locais | fila privada por processo");
    unsigned n=0;
    for(unsigned i=0;i<NATIVOS_MAX;i++)if(vivo(lista[i].info.estado)&&ipc_aberto(i)){
        n++;brsh_numero(lista[i].info.pid);brsh_escrever(" | ");brsh_escrever(ipc_nome(i));brsh_escrever(" | mensagens: ");brsh_numero(ipc_pendentes(i));brsh_linha(" / 8");
    }
    n+=programas_ipc_status();
    if(!n)brsh_linha("IPC: nenhum canal aberto.");
}
bool nativo_encerrar(uint32_t pid){for(unsigned i=0;i<NATIVOS_MAX;i++)if(lista[i].info.pid==pid&&(lista[i].info.estado==NAT_PRONTO||lista[i].info.estado==NAT_DORMINDO)){finalizar(&lista[i],NAT_PARADO,-1);liberar_recursos(i);return true;}return false;}
