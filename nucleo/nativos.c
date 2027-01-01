#include "nativos.h"
#include "arquitetura.h"
#include "brsh.h"
#include "brx.h"
#include "executavel.h"
#include "win32.h"
#include "arquivos.h"
#include "grafico_nativo.h"
#include "rede.h"
#include "nativos_dados.h"
#define FATIAS_MAX 3000u
#define CHAMADAS_MAX 1000000u
typedef struct {info_nativo info;contexto_usuario contexto;uint32_t acordar;unsigned tipo;const char *base_dados;bool win_dialogo;uint32_t win_erro,win_modo,win_pos;char win_caminho[CAMINHO_MAX];char nome[BRX_NOME_MAX],pasta[CAMINHO_MAX];} processo;
static processo lista[NATIVOS_MAX];
static int atual=-1;
static unsigned rodada=0;
static uint32_t proximo_pid=100;
extern void entrar_usuario(contexto_usuario *ctx,uint32_t cr3);
static void prefixo(const processo *p){brsh_escrever("[NATIVO ");brsh_numero(p->info.pid);brsh_escrever("] ");}
static bool vivo(estado_nativo e){return e==NAT_PRONTO||e==NAT_EXECUTANDO||e==NAT_DORMINDO;}
static void finalizar(processo *p,estado_nativo estado,int32_t r){
    p->info.estado=estado;p->info.retorno=r;char b[12];inteiro_texto(r,b);
    prefixo(p);brsh_escrever(estado==NAT_FINALIZADO?"Encerrado, retorno ":"Interrompido, código ");brsh_linha(b);
}
static const binario_nativo *buscar_binario(const char *nome){
    for(unsigned i=0;i<sizeof binarios/sizeof binarios[0];i++)if(iguais_sem_caixa(nome,binarios[i].nome))return &binarios[i];
    return 0;
}
static bool iniciar_codigo(const char *nome,const void *codigo,size_t tamanho,uint32_t entrada,bool disco,const imagem_exec *img){
    unsigned slot=0;while(slot<NATIVOS_MAX&&vivo(lista[slot].info.estado))slot++;
    if(slot>=NATIVOS_MAX){brsh_linha("Limite de processos nativos.");return false;}
    if(entrada>=tamanho||!paginacao_processo(slot,codigo,tamanho))return false;
    if(img&&!paginacao_carregar_imagem(slot,img->dados,img->permissoes)){paginacao_encerrar(slot);brsh_linha("Memória insuficiente para a imagem.");return false;}
    grafico_resetar(slot);processo *p=&lista[slot];memset(p,0,sizeof *p);p->info.pid=proximo_pid++;
    copiar_texto(p->nome,nome,sizeof p->nome);p->info.nome=p->nome;p->info.estado=NAT_PRONTO;
    p->tipo=img?img->tipo:0;
    if(disco){p->base_dados=p->tipo==EXEC_ELF?ELF_DADOS:p->tipo==EXEC_PE?PE_DADOS:BRX_DADOS;copiar_texto(p->pasta,p->base_dados,sizeof p->pasta);size_t n=comprimento(p->pasta);p->pasta[n++]='/';copiar_texto(p->pasta+n,nome,sizeof p->pasta-n);}
    p->contexto.eip=img?img->entrada:USUARIO_CODIGO+entrada;p->contexto.cs=0x1b;p->contexto.eflags=0x202;p->contexto.esp=USUARIO_TOPO;p->contexto.ss=0x23;
    if(img&&img->tipo==EXEC_PE&&img->base_preferida!=USUARIO_IMAGEM){brsh_escrever("PE32: referências realocadas: ");brsh_numero(img->realocacoes);brsh_linha("");}
    prefixo(p);brsh_escrever(img?(img->tipo==EXEC_ELF?"Carregado do disco ELF32: ":"Carregado do disco PE32: "):disco?"Carregado do disco BRX: ":"Criado em modo usuário: ");brsh_linha(nome);return true;
}
bool nativo_iniciar(const char *nome){const binario_nativo *b=buscar_binario(nome);return b&&iniciar_codigo(b->nome,b->codigo,b->tamanho,0,false,0);}
bool nativo_instalar(const char *nome){
    const binario_nativo *b=buscar_binario(nome);
    if(!b){brsh_linha("Aplicativo não encontrado no catálogo.");return false;}
    if(!brx_instalar(b->nome,b->codigo,b->tamanho)){brsh_linha(brx_erro());return false;}return true;
}
bool nativo_iniciar_arquivo(const char *caminho){
    char nome[BRX_NOME_MAX];
    if(!app_identidade(caminho,nome)){brsh_linha("Executáveis devem estar em /apps/<nome>.brx|.elf|.exe");return false;}
    const entrada_arquivo *e=arquivos_obter(caminho);
    if(!e||e->tipo!=1){brsh_linha("Aplicativo BRX não encontrado.");return false;}
    unsigned tipo=executavel_tipo(caminho);
    if(tipo){const imagem_exec *img=executavel_preparar(tipo,e->dados,e->tamanho);if(!img){brsh_linha(executavel_erro());return false;}const uint8_t vazio[]={0x0f,0x0b};return iniciar_codigo(nome,vazio,sizeof vazio,0,true,img);}
    const uint8_t *codigo;uint32_t n,entrada;
    if(!brx_validar(e->dados,e->tamanho,&codigo,&n,&entrada)){brsh_linha(brx_erro());return false;}
    return iniciar_codigo(nome,codigo,n,entrada,true,0);
}
void nativos_executar(void){
    // Fatias determinadas pelo PIT: aplicativos em anel 3 podem rodar sem ceder.
    for(unsigned i=0;i<NATIVOS_MAX;i++){
        unsigned s=rodada;rodada=(rodada+1)%NATIVOS_MAX;
        processo *p=&lista[s];
        if(p->info.estado==NAT_DORMINDO){
            if(p->win_dialogo){int32_t tecla=grafico_ler_tecla(s);if(tecla==10||tecla==13||tecla==32||tecla==265){p->win_dialogo=false;p->info.estado=NAT_PRONTO;}}
            else if((int32_t)(relogio_pulsos()-p->acordar)>=0)p->info.estado=NAT_PRONTO;
        }
        if(p->info.estado!=NAT_PRONTO)continue;
        atual=(int)s;p->info.estado=NAT_EXECUTANDO;
        entrar_usuario(&p->contexto,paginacao_diretorio(s));
        atual=-1;if(!vivo(p->info.estado)){rede_socket_liberar(s);paginacao_encerrar(s);}return;
    }
}
void nativo_relogio(contexto_usuario *ctx){
    if(atual<0)return;
    processo *p=&lista[atual];p->contexto=*ctx;p->info.fatias++;
    if(p->info.fatias>=FATIAS_MAX)finalizar(p,NAT_FALHOU,-2);
    else p->info.estado=NAT_PRONTO;
}
static int32_t nome_dados(const processo *p,uint32_t e,char *caminho){
    if(!p->pasta[0])return -13;
    char nome[32];unsigned i;
    for(i=0;i<sizeof nome;i++){
        if(!paginacao_leitura_usuario(e+i,1))return -14;
        char c=*(const char*)(uintptr_t)(e+i);nome[i]=c;
        if(!c)break;
        if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||(c=='.'&&i&&nome[i-1]!='.')))return -22;
    }
    if(!i||i==sizeof nome||app_extensao(nome))return -22;
    size_t n=comprimento(p->pasta);if(n+1+i>=CAMINHO_MAX)return -22;
    copiar_texto(caminho,p->pasta,CAMINHO_MAX);caminho[n++]='/';copiar_texto(caminho+n,nome,CAMINHO_MAX-n);return 0;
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
            if(a[0]||!a[1]||a[1]>USUARIO_HEAP_PAGINAS*PAGINA||a[2]!=0x3000||a[3]!=4)return win_falha(p,ctx,87,0);
            int32_t e=paginacao_alocar(slot,(a[1]+PAGINA-1)/PAGINA);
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
            char caminho[64];copiar_texto(caminho,"C:\\apps\\",sizeof caminho);
            size_t n=comprimento(caminho);copiar_texto(caminho+n,p->nome,sizeof caminho-n);
            n=comprimento(caminho);copiar_texto(caminho+n,".exe",sizeof caminho-n);n=comprimento(caminho);
            if(numero==WIN_CMDLINE){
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
            if(a[0]!=0x10003||(a[1]&~8u)||!a[2]||a[2]>USUARIO_HEAP_PAGINAS*PAGINA)return win_falha(p,ctx,87,0);
            int32_t e=paginacao_alocar(slot,(a[2]+PAGINA-1)/PAGINA);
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

uint32_t nativo_chamada(contexto_usuario *ctx){
    if(atual<0){ctx->eax=(uint32_t)-38;return 0;}
    processo *p=&lista[atual];
    if(++p->info.chamadas>CHAMADAS_MAX){finalizar(p,NAT_FALHOU,-3);return 1;}
    if(ctx->eax>=WIN_EXIT&&ctx->eax<=WIN_HEAPFREE)return win_chamada(p,ctx);
    switch(ctx->eax){
        case 0:finalizar(p,NAT_FINALIZADO,(int32_t)ctx->ebx);return 1;
        case 1:{
            uint32_t e=ctx->ebx,n=ctx->ecx;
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
            if(!paginacao_leitura_usuario(ctx->ecx,ctx->edx)){ctx->eax=(uint32_t)-14;return 0;}
            ctx->eax=(uint32_t)rede_socket_enviar((unsigned)atual,ctx->ebx,(const uint8_t*)(uintptr_t)ctx->ecx,ctx->edx);return 0;
        }
        case 18:{
            if(!paginacao_escrita_usuario(ctx->ecx,ctx->edx)){ctx->eax=(uint32_t)-14;return 0;}
            ctx->eax=(uint32_t)rede_socket_ler((unsigned)atual,ctx->ebx,(uint8_t*)(uintptr_t)ctx->ecx,ctx->edx);return 0;
        }
        case 19:ctx->eax=(uint32_t)rede_socket_fechar((unsigned)atual,ctx->ebx);return 0;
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
uint32_t nativos_ativos(void){uint32_t n=0;for(unsigned i=0;i<NATIVOS_MAX;i++)if(vivo(lista[i].info.estado))n++;return n;}
const info_nativo *nativo_info(unsigned i){return i<NATIVOS_MAX&&lista[i].info.estado!=NAT_LIVRE?&lista[i].info:0;}
bool nativo_encerrar(uint32_t pid){for(unsigned i=0;i<NATIVOS_MAX;i++)if(lista[i].info.pid==pid&&(lista[i].info.estado==NAT_PRONTO||lista[i].info.estado==NAT_DORMINDO)){finalizar(&lista[i],NAT_PARADO,-1);rede_socket_liberar(i);paginacao_encerrar(i);return true;}return false;}
