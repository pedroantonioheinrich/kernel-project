#include "brsh.h"
#include "identidade.h"
#include "video.h"
#include "tema.h"
#include "rtc.h"
#include "clipboard.h"
#include "entrada.h"
#include "arquitetura.h"
#include "memoria.h"
#include "tarefas.h"
#include "area_trabalho.h"
#include "navegador.h"
#include "aplicativos.h"
#include "arquivos.h"
#include "programas.h"
#include "manual.h"
#include "nativos.h"
#include "console_usuario.h"
#include "brx.h"
#include "executavel.h"
#include "rede.h"
#include "driver.h"
#include "midia_fat.h"
#include "fpu.h"
#include "shell_pt.h"
#include "shell_formato.h"
extern int lp_programa(void);
#define COLUNAS 88
#define LINHAS 256
#define TAM_LINHA 160
#define MAX_HISTORICO 500
static uint8_t saida[LINHAS][COLUNAS];
static unsigned linha,coluna,largura_saida=COLUNAS,primeira_saida,rolagem_saida,pagina_saida=16;
static char entrada[TAM_LINHA];
static size_t tamanho,cursor;
static char historico[MAX_HISTORICO][TAM_LINHA];
static unsigned num_historico;
static int pos_historico=-1;
static bool busca_historico;static char hist_consulta[64];static unsigned hist_tam;static int hist_encontrado=-1;
static char pasta_atual[CAMINHO_MAX]="/",pasta_anterior[CAMINHO_MAX]="/";
static unsigned status_shell,status_legado;
#define VAR_MAX 24u
#define VAR_NOME 32u
#define VAR_VALOR 96u
typedef struct {char nome[VAR_NOME],valor[VAR_VALOR];bool exportada;} variavel_shell;
static variavel_shell variaveis[VAR_MAX];
static bool leitura_pendente;
static char leitura_nome[VAR_NOME],status_texto[12];
#define SCRIPT_MAX 8192u
#define SCRIPT_LINHAS_MAX 128u
#define SCRIPT_ARGS_MAX 9u
#define SCRIPT_NINHO_MAX 16u
#define SCRIPT_PASSOS_MAX 4096u
enum {SC_VAZIO,SC_COMANDO,SC_SE,SC_SENAO,SC_FIM_SE,SC_ENQUANTO,SC_FIM_ENQUANTO,SC_PARE,SC_CONTINUE};
typedef struct {uint16_t ini,fim,salto;uint8_t tipo,off;} script_instr;
static struct {
    bool ativo,continuar,encerrar,checar,avaliando;
    unsigned pc,total,tam,linha,argc,passos,condicao;
    script_instr instr[SCRIPT_LINHAS_MAX];
    char nome[CAMINHO_MAX],args[SCRIPT_ARGS_MAX][VAR_VALOR],texto[SCRIPT_MAX+1];
} script;
static void executar(char *comando);
static bool var_definir(const char *n,const char *v,bool exportar);
/* Espera cooperativa e continuação de uma sequência suspensa. */
static char ultimo_trabalho[16],espera_tipo;
static uint32_t espera_pid;
static struct {bool ativo;unsigned proximo;shell_sequencia seq;char comando[TAM_LINHA];} continuacao;


#define FLUXO_MAX 4096u
typedef struct {char texto[FLUXO_MAX+1];unsigned n;bool excedeu;} fluxo_texto;
static fluxo_texto fluxo_saida,fluxo_erro,fluxo_anterior,fluxo_entrada;
static bool fluxo_capturando,fluxo_mesclar;
static const char *fluxo_in;
static void fluxo_adicionar(fluxo_texto *f,const char *s){
    while(*s){
        if(f->n>=FLUXO_MAX){f->excedeu=true;return;}
        f->texto[f->n++]=*s++;
    }
    f->texto[f->n]=0;
}
bool brsh_pasta_em_uso(const char *caminho){return arquivos_subarvore(caminho,pasta_atual);}
static void nova_linha(void){
    coluna=0;
    if(linha+1<LINHAS)linha++;
    else primeira_saida=(primeira_saida+1)%LINHAS;
    memset(saida[(primeira_saida+linha)%LINHAS],0,COLUNAS);
    if(rolagem_saida&&rolagem_saida<linha)rolagem_saida++;

}
static void saida_caractere(uint8_t c){
    if(c=='\n'){nova_linha();return;}if(c=='\r'){coluna=0;return;}if(c=='\t')c=' ';
    if(coluna>=largura_saida)nova_linha();
    saida[(primeira_saida+linha)%LINHAS][coluna++]=c;
}
void brsh_escrever(const char *s){if(fluxo_capturando){fluxo_adicionar(&fluxo_saida,s);return;}serial_texto(s);while(*s)saida_caractere(ler_grafema(&s));area_sujar();}
void brsh_linha(const char *s){brsh_escrever(s);brsh_escrever("\n");}
static void brsh_erro(const char *s){
    if(fluxo_capturando)fluxo_adicionar(fluxo_mesclar?&fluxo_saida:&fluxo_erro,s);
    else brsh_escrever(s);
}
void brsh_numero(uint32_t n){char b[12];numero_texto(n,b);brsh_escrever(b);}
void brsh_limpar(void){memset(saida,0,sizeof saida);linha=coluna=primeira_saida=rolagem_saida=0;area_sujar();}
void brsh_iniciar(void){
    int colunas=(video_largura()-42)/LARGURA_FONTE;if(colunas>30&&colunas<COLUNAS)largura_saida=(unsigned)colunas;
    var_definir("PATH","/apps",true);
    brsh_limpar();brsh_linha(SISTEMA_NOME " | terminal brsh");
    brsh_linha("Digite AJUDA para os comandos ou MANUAL (F9) para aprender.");brsh_linha("");
    serial_linha("BRSH: pronto");
}
static void registrar(const char *s){
    if(num_historico==MAX_HISTORICO){memmove(historico[0],historico[1],(MAX_HISTORICO-1)*TAM_LINHA);num_historico--;}
    copiar_texto(historico[num_historico++],s,TAM_LINHA);
}
static char *pular_espacos(char *s){while(*s==' '||*s=='\t')s++;return s;}
static void ajuda(void){
    brsh_linha("COMANDOS DISPONÍVEIS");
    brsh_linha("AJUDA                 Mostra esta lista");
    brsh_linha("MANUAL [termo]         Abre manual ou busca um termo");
    brsh_linha("IMPRIMIR <texto>       Exibe uma mensagem");
    brsh_linha("LIMPAR / SOBRE         Limpa / informações do sistema");
    brsh_linha("MEMORIA / TEMPO        Heap e tempo de atividade");
    brsh_linha("TAREFAS / HISTORICO    Tarefas e histórico da sessão");
    brsh_linha("TECLADO US|ABNT2       Altera o mapa de teclas");
    brsh_linha("EDITOR / CALCULADORA / MONITOR");
    brsh_linha("P                      Executa programa P integrado");
    brsh_linha("LISTAR [pasta] / CAMINHO / ENTRAR <pasta>");
    brsh_linha("PASTA <nome> / VER <arquivo> / APAGAR <nome>");
    brsh_linha("COPIAR / MOVER / RENOMEAR <origem> <destino>");
    brsh_linha("VOLUME / MIGRAR / MIGRAR3  Capacidade e atualização");
    brsh_linha("EDITOR <arquivo>       Abre/cria arquivo (F5 guarda)");
    brsh_linha("EXECUTAR <arquivo.lp|.brx|.elf|.exe>  Executa aplicativo");
    brsh_linha("INSTALAR <nome> / IMPORTAR / APLICATIVOS");
    brsh_linha("FAT / FATLISTAR [pasta] / FATVER <arquivo>");
    brsh_linha("FATCOPIAR <origem> <destino> / FATAPP <origem> <nome>");
    brsh_linha("PROGRAMAS / PARAR <id>  Gerencia programas P");
    brsh_linha("IPC / NATIVO IPCDUPLA / NATIVO IPCTESTE");
    brsh_linha("FPU / NATIVO FPUDUPLA / NATIVO FLUTUANTE");
    brsh_linha("NATIVO LANCADOR       Criação de processos filhos");
    brsh_linha("EXEMPLO [nome] - lista exemplos ou abre no Furya Code");
    brsh_linha("NATIVO <nome> / PROCESSOS / ENCERRAR <pid>");
    brsh_linha("REDE / DHCP / PING    Rede virtual e endereço DHCP");
    brsh_linha("DNS domínio          Resolve IPv4 público (REDE=3)");
    brsh_linha("UDP / BAIXAR ola.txt   Estatísticas e TFTP local");
    brsh_linha("TCP / HTTP             TCP e cliente HTTP local");
    brsh_linha("PAGINAS / NATIVO MEMGRANDE / NATIVO MEMDUPLA");
    brsh_linha("PCI / DRIVERS / DRIVER <nome>  Laboratório de drivers");
    brsh_linha("PROTECAO               Estado da paginação e anel 3");
    brsh_linha("F1-F4: aplicativos. F8: arquivos. F9: manual. F10: gráficos. F11: navegador.");
}
static bool resolver(const char *arg,char *p){
    if(!*arg||!caminho_resolver(pasta_atual,arg,p)){brsh_linha("Informe um caminho válido.");status_legado=2;return false;}return true;
}
static void listar(const char *p){
    if(!arquivos_diretorio(p)){brsh_linha("Pasta não existe.");return;}
    brsh_escrever("Conteúdo de ");brsh_linha(p);
    for(unsigned i=0;i<ARQ_MAX;i++){
        const entrada_arquivo *e=arquivos_indice(i);if(!e||!arquivos_filho(p,e->caminho))continue;
        brsh_escrever(e->tipo==2?"[PASTA] ":app_extensao(e->caminho)?"[APP]   ":"[ARQ]   ");brsh_escrever(e->caminho);
        if(e->tipo==1){brsh_escrever("  ");brsh_numero(e->tamanho);brsh_escrever(" B");}brsh_linha("");
    }
}
static void volume(void){
    brsh_escrever("Volume BRFS");brsh_numero(arquivos_versao());brsh_linha(arquivos_persistentes()?" | persistente":" | sem gravação persistente");
    brsh_escrever("Entradas: ");brsh_numero(arquivos_entradas_usadas());brsh_escrever(" / ");brsh_numero(arquivos_entradas_limite());brsh_linha("");
    brsh_escrever("Limite por arquivo: ");brsh_numero(arquivos_limite_bytes());brsh_linha(" bytes");
    brsh_escrever("Conteúdo armazenado: ");brsh_numero(arquivos_bytes_usados());brsh_linha(" bytes");
    if(arquivos_versao()==1&&arquivos_persistentes())brsh_linha("MIGRAR amplia o volume sem sobrescrever os bancos BRFS1.");
    if(arquivos_versao()==2&&arquivos_persistentes())brsh_linha(arquivos_pode_brfs3()?"MIGRAR3 disponível; bancos BRFS1/2 serão preservados.":"Para BRFS3, feche QEMU e use make ampliar-disco no Nobara.");
}
static bool caminho_reservado(const char *p){
    return !strcmp(p,BRX_PASTA)||!strcmp(p,BRX_DADOS)||!strcmp(p,ELF_DADOS)||!strcmp(p,PE_DADOS)||app_extensao(p);
}
static void transferir(char *arg,bool mover){
    char *destino=arg;while(*destino&&*destino!=' '&&*destino!='\t')destino++;
    if(!*destino){brsh_linha("Uso: COPIAR ou MOVER <origem> <destino>");return;}
    *destino++=0;destino=pular_espacos(destino);
    char origem_abs[CAMINHO_MAX],destino_abs[CAMINHO_MAX];
    if(!resolver(arg,origem_abs)||!resolver(destino,destino_abs))return;
    if(caminho_reservado(origem_abs)||caminho_reservado(destino_abs)){brsh_linha("Pastas do sistema e BRX não podem ser copiados ou movidos por este comando.");return;}
    if(mover&&arquivos_subarvore(origem_abs,pasta_atual)){brsh_linha("Saia da pasta atual antes de movê-la.");return;}
    if(!editor_pode_mover(mover?origem_abs:0,destino_abs)){brsh_linha("Guarde o documento atual ou escolha outro destino.");return;}
    if(mover?arquivos_mover(origem_abs,destino_abs):arquivos_copiar(origem_abs,destino_abs)){
        editor_atualizar_mudanca(mover?origem_abs:0,destino_abs);brsh_escrever(mover?"Movido: ":"Copiado: ");brsh_linha(destino_abs);
    }else brsh_linha(arquivos_erro());
}
static bool pid_ler(const char *s,uint32_t *n){*n=0;if(!*s)return false;while(*s){if(*s<'0'||*s>'9'||*n>429496729u||(*n==429496729u&&*s>'5'))return false;*n=*n*10u+(uint32_t)(*s++-'0');}return true;}
static void listar_programas(void){
    const char *estados[]={"Livre","Executando","Finalizado","Falhou","Parado"};
    brsh_linha("Programas P (máquina virtual):");
    for(unsigned i=0;i<PROG_MAX;i++){const info_programa *p=programa_info(i);if(!p)continue;
        brsh_numero(p->pid);brsh_escrever(" | ");brsh_escrever(p->depuracao_pausada&&p->estado==PROG_EXECUTANDO?"Pausado DEP":estados[p->estado]);brsh_escrever(" | ");brsh_linha(p->nome);}
}
static void listar_nativos(void){
    const char *estados[]={"Livre","Pronto","Executando","Finalizado","Falhou","Parado","Dormindo"};
    brsh_linha("Processos nativos x86 (anel 3):");
    for(unsigned i=0;i<NATIVOS_MAX;i++){const info_nativo *p=nativo_info(i);if(!p)continue;
        brsh_numero(p->pid);brsh_escrever(" | ");brsh_escrever(estados[p->estado]);brsh_escrever(" | ");brsh_escrever(p->nome);
        brsh_escrever(" | fatias: ");brsh_numero(p->fatias);brsh_escrever(" | chamadas: ");brsh_numero(p->chamadas);if(p->pai){brsh_escrever(" | pai: ");brsh_numero(p->pai);}brsh_linha("");
    }
}
static bool var_nome_valido(const char *n){
    if(!n||!*n||comprimento(n)>=VAR_NOME)return false;
    for(unsigned i=0;n[i];i++){
        char c=n[i];if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_'||(i&&c>='0'&&c<='9')))return false;
    }return true;
}
static bool var_reservada(const char *n){return !strcmp(n,"PWD")||!strcmp(n,"OLDPWD")||!strcmp(n,"HOME")||!strcmp(n,"PID");}
static int var_buscar(const char *n){for(unsigned i=0;i<VAR_MAX;i++)if(variaveis[i].nome[0]&&!strcmp(variaveis[i].nome,n))return (int)i;return -1;}
static const char *var_obter(const char *n,void *ctx){
    (void)ctx;
    if(!strcmp(n,"PWD"))return pasta_atual;
    if(!strcmp(n,"OLDPWD"))return pasta_anterior;
    if(!strcmp(n,"HOME"))return "/";
    if(!strcmp(n,"$")||!strcmp(n,"PID"))return "1";
    if(!strcmp(n,"?")){numero_texto(status_shell,status_texto);return status_texto;}
    if(!strcmp(n,"!"))return ultimo_trabalho;
    if(script.ativo){
        if(!strcmp(n,"#")){numero_texto(script.argc,status_texto);return status_texto;}
        if(n[0]>='0'&&n[0]<='9'&&!n[1]){
            unsigned k=(unsigned)(n[0]-'0');return !k?script.nome:k<=script.argc?script.args[k-1]:"";
        }
    }
    int i=var_buscar(n);return i>=0?variaveis[i].valor:"";
}
/* PATH é uma lista de diretórios absolutos canônicos do BRFS; vazio desativa
 * a busca. Componentes vazios e relativos jamais significam a pasta atual. */
static bool path_componente(const char **cursor,char *dir){
    const char *p=*cursor,*ini=p;while(*p&&*p!=':')p++;
    unsigned n=(unsigned)(p-ini);if(!n||n>=CAMINHO_MAX||*ini!='/')return false;
    memcpy(dir,ini,n);dir[n]=0;char normal[CAMINHO_MAX];
    if(!caminho_resolver("/",dir,normal)||strcmp(dir,normal))return false;
    if(*p==':'&&!p[1])return false;
    *cursor=*p?p+1:p;return true;
}
static bool path_valido(const char *v){
    char dir[CAMINHO_MAX];while(*v)if(!path_componente(&v,dir))return false;return true;
}
static bool var_definir(const char *n,const char *v,bool exportar){
    if(!var_nome_valido(n)||var_reservada(n)||comprimento(v)>=VAR_VALOR||(!strcmp(n,"PATH")&&!path_valido(v)))return false;
    int i=var_buscar(n);
    if(i<0){for(unsigned k=0;k<VAR_MAX;k++)if(!variaveis[k].nome[0]){i=(int)k;break;}}
    if(i<0)return false;
    copiar_texto(variaveis[i].nome,n,VAR_NOME);copiar_texto(variaveis[i].valor,v,VAR_VALOR);
    if(exportar)variaveis[i].exportada=true;
    return true;
}
void brsh_ambiente_exportar(ambiente_processo *ambiente){
    memset(ambiente,0,sizeof *ambiente);
    ambiente_definir(ambiente,"HOME","/");ambiente_definir(ambiente,"PWD",pasta_atual);ambiente_definir(ambiente,"OLDPWD",pasta_anterior);
    for(unsigned i=0;i<VAR_MAX;i++)if(variaveis[i].nome[0]&&variaveis[i].exportada)
        ambiente_definir(ambiente,variaveis[i].nome,variaveis[i].valor);
}
static int pt_erro(const char *s,int codigo){if(codigo){brsh_erro(s);brsh_erro("\n");}else brsh_linha(s);return codigo;}
static bool pt_reservado(const char *p){
    return arquivos_subarvore(BRX_PASTA,p)||arquivos_subarvore(BRX_DADOS,p)||
           arquivos_subarvore(ELF_DADOS,p)||arquivos_subarvore(PE_DADOS,p)||app_extensao(p);
}
static int pt_ir(const char *alvo){
    char p[CAMINHO_MAX];
    if(!strcmp(alvo,"-"))copiar_texto(p,pasta_anterior,sizeof p);
    else if(!caminho_resolver(pasta_atual,alvo,p))return pt_erro("Informe um caminho válido.",2);
    if(!arquivos_diretorio(p))return pt_erro("Pasta não existe.",1);
    copiar_texto(pasta_anterior,pasta_atual,sizeof pasta_anterior);copiar_texto(pasta_atual,p,sizeof pasta_atual);brsh_linha(pasta_atual);return 0;
}
static int pt_imprimir(char **v,unsigned n){
    bool nova=true,esc=false,erro_saida=false,sep_escolhido=false;const char *sep=" ",*modelo=0;unsigned i=1;
    while(i<n){
        const char *o=v[i];
        if(!strcmp(o,"--")){i++;break;}
        if(iguais_sem_caixa(o,"-N")||iguais_sem_caixa(o,"--SEM-NOVA-LINHA"))nova=false;
        else if(iguais_sem_caixa(o,"-E")||iguais_sem_caixa(o,"--SEQUENCIAS"))esc=true;
        else if(iguais_sem_caixa(o,"--SEPARADOR")){if(++i==n)return pt_erro("Uso: IMPRIMIR --SEPARADOR texto argumentos",2);sep=v[i];sep_escolhido=true;}
        else if(iguais_sem_caixa(o,"--AJUDA"))return pt_erro("IMPRIMIR [-N] [-E] [--SEPARADOR texto] [--FORMATO modelo] [--] [texto ...]",0);
        else if(iguais_sem_caixa(o,"--ERRO"))erro_saida=true;
        else if(iguais_sem_caixa(o,"--FORMATO")){if(modelo||++i==n)return pt_erro("Uso: IMPRIMIR --FORMATO modelo valores",2);modelo=v[i];}
        else break;
        i++;
    }
    char buf[512];unsigned pos=0;
    if(modelo){
        if(esc||sep_escolhido)return pt_erro("--FORMATO não combina com -E ou --SEPARADOR.",2);
        unsigned r=shell_formatar(modelo,n-i,v+i,buf,sizeof buf);
        if(r!=SHELL_FMT_OK)return pt_erro(r==SHELL_FMT_MODELO?"Modelo de formato inválido.":r==SHELL_FMT_VALOR?"Valores não correspondem ao formato.":"Formato excede limite de saída.",2);
        if(erro_saida){brsh_erro(buf);if(nova)brsh_erro("\n");}else if(nova)brsh_linha(buf);else brsh_escrever(buf);
        return 0;
    }
    for(unsigned j=i;j<n;j++){
        if(j>i)for(const char *k=sep;*k;k++){if(pos+1>=sizeof buf)return pt_erro("Saída excede 511 bytes.",2);buf[pos++]=*k;}
        for(const char *k=v[j];*k;k++){
            char c=*k;if(esc&&c=='\\'&&k[1]){
                c=*++k;if(c=='N'||c=='n')c='\n';else if(c=='T'||c=='t')c='\t';else if(c=='R'||c=='r')c='\r';
                else if(c!='\\')return pt_erro("Sequência desconhecida; use \\N, \\T, \\R ou \\\\.",2);
            }
            if(pos+1>=sizeof buf)return pt_erro("Saída excede 511 bytes.",2);
            buf[pos++]=c;
        }
    }
    buf[pos]=0;if(erro_saida){brsh_erro(buf);if(nova)brsh_erro("\n");}else if(nova)brsh_linha(buf);else brsh_escrever(buf);return 0;
}
static int pt_variaveis(char **v,unsigned n,bool exportar){
    if(n==1){
        if(exportar){ambiente_processo a;brsh_ambiente_exportar(&a);for(unsigned i=0;i<a.n;i++){brsh_escrever(a.itens[i].nome);brsh_escrever("=");brsh_linha(a.itens[i].valor);}return 0;}
        const char *fixas[]={"HOME","PWD","OLDPWD","PID"};
        for(unsigned i=0;i<sizeof fixas/sizeof *fixas;i++){brsh_escrever(fixas[i]);brsh_escrever("=");brsh_linha(var_obter(fixas[i],0));}
        for(unsigned i=0;i<VAR_MAX;i++)if(variaveis[i].nome[0]){
            brsh_escrever(variaveis[i].nome);brsh_escrever("=");brsh_linha(variaveis[i].valor);}
        return 0;
    }
    for(unsigned i=1;i<n;i++){
        char *s=v[i];while(*s&&*s!='=')s++;
        if(*s){*s++=0;if(!var_definir(v[i],s,exportar))return pt_erro("Variável inválida, reservada ou limite atingido.",2);}
        else if(exportar&&var_buscar(v[i])>=0)variaveis[var_buscar(v[i])].exportada=true;
        else return pt_erro("Uso: VARIAVEIS NOME=valor",2);
    }
    if(exportar)brsh_linha("Variáveis exportadas para novos processos do Furya.");
    return 0;
}
static int pt_transferir(const char *nome,char **v,unsigned n){
    if(n!=3)return pt_erro("Informe origem e destino.",2);
    char a[CAMINHO_MAX],b[CAMINHO_MAX];if(!resolver(v[1],a)||!resolver(v[2],b))return 2;
    const entrada_arquivo *e=arquivos_obter(a);
    bool pasta=iguais_sem_caixa(nome,"COPIAR-PASTA")||iguais_sem_caixa(nome,"MOVER-PASTA")||iguais_sem_caixa(nome,"RENOMEAR-PASTA");
    bool mover=iguais_sem_caixa(nome,"MOVER-PASTA")||iguais_sem_caixa(nome,"RENOMEAR-PASTA")||iguais_sem_caixa(nome,"MOVER-ARQUIVO")||iguais_sem_caixa(nome,"RENOMEAR-ARQUIVO");
    bool copiar=iguais_sem_caixa(nome,"COPIAR-PASTA")||iguais_sem_caixa(nome,"COPIAR-ARQUIVO");
    if(!e||e->tipo!=(pasta?2u:1u))return pt_erro("Origem inexistente ou tipo incorreto.",1);
    if(pt_reservado(a)||pt_reservado(b))return pt_erro("Pastas de sistema e executáveis protegidos.",1);
    if(mover&&brsh_pasta_em_uso(a))return pt_erro("Saia da pasta atual antes de movê-la.",1);
    if(!editor_pode_mover(mover?a:0,b))return pt_erro("Guarde o documento atual ou escolha outro destino.",1);
    bool ok;
    if(mover)ok=arquivos_mover(a,b);
    else if(copiar)ok=pasta?arquivos_copiar_pasta(a,b):arquivos_copiar(a,b);
    else{
        static char dados[ARQ_BYTES];unsigned tam=e->tamanho;
        if(!strcmp(a,b))return pt_erro("Origem e destino iguais.",1);
        const entrada_arquivo *dest=arquivos_obter(b);
        if(dest&&dest->tipo!=1)return pt_erro("Destino não é arquivo.",1);
        unsigned antes=(iguais_sem_caixa(nome,"ADICIONAR-NO-ARQUIVO")&&dest)?dest->tamanho:0;
        if(antes>arquivos_limite_bytes()||tam>arquivos_limite_bytes()-antes)return pt_erro("Arquivo excede limite do volume.",1);
        if(antes)memcpy(dados,dest->dados,antes);
        memcpy(dados+antes,e->dados,tam);ok=arquivos_gravar(b,dados,antes+tam);
    }
    if(!ok)return pt_erro(arquivos_erro(),1);
    editor_atualizar_mudanca(mover?a:0,b);brsh_escrever(mover?"Movido: ":copiar?"Copiado: ":"Gravado: ");brsh_linha(b);return 0;
}
static void trabalho_registrar(char tipo,uint32_t pid){
    ultimo_trabalho[0]=tipo;ultimo_trabalho[1]=':';numero_texto(pid,ultimo_trabalho+2);
}
static bool p_extensao(const char *p){size_t n=comprimento(p);return n>3&&iguais_sem_caixa(p+n-3,".lp");}
static bool executavel_brfs(const char *p){
    const entrada_arquivo *e=arquivos_obter(p);if(!e||e->tipo!=1)return false;
    if(p_extensao(p))return true;
    char nome[BRX_NOME_MAX];return app_identidade(p,nome);
}
static bool tem_barra(const char *p){for(;*p;p++)if(*p=='/')return true;return false;}
static bool procurar_comando(const char *nome,char *dest){
    if(!*nome)return false;
    if(tem_barra(nome))return caminho_resolver(pasta_atual,nome,dest)&&executavel_brfs(dest);
    if(!strcmp(nome,".")||!strcmp(nome,".."))return false;
    const char *path=var_obter("PATH",0);if(!path_valido(path))return false;
    const char *exts[]={"",".brx",".elf",".exe",".lp"};bool explicita=app_extensao(nome)||p_extensao(nome);
    char dir[CAMINHO_MAX],arquivo[CAMINHO_MAX];
    while(*path&&path_componente(&path,dir)){
        if(!arquivos_diretorio(dir))continue;
        for(unsigned i=explicita?0:1;i<(explicita?1:sizeof exts/sizeof *exts);i++){
            size_t a=comprimento(nome),b=comprimento(exts[i]);if(a+b>=sizeof arquivo)continue;
            memcpy(arquivo,nome,a);memcpy(arquivo+a,exts[i],b+1);
            if(caminho_resolver(dir,arquivo,dest)&&executavel_brfs(dest))return true;
        }
    }
    return false;
}
/* EXECUTAR explícito mantém compatibilidade com caminhos relativos; apenas
 * se não existir, procura pelo PATH virtual. Comando nu usa só PATH. */
static bool resolver_execucao(const char *alvo,char *p){
    if(!resolver(alvo,p))return false;
    if(arquivos_obter(p)||tem_barra(alvo))return true;
    if(procurar_comando(alvo,p))return true;
    return caminho_resolver(pasta_atual,alvo,p);
}
static void listar_path(void){
    brsh_escrever("PATH: ");brsh_linha(var_obter("PATH",0));char dir[CAMINHO_MAX];
    const char *path=var_obter("PATH",0);bool algum=false;
    while(*path&&path_componente(&path,dir))for(unsigned i=0;i<ARQ_MAX;i++){
        const entrada_arquivo *e=arquivos_indice(i);
        if(e&&arquivos_filho(dir,e->caminho)&&executavel_brfs(e->caminho)){brsh_linha(e->caminho);algum=true;}
    }
    if(!algum)brsh_linha("Nenhum executável no PATH.");
}
static bool fonte_p_valida(const entrada_arquivo *e){
    if(!e||e->tipo!=1||!e->tamanho||e->tamanho>=ARQ_BYTES||e->dados[e->tamanho])return false;
    for(unsigned i=0;i<e->tamanho;i++){uint8_t c=(uint8_t)e->dados[i];if(c<32&&c!='\n'&&c!='\r'&&c!='\t')return false;}
    return true;
}
static int lancar_p(const char *p,const p_argumentos *args,const ambiente_processo *ambiente){
    const entrada_arquivo *e=arquivos_obter(p);if(!e||e->tipo!=1)return pt_erro("Arquivo não encontrado.",1);
    if(!fonte_p_valida(e))return pt_erro("P: fonte vazio, binário ou inválido.",1);
    if(!programa_iniciar_detalhado_args(p,e->dados,0,ambiente,args))return 1;
    trabalho_registrar('P',programa_ultimo_pid());return 0;
}
static int lancar_shell(const char *alvo,const char *args){
    char p[CAMINHO_MAX];if(!resolver_execucao(alvo,p))return 2;
    ambiente_processo ambiente;brsh_ambiente_exportar(&ambiente);
    if(app_extensao(p)){
        if(!nativo_iniciar_arquivo_args_ambiente(p,args,&ambiente))return 1;
        trabalho_registrar('N',nativo_ultimo_pid());return 0;
    }
    p_argumentos a;if(!programa_argumentos_linha(args,&a))return pt_erro("P: limite de 9 argumentos de 95 bytes; aspas/escapes válidos.",2);
    return lancar_p(p,&a,&ambiente);
}
static int lancar_expandido(const char *alvo,unsigned n,char **v){
        if(!app_extensao(alvo)){
            p_argumentos a;if(!programa_argumentos_vetor(n,v,&a))return pt_erro("P: limite de 9 argumentos de 95 bytes.",2);
            ambiente_processo ambiente;brsh_ambiente_exportar(&ambiente);return lancar_p(alvo,&a,&ambiente);
        }
        char args[128];unsigned pos=0;
        for(unsigned j=0;j<n;j++){
            bool aspas=!v[j][0];for(const char *k=v[j];*k;k++){if(*k==' '||*k=='\t')aspas=true;if(*k=='"'||*k=='\\')return pt_erro("Use EXECUTAR para linha nativa literal com aspas/escapes.",2);}
            if(j>0){if(pos+1>=sizeof args)return 2;args[pos++]=' ';}
            if(aspas){if(pos+1>=sizeof args)return 2;args[pos++]='"';}
            unsigned tam=(unsigned)comprimento(v[j]);if(tam+1>sizeof args-pos)return 2;
            memcpy(args+pos,v[j],tam);pos+=tam;
            if(aspas){if(pos+1>=sizeof args)return 2;args[pos++]='"';}
        }
        args[pos]=0;return lancar_shell(alvo,args);
}
static int trabalho_status(char tipo,uint32_t pid,unsigned *codigo){
    if(tipo=='N'){
        for(unsigned i=0;i<NATIVOS_MAX;i++){
            const info_nativo *p=nativo_info(i);if(!p||p->pid!=pid)continue;
            if(p->estado==NAT_PRONTO||p->estado==NAT_EXECUTANDO||p->estado==NAT_DORMINDO)return 1;
            *codigo=p->estado==NAT_PARADO?130u:p->estado==NAT_FINALIZADO&&p->retorno>=0&&p->retorno<=255?(unsigned)p->retorno:1u;return 0;
        }
    }else if(tipo=='P'){
        for(unsigned i=0;i<PROG_MAX;i++){
            const info_programa *p=programa_info(i);if(!p||p->pid!=pid)continue;
            if(p->estado==PROG_EXECUTANDO)return 1;
            *codigo=p->estado==PROG_PARADO?130u:p->estado==PROG_FINALIZADO&&p->retorno>=0&&p->retorno<=255?(unsigned)p->retorno:1u;return 0;
        }
    }return -1;
}
static void trabalho_imprimir(char tipo,uint32_t pid,unsigned status){
    char tag[3]={tipo,':',0};brsh_escrever("BRSH: trabalho ");brsh_escrever(tag);brsh_numero(pid);
    brsh_escrever(" finalizado, status ");brsh_numero(status);brsh_linha(".");
}
static int trabalho_aguardar(const char *arg){
    if(!arg||!*arg)arg=ultimo_trabalho;
    if(!*arg)return pt_erro("Nenhum trabalho recente.",2);
    char tipo=0;uint32_t pid;unsigned codigo=0;
    if((arg[0]=='N'||arg[0]=='n'||arg[0]=='P'||arg[0]=='p')&&arg[1]==':'){
        tipo=arg[0]=='N'||arg[0]=='n'?'N':'P';arg+=2;
    }
    if(!pid_ler(arg,&pid)||!pid)return pt_erro("Uso: AGUARDAR [N:pid|P:pid|pid]",2);
    if(!tipo){
        unsigned x;int n=trabalho_status('N',pid,&x),p=trabalho_status('P',pid,&x);
        if(n>=0&&p>=0)return pt_erro("PID ambíguo; use N:pid ou P:pid.",2);
        tipo=n>=0?'N':p>=0?'P':0;
    }
    int estado=trabalho_status(tipo,pid,&codigo);
    if(estado<0)return pt_erro("Trabalho não encontrado ou registro reutilizado.",1);
    if(!estado){trabalho_imprimir(tipo,pid,codigo);return (int)codigo;}
    if(tipo=='P')for(unsigned i=0;i<PROG_MAX;i++){const info_programa *p=programa_info(i);if(p&&p->pid==pid&&p->depuracao_pausada)return pt_erro("Programa P pausado: use DEP-CONTINUAR antes de AGUARDAR.",2);}
    espera_tipo=tipo;espera_pid=pid;
    brsh_escrever("BRSH: aguardando trabalho ");brsh_numero(pid);brsh_linha(" (Ctrl+C cancela a espera).");return 0;
}
static const char *apelido_alvo(const char *nome);
static void executar_legado(char *comando,shell_palavras *palavras){
    char *original=pular_espacos(comando);if(!*original)return;
    char *arg=original;while(*arg&&*arg!=' '&&*arg!='\t')arg++;
    if(*arg)*arg++=0;
    arg=pular_espacos(arg);const char *nome=apelido_alvo(original);
    if(iguais_sem_caixa(nome,"AJUDA"))ajuda();
    else if(iguais_sem_caixa(nome,"MANUAL"))manual_consultar(arg);
    else if(iguais_sem_caixa(nome,"LIMPAR"))brsh_limpar();
    else if(iguais_sem_caixa(nome,"SOBRE"))brsh_linha(SISTEMA_NOME " | x86 32 bits | C + Assembly + LinguagemP");
    else if(iguais_sem_caixa(nome,"IMPRIMIR")){
        size_t n=comprimento(arg);if(n>=2&&arg[0]=='"'&&arg[n-1]=='"'){arg[n-1]=0;arg++;}
        brsh_linha(arg);
    }
    else if(iguais_sem_caixa(nome,"MEMORIA")){
        brsh_escrever("RAM informada pelo bootloader: ");brsh_numero(memoria_ram_kib());brsh_linha(" KiB");
        brsh_escrever("Heap utilizado: ");brsh_numero(memoria_usada());brsh_linha(" bytes");
        brsh_escrever("Heap livre: ");brsh_numero(memoria_livre());brsh_linha(" bytes");
        brsh_escrever("RAM física gerenciada: ");brsh_numero(paginacao_quadros_total()*4);brsh_linha(" KiB");
    }
    else if(iguais_sem_caixa(nome,"TEMPO")){brsh_escrever("Tempo de atividade: ");brsh_numero(relogio_segundos());brsh_linha(" s");}
    else if(iguais_sem_caixa(nome,"TAREFAS")){
        brsh_linha("Tarefas cooperativas no núcleo:");
        for(uint32_t i=0;i<tarefas_quantidade();i++){brsh_escrever(tarefa_nome(i));brsh_escrever(" | execuções: ");brsh_numero(tarefa_rodadas(i));brsh_linha("");}
    }
    else if(iguais_sem_caixa(nome,"HISTORICO")){for(unsigned i=0;i<num_historico;i++){brsh_numero(i+1);brsh_escrever("  ");brsh_linha(historico[i]);}}
    else if(iguais_sem_caixa(nome,"TECLADO")){
        int salvo=0;
        if(iguais_sem_caixa(arg,"ABNT2"))salvo=teclado_configurar(true);else if(iguais_sem_caixa(arg,"US"))salvo=teclado_configurar(false);else if(*arg){brsh_linha("Uso: TECLADO US ou TECLADO ABNT2");return;}
        if(salvo)brsh_linha(salvo==2?"Preferência do teclado salva.":"Teclado aplicado apenas nesta sessão.");
        brsh_linha(teclado_abnt()?"Teclado ABNT2 básico.":"Teclado US.");
    }
    else if(iguais_sem_caixa(nome,"EDITOR")){
        if(*arg){char p[CAMINHO_MAX];if(!resolver(arg,p))return;if(app_extensao(p)){brsh_linha(brx_extensao(p)?"BRX é executável; use EXECUTAR.":"Arquivo executável; use EXECUTAR.");return;}if(!editor_caminho(p)){brsh_linha("Arquivo inválido, memória insuficiente ou abas alteradas.");return;}}
        area_abrir(APP_EDITOR);
    }
    else if(iguais_sem_caixa(nome,"CAMINHO"))brsh_linha(pasta_atual);
    else if(iguais_sem_caixa(nome,"VOLUME"))volume();
    else if(iguais_sem_caixa(nome,"FAT"))midia_fat_status();
    else if(iguais_sem_caixa(nome,"FATLISTAR"))midia_fat_listar(arg);
    else if(iguais_sem_caixa(nome,"FATVER"))midia_fat_ver(arg);
    else if(iguais_sem_caixa(nome,"FATCOPIAR")||iguais_sem_caixa(nome,"FATAPP")){
        char *destino=arg;while(*destino&&*destino!=' '&&*destino!='\t')destino++;
        if(!*destino){brsh_linha("Uso: FATCOPIAR <origem> <destino> ou FATAPP <origem> <nome>");return;}
        *destino++=0;destino=pular_espacos(destino);
        if(iguais_sem_caixa(nome,"FATAPP"))midia_fat_instalar(arg,destino);
        else{char p[CAMINHO_MAX];if(resolver(destino,p)&&editor_pode_mover(0,p))midia_fat_copiar(arg,p);
            else brsh_linha("Guarde o documento atual ou verifique o destino.");}
    }
    else if(iguais_sem_caixa(nome,"REDE"))rede_status();
    else if(iguais_sem_caixa(nome,"DNS"))rede_dns(arg);
    else if(iguais_sem_caixa(nome,"PING"))rede_ping(arg);
    else if(iguais_sem_caixa(nome,"DHCP"))rede_dhcp();
    else if(iguais_sem_caixa(nome,"UDP"))rede_udp();
    else if(iguais_sem_caixa(nome,"BAIXAR"))rede_baixar(arg);
    else if(iguais_sem_caixa(nome,"TCP"))rede_tcp();
    else if(iguais_sem_caixa(nome,"HTTP"))rede_http(arg);
    else if(iguais_sem_caixa(nome,"MIGRAR")){
        if(arquivos_migrar())brsh_linha("Migração concluída: BRFS2; dados BRFS1 preservados.");
        else brsh_linha(arquivos_erro());
        volume();
    }
    else if(iguais_sem_caixa(nome,"MIGRAR3")){
        if(arquivos_migrar3())brsh_linha("Migração concluída: BRFS3; dados BRFS1 e BRFS2 preservados.");
        else brsh_linha(arquivos_erro());
        volume();
    }
    else if(iguais_sem_caixa(nome,"COPIAR"))transferir(arg,false);
    else if(iguais_sem_caixa(nome,"MOVER")||iguais_sem_caixa(nome,"RENOMEAR"))transferir(arg,true);
    else if(iguais_sem_caixa(nome,"LISTAR")){char p[CAMINHO_MAX];if(!*arg)listar(pasta_atual);else if(resolver(arg,p))listar(p);}
    else if(iguais_sem_caixa(nome,"ENTRAR")){char p[CAMINHO_MAX];if(resolver(arg,p)){if(arquivos_diretorio(p)){copiar_texto(pasta_atual,p,sizeof pasta_atual);brsh_linha(pasta_atual);}else brsh_linha("Pasta não existe.");}}
    else if(iguais_sem_caixa(nome,"PASTA")){char p[CAMINHO_MAX];if(resolver(arg,p))brsh_linha(arquivos_criar_pasta(p)?"Pasta criada.":arquivos_erro());}
    else if(iguais_sem_caixa(nome,"VER")){char p[CAMINHO_MAX];if(resolver(arg,p)){const entrada_arquivo *e=arquivos_obter(p);if(e&&e->tipo==1){if(brx_extensao(p)){uint32_t n;if(brx_validar(e->dados,e->tamanho,0,&n,0)){brsh_escrever("Pacote BRX válido | código x86: ");brsh_numero(n);brsh_linha(" bytes");}else brsh_linha(brx_erro());}else if(executavel_tipo(p)){if(executavel_preparar(executavel_tipo(p),e->dados,e->tamanho)){brsh_escrever(executavel_tipo(p)==EXEC_ELF?"ELF32 válido | ":"PE32 válido | ");brsh_numero(e->tamanho);brsh_linha(" bytes");}else brsh_linha(executavel_erro());}else brsh_linha(e->dados);}else {brsh_linha("Arquivo não encontrado.");status_legado=1;}}}
    else if(iguais_sem_caixa(nome,"APAGAR")){char p[CAMINHO_MAX];if(resolver(arg,p)){if(!strcmp(p,pasta_atual)||arquivos_filho(p,pasta_atual))brsh_linha("Saia da pasta antes de apagá-la.");else brsh_linha(arquivos_apagar(p)?"Removido.":arquivos_erro());}}
    else if(iguais_sem_caixa(nome,"EXECUTAR")){
        char p[CAMINHO_MAX],*args=arg;while(*args&&*args!=' '&&*args!='\t')args++;
        if(*args)*args++=0;
        args=pular_espacos(args);
        (void)p;status_legado=(unsigned)lancar_shell(arg,args);
    }
    else if(iguais_sem_caixa(nome,"INSTALAR")){if(!*arg)brsh_linha("Uso: INSTALAR <nome> do catálogo NATIVO");else nativo_instalar(arg);}
    else if(iguais_sem_caixa(nome,"IMPORTAR")){if(!brx_importar())brsh_linha(brx_erro());}
    else if(iguais_sem_caixa(nome,"APLICATIVOS")){if(arquivos_diretorio(BRX_PASTA))listar(BRX_PASTA);else brsh_linha("Nenhum aplicativo instalado. Use INSTALAR ou IMPORTAR.");}
    else if(iguais_sem_caixa(nome,"EXEMPLO")){
        const char *caminho,*fonte=programa_exemplo(arg,&caminho);
        if(!fonte){
            if(*arg&&!iguais_sem_caixa(arg,"--LISTAR"))brsh_linha("Exemplo não encontrado; opções:");
            else brsh_linha("Exemplos reais da Linguagem P:");
            const char *ex;for(unsigned i=0;(ex=programa_exemplo_nome(i))!=0;i++){brsh_escrever("  ");brsh_linha(ex);}
            brsh_linha("Use EXEMPLO nome para abrir o fonte.");return;
        }
        if(!arquivos_obter(caminho)){if(!arquivos_gravar(caminho,fonte,comprimento(fonte))){brsh_linha(arquivos_erro());return;}brsh_escrever("Exemplo criado: ");brsh_linha(caminho);}
        else brsh_linha("Exemplo já existe; abrindo a versão guardada.");
        if(editor_caminho(caminho))area_abrir(APP_EDITOR);else brsh_linha("Salve uma aba ou verifique o arquivo antes de abrir o exemplo.");
    }
    else if(iguais_sem_caixa(nome,"PROGRAMAS"))listar_programas();
    else if(iguais_sem_caixa(nome,"PROCESSOS"))listar_nativos();
    else if(iguais_sem_caixa(nome,"IPC"))nativos_ipc_status();
    else if(iguais_sem_caixa(nome,"FPU"))brsh_linha(!fpu_recursos()?"FPU: indisponível.":(fpu_recursos()&FPU_SSE2)?"FPU: x87, SSE, SSE2 | contexto privado por processo.":"FPU: x87, SSE | contexto privado por processo.");
    else if(iguais_sem_caixa(nome,"JOGAR")){ambiente_processo a;brsh_ambiente_exportar(&a);bool ok=arquivos_obter("/apps/cobra.brx")?nativo_iniciar_arquivo_args_ambiente("/apps/cobra.brx","",&a):nativo_iniciar_ambiente("cobra",&a);if(ok)trabalho_registrar('N',nativo_ultimo_pid());else status_legado=1;}
    else if(iguais_sem_caixa(nome,"GRAFICOS"))area_abrir(APP_GRAFICO);
    else if(iguais_sem_caixa(nome,"PCI"))pci_listar();
    else if(iguais_sem_caixa(nome,"DRIVERS"))drivers_listar();
    else if(iguais_sem_caixa(nome,"DRIVER"))driver_diagnosticar(arg);
    else if(iguais_sem_caixa(nome,"PAGINAS")){brsh_escrever("Quadros livres: ");brsh_numero(paginacao_quadros_livres());brsh_escrever(" / ");brsh_numero(paginacao_quadros_total());brsh_linha(" (4 KiB por quadro)");}
    else if(iguais_sem_caixa(nome,"PROTECAO")){brsh_linha("Paginação x86 e modo usuário ativos.");brsh_linha("Núcleo supervisor; código RO, dados e pilha privados; página de guarda.");}
    else if(iguais_sem_caixa(nome,"NATIVO")){
        uint32_t antes=nativo_ultimo_pid();ambiente_processo ambiente;brsh_ambiente_exportar(&ambiente);
        if(iguais_sem_caixa(arg,"DUPLA")){nativo_iniciar_ambiente("isolamento",&ambiente);nativo_iniciar_ambiente("isolamento",&ambiente);}
        else if(iguais_sem_caixa(arg,"MEMDUPLA")){if(nativos_ativos()>NATIVOS_MAX-2)brsh_linha("RAM: libere dois slots.");else if(nativo_iniciar_ambiente("memgrande",&ambiente))nativo_iniciar_ambiente("memgrande",&ambiente);}
        else if(iguais_sem_caixa(arg,"FPUDUPLA")){if(nativos_ativos()>NATIVOS_MAX-2)brsh_linha("FPU: libere dois slots.");else if(nativo_iniciar_ambiente("fpu_contexto",&ambiente))nativo_iniciar_ambiente("fpu_contexto",&ambiente);}
        else if(iguais_sem_caixa(arg,"IPCDUPLA")){if(nativos_ativos()>NATIVOS_MAX-2)brsh_linha("IPC: libere dois slots para a demonstração.");else if(nativo_iniciar_ambiente("ipcreceptor",&ambiente))nativo_iniciar_ambiente("ipcemissor",&ambiente);}
        else if(!*arg||!nativo_iniciar_ambiente(arg,&ambiente))brsh_linha("NATIVO: ola, calculo, cobra, isolamento, dupla, falha, privilegio, ponteiro, guarda, codigo, teste_grafico");
        if(nativo_ultimo_pid()!=antes)trabalho_registrar('N',nativo_ultimo_pid());else status_legado=1;
    }
    else if(iguais_sem_caixa(nome,"ENCERRAR")){uint32_t pid;if(pid_ler(arg,&pid)&&nativo_encerrar(pid))brsh_linha("Processo encerrado.");else brsh_linha("Processo ativo não encontrado.");}
    else if(iguais_sem_caixa(nome,"PARAR")){uint32_t pid;if(pid_ler(arg,&pid)&&programa_parar(pid))brsh_linha("Programa parado.");else brsh_linha("Programa ativo não encontrado.");}
    else if(iguais_sem_caixa(nome,"CALCULADORA"))area_abrir(APP_CALCULADORA);
    else if(iguais_sem_caixa(nome,"MONITOR"))area_abrir(APP_MONITOR);
    else if(iguais_sem_caixa(nome,"ARQUIVOS"))area_abrir(APP_ARQUIVOS);
    else if(iguais_sem_caixa(nome,"NAVEGADOR"))area_abrir(APP_NAVEGADOR);
    else if(iguais_sem_caixa(nome,"P")){brsh_linha("Executando exemplo pré-compilado da LinguagemP...");int r=lp_programa();brsh_escrever("\nP: retorno=");brsh_numero((uint32_t)r);brsh_linha("");}
    else {
        char alvo[CAMINHO_MAX];if(palavras->argc&&procurar_comando(palavras->argv[0],alvo))
            status_legado=(unsigned)lancar_expandido(alvo,palavras->argc-1,palavras->argv+1);
        else{brsh_escrever("Comando desconhecido: ");brsh_linha(nome);status_legado=127;}
    }
}
typedef struct {const char *nome,*uso;} ajuda_pt;
static const ajuda_pt lista_pt[]={
    {"IR-PARA","IR-PARA [pasta|-] - muda pasta, HOME ou OLDPWD"},{"VOLTAR-DIR","VOLTAR-DIR - sobe um nível"},
    {"SALTAR-PARA","SALTAR-PARA <pasta>"},{"CRIAR-PASTA","CRIAR-PASTA <nome>"},{"REMOVER-PASTA","REMOVER-PASTA <pasta vazia>"},
    {"LISTAR-PASTA","LISTAR-PASTA [pasta]"},
    {"CONFIGURACOES","CONFIGURACOES - painel de tema e teclado"},
    {"DATA","DATA - relógio RTC da máquina (sem ajuste de fuso)"},
    {"APELIDO","APELIDO [nome comando|--SALVAR arquivo|--CARREGAR arquivo]"},{"REMOVER-APELIDO","REMOVER-APELIDO nome"},
    {"ARVORE","ARVORE [pasta] - árvore de diretórios BRFS"},{"ESPACO","ESPACO [caminho] - tamanho lógico e contagem"},{"BUSCAR-ARQUIVO","BUSCAR-ARQUIVO [-I] texto [pasta] - busca por nome"},{"COPIAR-PASTA","COPIAR-PASTA <origem> <destino>"},
    {"MOVER-PASTA","MOVER-PASTA <origem> <destino>"},{"RENOMEAR-PASTA","RENOMEAR-PASTA <origem> <destino>"},
    {"CRIAR-ARQUIVO","CRIAR-ARQUIVO <arquivo>"},{"REMOVER-ARQUIVO","REMOVER-ARQUIVO <arquivo>"},
    {"COPIAR-ARQUIVO","COPIAR-ARQUIVO <origem> <destino>"},{"MOVER-ARQUIVO","MOVER-ARQUIVO <origem> <destino>"},
    {"RENOMEAR-ARQUIVO","RENOMEAR-ARQUIVO <origem> <destino>"},{"LER-ARQUIVO","LER-ARQUIVO <arquivo> [arquivos...]"},
    {"SOBRESCREVER-ARQUIVO","SOBRESCREVER-ARQUIVO <origem> <destino>"},{"ADICIONAR-NO-ARQUIVO","ADICIONAR-NO-ARQUIVO <origem> <destino>"},
    {"MOSTRAR-DIR","MOSTRAR-DIR / PRINTAR-DIR - mostra PWD"},
    {"VARIAVEIS","VARIAVEIS [NOME=valor ...]"},{"EXPORTAR","EXPORTAR NOME[=valor] - marca variável"},
    {"REMOVER-VARIAVEL","REMOVER-VARIAVEL NOME ..."},{"LER","LER [NOME] - lê a próxima linha"},
    {"IMPRIMIR","IMPRIMIR [-N] [-E] [--ERRO] [--FORMATO MODELO] [--SEPARADOR TEXTO] texto"},
    {"RODAR-SCRIPT","RODAR-SCRIPT [--CONTINUAR] arquivo.brsh [args]; SE/SENAO/FIM-SE, ENQUANTO/FIM-ENQUANTO"},
    {"TESTAR","TESTAR -E/-F/-D/-Z/-N/-V valor ou a =/!=/-EQ/-NE/-LT/-LE/-GT/-GE b"},{"CALCULAR","CALCULAR VAR +|-|X|/|% inteiro - atualiza variável"},
    {"AGUARDAR","AGUARDAR [N:pid|P:pid|pid] - espera cooperativa"},
    {"EXECUTAR-APP","EXECUTAR-APP caminho [args] - usa argumentos expandidos"},
    {"TRABALHOS","TRABALHOS - processos nativos e P"},
    {"QUAL","QUAL nome - identifica comando interno ou executável no PATH"},
    {"DEP-VARS","DEP-VARS [pid]"},{"DEP-VALOR","DEP-VALOR pid nome"},{"DEP-ELEMENTO","DEP-ELEMENTO pid nome índice [coluna]"},
    {"DEP-PONTO","DEP-PONTO pid linha [fonte]"},{"DEP-PONTOS","DEP-PONTOS [pid]"},{"DEP-REMOVER-PONTO","DEP-REMOVER-PONTO pid linha [fonte]"},
    {"P","P --NOVO/--NOVO-GUI pasta | P [--VERIFICAR|--DEPURAR] arquivo.lp [args]"},
    {"DEPURAR","DEPURAR arquivo.lp [args] - inicia P pausado"},
    {"DEP-PASSO","DEP-PASSO [pid] - uma instrução VM"},
    {"DEP-LINHA","DEP-LINHA [pid] - até próxima linha, máximo 128 instruções"},
    {"DEP-ESTADO","DEP-ESTADO [pid] - próxima posição, quadro e pilha"},
    {"DEP-LOCAL","DEP-LOCAL pid célula - valor bruto do quadro"},
    {"DEP-PAUSAR","DEP-PAUSAR [pid] - pausa execução P"},
    {"DEP-CONTINUAR","DEP-CONTINUAR [pid] - retoma execução P"},
    {"TEMA","TEMA [furya|nebula|ambar] - personaliza interface"},
    {"PAPEL","PAPEL [aurora|grade|minimal] - papel de parede"},
    {"NAVEGADOR","NAVEGADOR [URL|--REDE|--PESQUISAR termo|--WIKI termo|--DIRETO URL]"},
    {"CONTAR","CONTAR [LINHAS|BYTES] - lê fluxo de texto"},
    {"BUSCAR","BUSCAR [-I] [-V] [--] <texto> - filtra linhas do fluxo"},
    {"COPIAR-PARA","COPIAR-PARA origem destino - detecta arquivo ou pasta"},
    {"MOVER-PARA","MOVER-PARA origem destino - detecta arquivo ou pasta"},
    {"ORDENAR","ORDENAR - ordena linhas do fluxo"},
    {"PRANCHETA","PRANCHETA [--LIMPAR] - área de transferência virtual"},{"HISTORICO","HISTORICO [--LIMPAR] - últimos 500 comandos"},{"SAIR","SAIR [0..255] - oculta terminal"}
};
/* Apelidos do BRSH original com operações realmente disponíveis no Furya.
 * Não simulam programas Linux externos nem traduzem opções não suportadas. */
static const struct {const char *nome,*alvo;} apelidos_pt[]={
    {"LISTAR-DIRETORIO","LISTAR-PASTA"},
    {"CRIAR-DIRETORIO","CRIAR-PASTA"},
    {"REMOVER-DIRETORIO","REMOVER-PASTA"},
    {"FILTRAR","BUSCAR"},
    {"LISTAR-PROCESSOS","TRABALHOS"},
    {"IMPRIMIR-TEXTO","IMPRIMIR"}
};
#define APELIDOS_MAX 16u
typedef struct {char nome[24];const char *alvo;} apelido_pessoal;
static apelido_pessoal apelidos_usuario[APELIDOS_MAX];
static int apelido_buscar(const char *nome){
    for(unsigned i=0;i<APELIDOS_MAX;i++)if(apelidos_usuario[i].nome[0]&&iguais_sem_caixa(nome,apelidos_usuario[i].nome))return (int)i;
    return -1;
}
static bool apelido_nome(const char *nome){
    if(!nome[0])return false;
    unsigned n=0;for(;nome[n];n++){
        char c=nome[n];if(n>=23||!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(n&&((c>='0'&&c<='9')||c=='-'||c=='_'))))return false;
    }
    return true;
}
static void apelidos_listar(void){
    unsigned n=0;for(unsigned i=0;i<APELIDOS_MAX;i++)if(apelidos_usuario[i].nome[0]){
        brsh_escrever(apelidos_usuario[i].nome);brsh_escrever(" -> ");brsh_linha(apelidos_usuario[i].alvo);n++;
    }
    if(!n)brsh_linha("Nenhum apelido pessoal nesta sessão.");
}
static const char *apelido_alvo(const char *nome){
    for(unsigned i=0;i<sizeof apelidos_pt/sizeof *apelidos_pt;i++)if(iguais_sem_caixa(nome,apelidos_pt[i].nome))return apelidos_pt[i].alvo;
    int i=apelido_buscar(nome);return i>=0?apelidos_usuario[i].alvo:nome;
}
static bool pt_nome(const char *n,const char *a,const char *b){return iguais_sem_caixa(n,a)||(b&&iguais_sem_caixa(n,b));}
static bool texto_valido(const char *s,unsigned n){
    for(unsigned i=0;i<n;i++){uint8_t c=(uint8_t)s[i];if(c<32&&c!='\n'&&c!='\r'&&c!='\t')return false;}
    return true;
}
static char ascii_minusculo(char c){return c>='A'&&c<='Z'?(char)(c+32):c;}
static bool contem_linha(const char *p,unsigned n,const char *busca,bool sem_caixa){
    unsigned m=(unsigned)comprimento(busca);
    if(m>n)return false;
    for(unsigned i=0;i+m<=n;i++){
        unsigned j=0;while(j<m&&(sem_caixa?ascii_minusculo(p[i+j])==ascii_minusculo(busca[j]):p[i+j]==busca[j]))j++;
        if(j==m)return true;
    }return false;
}
/* Somente leitura: BRFS fornece caminhos canônicos e entradas limitadas. */
static const char *pt_nome_fim(const char *p){const char *n=p;for(;*p;p++)if(*p=='/')n=p+1;return n;}
static void pt_arvore(const char *p,unsigned nivel){
    const entrada_arquivo *anterior=0;
    for(unsigned k=0;k<ARQ_MAX;k++){
        const entrada_arquivo *melhor=0;
        for(unsigned i=0;i<ARQ_MAX;i++){
            const entrada_arquivo *e=arquivos_indice(i);
            if(!e||!arquivos_filho(p,e->caminho)||!strcmp(p,e->caminho))continue;
            if(anterior&&strcmp(e->caminho,anterior->caminho)<=0)continue;
            if(!melhor||strcmp(e->caminho,melhor->caminho)<0)melhor=e;
        }
        if(!melhor)break;
        for(unsigned d=0;d<nivel;d++)brsh_escrever("  ");
        brsh_escrever(pt_nome_fim(melhor->caminho));
        if(melhor->tipo==2){brsh_linha("/");pt_arvore(melhor->caminho,nivel+1);}
        else {brsh_escrever("  (");brsh_numero(melhor->tamanho);brsh_linha(" B)");}
        anterior=melhor;
    }
}
static int pt_inspecionar(const char *cmd,char **v,unsigned n){
    bool busca=iguais_sem_caixa(cmd,"BUSCAR-ARQUIVO"),arvore=iguais_sem_caixa(cmd,"ARVORE"),sem_caixa=false;
    unsigned i=1;const char *parte=0,*alvo=pasta_atual;
    if(busca){
        if(i<n&&iguais_sem_caixa(v[i],"-I")){sem_caixa=true;i++;}
        if(i==n||!v[i][0])return pt_erro("Uso: BUSCAR-ARQUIVO [-I] texto [pasta]",2);
        parte=v[i++];
    }
    if(i<n)alvo=v[i++];
    if(i<n)return pt_erro(busca?"Uso: BUSCAR-ARQUIVO [-I] texto [pasta]":arvore?"Uso: ARVORE [pasta]":"Uso: ESPACO [caminho]",2);
    char p[CAMINHO_MAX];if(!caminho_resolver(pasta_atual,alvo,p))return pt_erro("Caminho inválido.",2);
    const entrada_arquivo *e=arquivos_obter(p);bool pasta=arquivos_diretorio(p);
    if(!pasta&&(busca||arvore||!e))return pt_erro("Caminho inexistente ou não é pasta.",1);
    if(arvore){brsh_linha(p);pt_arvore(p,1);return 0;}
    unsigned arquivos=0,pastas=0,total=0;
    if(!pasta){arquivos=1;total=e->tamanho;}
    else for(unsigned j=0;j<ARQ_MAX;j++){
        e=arquivos_indice(j);if(!e||!arquivos_subarvore(p,e->caminho)||!strcmp(p,e->caminho))continue;
        if(busca){
            const char *nome=pt_nome_fim(e->caminho);
            if(contem_linha(nome,(unsigned)comprimento(nome),parte,sem_caixa)) {brsh_linha(e->caminho);arquivos++;}
        }else if(e->tipo==2)pastas++;
        else {arquivos++;total+=e->tamanho;}
    }
    if(busca)return arquivos?0:1;
    brsh_escrever("Caminho: ");brsh_linha(p);brsh_escrever("Arquivos: ");brsh_numero(arquivos);
    brsh_escrever(" | Pastas: ");brsh_numero(pastas);brsh_linha("");
    brsh_escrever("Conteúdo lógico: ");brsh_numero(total);brsh_linha(" bytes");return 0;
}
static void exibir_linha_fluxo(const char *p,unsigned n){
    // Um único buffer limitado, sem cortar a linha ao renderizar.
    char b[FLUXO_MAX+1];if(n>FLUXO_MAX)n=FLUXO_MAX;
    memcpy(b,p,n);b[n]=0;brsh_linha(b);
}
typedef struct {unsigned inicio,n;} linha_fluxo;
static int comparar_linhas(const char *s,linha_fluxo a,linha_fluxo b){
    unsigned m=a.n<b.n?a.n:b.n;
    for(unsigned i=0;i<m;i++){
        uint8_t x=(uint8_t)s[a.inicio+i],y=(uint8_t)s[b.inicio+i];if(x!=y)return (int)x-y;
    }return (int)a.n-(int)b.n;
}
static int pt_filtro(const char *cmd,char **v,unsigned n){
    if(!fluxo_in)return pt_erro("Use um pipe de texto ou < arquivo como entrada.",2);
    const char *s=fluxo_in;unsigned tam=(unsigned)comprimento(s);
    if(iguais_sem_caixa(cmd,"CONTAR")){
        if(n>2||(n==2&&!iguais_sem_caixa(v[1],"LINHAS")&&!iguais_sem_caixa(v[1],"BYTES")))return pt_erro("Uso: CONTAR [LINHAS|BYTES]",2);
        unsigned total=tam;
        if(n==1||iguais_sem_caixa(v[1],"LINHAS")){
            total=0;for(unsigned i=0;i<tam;i++)if(s[i]=='\n')total++;
            if(tam&&s[tam-1]!='\n')total++;
        }
        brsh_numero(total);brsh_linha("");return 0;
    }
    if(iguais_sem_caixa(cmd,"BUSCAR")){
        bool sem_caixa=false,inverter=false;unsigned arg=1;
        while(arg<n&&v[arg][0]=='-'){
            if(!strcmp(v[arg],"--")){arg++;break;}
            if(iguais_sem_caixa(v[arg],"-I")||iguais_sem_caixa(v[arg],"--IGNORE-CASE"))sem_caixa=true;
            else if(iguais_sem_caixa(v[arg],"-V")||iguais_sem_caixa(v[arg],"--INVERTER"))inverter=true;
            else return pt_erro("Uso: BUSCAR [-I] [-V] [--] <texto>",2);
            arg++;
        }
        if(arg+1!=n)return pt_erro("Uso: BUSCAR [-I] [-V] [--] <texto>",2);
        unsigned achou=0;
        for(unsigned i=0;i<tam;){
            unsigned fim=i;while(fim<tam&&s[fim]!='\n')fim++;
            if(contem_linha(s+i,fim-i,v[arg],sem_caixa)!=inverter){exibir_linha_fluxo(s+i,fim-i);achou++;}
            i=fim<tam?fim+1:fim;
        }return achou?0:1;
    }
    if(n!=1)return pt_erro("Uso: ORDENAR",2);
    linha_fluxo linhas[128];unsigned total=0;
    for(unsigned i=0;i<tam;){
        unsigned fim=i;while(fim<tam&&s[fim]!='\n')fim++;
        if(total==128)return pt_erro("ORDENAR aceita até 128 linhas.",2);
        linha_fluxo nova={i,fim-i};unsigned j=total;
        while(j&&comparar_linhas(s,linhas[j-1],nova)>0){linhas[j]=linhas[j-1];j--;}
        linhas[j]=nova;total++;i=fim<tam?fim+1:fim;
    }
    for(unsigned i=0;i<total;i++)exibir_linha_fluxo(s+linhas[i].inicio,linhas[i].n);
    return 0;
}
static bool pt_inteiro(const char *s,int32_t *r){
    if(!s||!*s)return false;
    bool neg=*s=='-';if(*s=='-'||*s=='+')s++;
    uint32_t n=0,lim=neg?2147483648u:2147483647u;if(!*s)return false;
    while(*s){if(*s<'0'||*s>'9')return false;unsigned d=(unsigned)(*s++-'0');if(n>(lim-d)/10u)return false;n=n*10u+d;}
    *r=neg?(int32_t)(0u-n):(int32_t)n;return true;
}
static int pt_testar(char **v,unsigned n){
    if(n==3){
        if(pt_nome(v[1],"-Z",0))return v[2][0]?1:0;
        if(pt_nome(v[1],"-N",0))return v[2][0]?0:1;
        if(pt_nome(v[1],"-V",0))return var_buscar(v[2])>=0?0:1;
        if(pt_nome(v[1],"-E","-F")||pt_nome(v[1],"-D",0)){
            char p[CAMINHO_MAX];if(!resolver(v[2],p))return 2;
            const entrada_arquivo *e=arquivos_obter(p);
            if(pt_nome(v[1],"-D",0))return arquivos_diretorio(p)?0:1;
            if(pt_nome(v[1],"-F",0))return e&&e->tipo==1?0:1;
            return e||arquivos_diretorio(p)?0:1;
        }
    }else if(n==4){
        if(!strcmp(v[2],"=")||!strcmp(v[2],"=="))return strcmp(v[1],v[3])?1:0;
        if(!strcmp(v[2],"!="))return strcmp(v[1],v[3])?0:1;
        int32_t a,b;if(!pt_inteiro(v[1],&a)||!pt_inteiro(v[3],&b))return pt_erro("TESTAR: comparação numérica exige inteiros.",2);
        bool r;
        if(pt_nome(v[2],"-EQ",0))r=a==b;else if(pt_nome(v[2],"-NE",0))r=a!=b;
        else if(pt_nome(v[2],"-LT",0))r=a<b;else if(pt_nome(v[2],"-LE",0))r=a<=b;
        else if(pt_nome(v[2],"-GT",0))r=a>b;else if(pt_nome(v[2],"-GE",0))r=a>=b;
        else return pt_erro("TESTAR: operador numérico desconhecido.",2);
        return r?0:1;
    }
    return pt_erro("Uso: TESTAR -E/-F/-D/-Z/-N/-V valor ou TESTAR a =/!=/-EQ/-NE/-LT/-LE/-GT/-GE b",2);
}
static int pt_calcular(char **v,unsigned n){
    if(n!=4)return pt_erro("Uso: CALCULAR VAR +|-|'*'|/|% inteiro",2);
    int i=var_buscar(v[1]);int32_t a,b;int64_t r;
    if(i<0||!pt_inteiro(variaveis[i].valor,&a)||!pt_inteiro(v[3],&b))return pt_erro("CALCULAR: variável e operando devem ser inteiros.",2);
    if(!strcmp(v[2],"+"))r=(int64_t)a+b;
    else if(!strcmp(v[2],"-"))r=(int64_t)a-b;
    else if(!strcmp(v[2],"*")||pt_nome(v[2],"X",0))r=(int64_t)a*b;
    else if(!strcmp(v[2],"/")||!strcmp(v[2],"%")){
        if(!b)return pt_erro("CALCULAR: divisão por zero.",1);
        if(a==INT32_MIN&&b==-1)r=v[2][0]=='/'?2147483648ll:0;
        else r=v[2][0]=='/'?a/b:a%b;
    }else return pt_erro("CALCULAR: operador inválido.",2);
    if(r<INT32_MIN||r>INT32_MAX)return pt_erro("CALCULAR: resultado fora do limite.",1);
    char texto[12];inteiro_texto((int32_t)r,texto);return var_definir(v[1],texto,false)?0:pt_erro("CALCULAR: variável protegida.",2);
}
static uint8_t script_classificar(char *raw,unsigned *off){
    char *p=pular_espacos(raw);if(!*p||*p=='#')return SC_VAZIO;
    const char *a=p;while(*p&&*p!=' '&&*p!='\t')p++;
    unsigned n=(unsigned)(p-a);char nome[24];if(n>=sizeof nome)return SC_COMANDO;
    memcpy(nome,a,n);nome[n]=0;p=pular_espacos(p);*off=(unsigned)(p-raw);
    if(pt_nome(nome,"SE",0))return SC_SE;
    if(pt_nome(nome,"SENAO",0))return SC_SENAO;
    if(pt_nome(nome,"FIM-SE",0))return SC_FIM_SE;
    if(pt_nome(nome,"ENQUANTO",0))return SC_ENQUANTO;
    if(pt_nome(nome,"FIM-ENQUANTO",0))return SC_FIM_ENQUANTO;
    if(pt_nome(nome,"PARE",0))return SC_PARE;
    if(pt_nome(nome,"CONTINUE","CONTINUAR"))return SC_CONTINUE;
    return SC_COMANDO;
}
static int script_erro_linha(unsigned linha){
    brsh_escrever("Sintaxe inválida na linha ");brsh_numero(linha);brsh_linha(". Script não executado.");return 2;
}
static int script_iniciar(char **v,unsigned n){
    if(script.ativo)return pt_erro("Scripts aninhados ainda não são permitidos.",2);
    bool continuar=n>1&&iguais_sem_caixa(v[1],"--CONTINUAR");unsigned i=continuar?2:1;
    if(i>=n||n-i-1>SCRIPT_ARGS_MAX)return pt_erro("Uso: RODAR-SCRIPT [--CONTINUAR] arquivo [até 9 argumentos]",2);
    char caminho[CAMINHO_MAX];if(!resolver(v[i],caminho))return 2;
    const entrada_arquivo *e=arquivos_obter(caminho);
    if(!e||e->tipo!=1||!e->tamanho||e->tamanho>SCRIPT_MAX||!texto_valido(e->dados,e->tamanho))
        return pt_erro("Script deve ser um arquivo de texto de 1 a 8192 bytes.",2);
    /* Pré-valida cada comando e os blocos antes de executar qualquer efeito. */
    char raw[TAM_LINHA];shell_sequencia seq;unsigned linhas=0,ninho=0;
    script_instr meta[SCRIPT_LINHAS_MAX]={0};
    struct {unsigned abre,senao;uint8_t tipo;} pilha[SCRIPT_NINHO_MAX];
    for(unsigned pos=0;pos<e->tamanho;){
        unsigned inicio=pos;while(pos<e->tamanho&&e->dados[pos]!='\n')pos++;
        unsigned fim=pos;if(fim>inicio&&e->dados[fim-1]=='\r')fim--;
        if(linhas>=SCRIPT_LINHAS_MAX||fim-inicio>=TAM_LINHA)return pt_erro("Script excede 128 linhas ou 159 bytes por linha.",2);
        memcpy(raw,e->dados+inicio,fim-inicio);raw[fim-inicio]=0;
        unsigned off=0,i=linhas++;uint8_t tipo=script_classificar(raw,&off);meta[i]=(script_instr){(uint16_t)inicio,(uint16_t)fim,0,tipo,(uint8_t)off};
        if(tipo==SC_COMANDO){if(!shell_separar(raw,&seq))return script_erro_linha(linhas);}
        else if(tipo==SC_SE||tipo==SC_ENQUANTO){
            if(ninho>=SCRIPT_NINHO_MAX||!shell_separar(raw+off,&seq)||!seq.total)return script_erro_linha(linhas);
            pilha[ninho].abre=i;pilha[ninho].senao=UINT32_MAX;pilha[ninho].tipo=tipo;ninho++;
        }else if(tipo!=SC_VAZIO){
            if(raw[off]&&raw[off]!='#')return script_erro_linha(linhas);
            if(tipo==SC_SENAO){
                if(!ninho||pilha[ninho-1].tipo!=SC_SE||pilha[ninho-1].senao!=UINT32_MAX)return script_erro_linha(linhas);
                meta[pilha[ninho-1].abre].salto=(uint16_t)(i+1);pilha[ninho-1].senao=i;
            }else if(tipo==SC_FIM_SE){
                if(!ninho||pilha[ninho-1].tipo!=SC_SE)return script_erro_linha(linhas);
                ninho--;unsigned alvo=pilha[ninho].senao==UINT32_MAX?pilha[ninho].abre:pilha[ninho].senao;
                meta[alvo].salto=(uint16_t)(i+1);
            }else if(tipo==SC_FIM_ENQUANTO){
                if(!ninho||pilha[ninho-1].tipo!=SC_ENQUANTO)return script_erro_linha(linhas);
                ninho--;unsigned a=pilha[ninho].abre;meta[a].salto=(uint16_t)(i+1);meta[i].salto=(uint16_t)a;
            }else if(tipo==SC_PARE||tipo==SC_CONTINUE){
                unsigned k=ninho;while(k&&pilha[k-1].tipo!=SC_ENQUANTO)k--;
                if(!k)return script_erro_linha(linhas);
                meta[i].salto=(uint16_t)pilha[k-1].abre;
            }
        }
        if(pos<e->tamanho)pos++;
    }
    if(ninho)return script_erro_linha(pilha[ninho-1].abre+1);
    for(unsigned k=i+1;k<n;k++)if(comprimento(v[k])>=VAR_VALOR)return pt_erro("Argumento de script excede 95 bytes.",2);
    memset(&script,0,sizeof script);script.ativo=true;script.continuar=continuar;script.argc=n-i-1;script.tam=e->tamanho;script.total=linhas;memcpy(script.instr,meta,linhas*sizeof meta[0]);
    copiar_texto(script.nome,caminho,sizeof script.nome);
    for(unsigned k=0;k<script.argc;k++)copiar_texto(script.args[k],v[i+1+k],VAR_VALOR);
    memcpy(script.texto,e->dados,e->tamanho);script.texto[e->tamanho]=0;
    brsh_escrever("BRSH: iniciando script ");brsh_linha(script.nome);return 0;
}
static void script_terminar(unsigned codigo){
    status_shell=codigo;leitura_pendente=false;espera_pid=0;continuacao.ativo=false;
    brsh_escrever("BRSH: script finalizado, status ");brsh_numero(codigo);brsh_linha(".");
    memset(&script,0,sizeof script);area_sujar();
}
static const char *nomes_internos[]={"ADICIONAR-NO-ARQUIVO", "AGUARDAR", "AJUDA", "ALTERAR-PROPRIEDADE", "APAGAR", "APELIDO", "APLICATIVOS", "ARQUIVOS", "ARVORE", "BAIXAR", "BUSCAR", "BUSCAR-ARQUIVO", "CALCULADORA", "CALCULAR", "CAMINHO", "CONFIGURACOES", "CONTAR", "COPIAR", "COPIAR-ARQUIVO", "COPIAR-PARA", "COPIAR-PASTA", "CRIAR-ARQUIVO", "CRIAR-PASTA", "DATA", "DEP-CONTINUAR", "DEP-ELEMENTO", "DEP-ESTADO", "DEP-LINHA", "DEP-LOCAL", "DEP-PASSO", "DEP-PAUSAR", "DEP-PONTO", "DEP-PONTOS", "DEP-REMOVER-PONTO", "DEP-VALOR", "DEP-VARS", "DEPURAR", "DHCP", "DNS", "DRIVER", "DRIVERS", "EDITOR", "ENCERRAR", "ENTRAR", "ESPACO", "EXECUTAR", "EXECUTAR-APP", "EXEMPLO", "EXPORTAR", "FAT", "FATAPP", "FATCOPIAR", "FATLISTAR", "FATVER", "FONTE", "FPU", "GRAFICOS", "HISTORICO", "HTTP", "IMPORTAR", "IMPRIMA", "IMPRIMIR", "INSTALAR", "IPC", "IR-PARA", "JOGAR", "LER", "LER-ARQUIVO", "LIMPAR", "LISTAR", "LISTAR-PASTA", "MANUAL", "MEMORIA", "MIGRAR", "MIGRAR3", "MODIFICAR-PERMISSOES", "MONITOR", "MOSTRAR-DIR", "MOVER", "MOVER-ARQUIVO", "MOVER-PARA", "MOVER-PASTA", "NATIVO", "NAVEGADOR", "ORDENAR", "P", "PAGINAS", "PAPEL", "PARAR", "PASTA", "PCI", "PING", "PRANCHETA", "PRINTAR-DIR", "PROCESSOS", "PROGRAMAS", "PROTECAO", "QUAL", "REDE", "REMOVER-APELIDO", "REMOVER-ARQUIVO", "REMOVER-PASTA", "REMOVER-VARIAVEL", "RENOMEAR", "RENOMEAR-ARQUIVO", "RENOMEAR-PASTA", "RODAR-SCRIPT", "SAIR", "SALTAR-PARA", "SCRIPT", "SOBRE", "SOBRESCREVER-ARQUIVO", "TAREFAS", "TCP", "TECLADO", "TEMA", "TEMPO", "TESTAR", "TRABALHOS", "UDP", "VARIAVEIS", "VER", "VOLTAR-DIR", "VOLUME"};
static bool comando_interno(const char *nome){
    nome=apelido_alvo(nome);
    for(unsigned i=0;i<sizeof nomes_internos/sizeof *nomes_internos;i++)if(iguais_sem_caixa(nome,nomes_internos[i]))return true;
    return false;
}
/* Perfil de atalhos: dados, nunca um script. Importação tudo-ou-nada. */
static const char perfil_marca[]="FURYA-BRSH-APELIDOS 1\n";
#define PERFIL_MAX 1024u
static const char *perfil_alvo(const char *nome){
    for(unsigned i=0;i<sizeof lista_pt/sizeof *lista_pt;i++)if(iguais_sem_caixa(nome,lista_pt[i].nome)){
        const char *alvo=lista_pt[i].nome;
        if(iguais_sem_caixa(alvo,"APELIDO")||iguais_sem_caixa(alvo,"REMOVER-APELIDO"))return 0;
        return alvo;
    }return 0;
}
static bool perfil_nome_livre(const char *nome){
    if(!apelido_nome(nome))return false;
    for(unsigned i=0;i<sizeof nomes_internos/sizeof *nomes_internos;i++)if(iguais_sem_caixa(nome,nomes_internos[i]))return false;
    for(unsigned i=0;i<sizeof apelidos_pt/sizeof *apelidos_pt;i++)if(iguais_sem_caixa(nome,apelidos_pt[i].nome))return false;
    char caminho[CAMINHO_MAX];return !procurar_comando(nome,caminho);
}
static bool perfil_analisar(const entrada_arquivo *e,apelido_pessoal *novo){
    unsigned m=sizeof perfil_marca-1;
    if(!e||e->tipo!=1||e->tamanho<m||e->tamanho>PERFIL_MAX )return false;
    for(unsigned i=0;i<m;i++)if(e->dados[i]!=perfil_marca[i])return false;
    memset(novo,0,APELIDOS_MAX*sizeof *novo);
    unsigned p=m,n=0;
    while(p<e->tamanho){
        unsigned a=p;while(p<e->tamanho&&e->dados[p]!='='&&e->dados[p]!='\n')p++;
        if(p==e->tamanho||e->dados[p]!='='||p-a==0||p-a>=sizeof novo[0].nome||n==APELIDOS_MAX)return false;
        char nome[24],alvo[32];memcpy(nome,e->dados+a,p-a);nome[p-a]=0;
        if(comprimento(nome)!=p-a||!perfil_nome_livre(nome))return false;
        for(unsigned i=0;i<n;i++)if(iguais_sem_caixa(novo[i].nome,nome))return false;
        a=++p;while(p<e->tamanho&&e->dados[p]!='\n')p++;
        if(p==e->tamanho||p-a==0||p-a>=sizeof alvo)return false;
        memcpy(alvo,e->dados+a,p-a);alvo[p-a]=0;
        if(comprimento(alvo)!=p-a)return false;
        const char *canon=perfil_alvo(alvo);if(!canon)return false;
        copiar_texto(novo[n].nome,nome,sizeof novo[n].nome);novo[n++].alvo=canon;p++;
    }
    return true;
}
static int pt_perfil(bool carregar,const char *arg){
    char caminho[CAMINHO_MAX];
    if(!resolver(arg,caminho))return 2;
    if(pt_reservado(caminho)||arquivos_diretorio(caminho))return pt_erro("Caminho de perfil inválido ou protegido.",1);
    const entrada_arquivo *e=arquivos_obter(caminho);
    apelido_pessoal novo[APELIDOS_MAX];
    if(carregar){
        if(!perfil_analisar(e,novo))return pt_erro("Perfil inválido; atalhos atuais preservados.",1);
        memcpy(apelidos_usuario,novo,sizeof novo);brsh_linha("Perfil de apelidos carregado.");return 0;
    }
    if(e&&!perfil_analisar(e,novo))return pt_erro("Destino já existe e não é um perfil válido; nenhum dado alterado.",1);
    if(!editor_pode_mover(0,caminho))return pt_erro("Guarde o documento atual antes de salvar o perfil.",1);
    char dados[PERFIL_MAX+1];unsigned n=sizeof perfil_marca-1;memcpy(dados,perfil_marca,n);
    for(unsigned i=0;i<APELIDOS_MAX;i++)if(apelidos_usuario[i].nome[0]){
        unsigned a=comprimento(apelidos_usuario[i].nome),b=comprimento(apelidos_usuario[i].alvo);
        if(a+b+2>PERFIL_MAX-n)return pt_erro("Perfil excede o limite.",1);
        memcpy(dados+n,apelidos_usuario[i].nome,a);n+=a;dados[n++]='=';
        memcpy(dados+n,apelidos_usuario[i].alvo,b);n+=b;dados[n++]='\n';
    }
    dados[n]=0;
    if(!arquivos_gravar(caminho,dados,n))return pt_erro(arquivos_erro(),1);
    editor_atualizar_mudanca(0,caminho);brsh_linha("Perfil de apelidos salvo.");return 0;
}
static int pt_apelido(const char *cmd,char **v,unsigned n){
    bool remover=iguais_sem_caixa(cmd,"REMOVER-APELIDO");
    if(!remover&&n==1){apelidos_listar();return 0;}
    if(!remover&&n==3&&(iguais_sem_caixa(v[1],"--SALVAR")||iguais_sem_caixa(v[1],"--CARREGAR")))return pt_perfil(iguais_sem_caixa(v[1],"--CARREGAR"),v[2]);
    if(n!=(remover?2u:3u)||!apelido_nome(v[1]))return pt_erro(remover?"Uso: REMOVER-APELIDO nome":"Uso: APELIDO [nome comando]",2);
    int pos=apelido_buscar(v[1]);
    if(remover){if(pos<0)return pt_erro("Apelido pessoal não encontrado.",1);memset(&apelidos_usuario[pos],0,sizeof apelidos_usuario[pos]);brsh_linha("Apelido removido.");return 0;}
    if(pos<0&&comando_interno(v[1]))return pt_erro("Nome reservado por comando incorporado.",2);
    if(pos<0){
        char caminho[CAMINHO_MAX];if(procurar_comando(v[1],caminho))return pt_erro("Nome já identifica executável do PATH.",2);
    }
    /* Apenas comandos PT-BR discriminados pelo catálogo, sem texto executável,
       argumentos prefixados, cadeia de aliases ou sombra dos nomes existentes. */
    const char *alvo=0;
    if(apelido_buscar(v[2])>=0)return pt_erro("Apelidos pessoais não podem apontar para outro apelido pessoal.",2);
    const char *canon=apelido_alvo(v[2]);
    for(unsigned i=0;i<sizeof lista_pt/sizeof *lista_pt;i++)if(iguais_sem_caixa(canon,lista_pt[i].nome)){alvo=lista_pt[i].nome;break;}
    if(!alvo||iguais_sem_caixa(alvo,"APELIDO")||iguais_sem_caixa(alvo,"REMOVER-APELIDO"))
        return pt_erro("Escolha comando PT-BR do catálogo; não use scripts ou argumentos.",2);
    if(pos<0){for(unsigned i=0;i<APELIDOS_MAX;i++)if(!apelidos_usuario[i].nome[0]){pos=(int)i;break;}}
    if(pos<0)return pt_erro("Limite de 16 apelidos pessoais.",1);
    copiar_texto(apelidos_usuario[pos].nome,v[1],sizeof apelidos_usuario[pos].nome);apelidos_usuario[pos].alvo=alvo;
    brsh_escrever("Apelido definido: ");brsh_escrever(apelidos_usuario[pos].nome);brsh_escrever(" -> ");brsh_linha(alvo);return 0;
}
/* Projeto inicial para aprender P dentro do próprio Furya, sem ferramentas
 * hospedadas. Pré-validação completa e rollback apenas dos itens criados. */
static int p_novo_projeto(const char *arg,bool gui){
    char pasta[CAMINHO_MAX],pai[CAMINHO_MAX],caminhos[3][CAMINHO_MAX];
    const char *nomes[]={"principal.lp",gui?"ui.lp":"util.lp","README.txt"};
    const char *fontes[]={
        "usar \"util.lp\";\n\ninicio() {\n    cadeia nome;\n    exibir(\"Seu nome: \");\n    ler(nome);\n    exibir(saudacao(nome));\n    retorne 0;\n}\n",
        "funcao cadeia saudacao(cadeia nome) efeitos nenhum {\n    retorne \"Ola, \" + aparar_texto(nome) + \"!\";\n}\n",
        "PROJETO LINGUAGEM P\n\n1. IR-PARA nesta pasta.\n2. P --VERIFICAR principal.lp\n3. P principal.lp\n4. EDITOR principal.lp\n\nFurya Code: Ctrl+N novo, Ctrl+S salvar, Ctrl+J verificar, F7 executar, Ctrl+Shift+G definicao e Ctrl+Shift+F buscar.\nManual: F9.\n"
    };
    if(gui){
        fontes[0]="usar \"ui.lp\";\n\ninicio(){\n    se(grafico_abrir()!=0){retorne 1;}\n    inteiro cliques=0;desenhar(cliques);\n    sempre{\n        inteiro t=grafico_tecla();\n        se(t==113||t==81||t==265){pare;}\n        inteiro ev=grafico_clique();\n        se(dentro(ev,80,90,160,40)){cliques+=1;exibir(\"GUI: clique \");exibir(cliques);desenhar(cliques);}\n        esperar(10);\n    }\n    grafico_fechar();retorne 0;\n}\n";
        fontes[1]="funcao logico dentro(inteiro ev,inteiro x,inteiro y,inteiro l,inteiro a) efeitos nenhum{\n    se(ev<=0){retorne falso;}\n    inteiro cx=(ev-1)%65536;inteiro cy=(ev-1)/65536;\n    retorne cx>=x&&cx<x+l&&cy>=y&&cy<y+a;\n}\n\nfuncao vazio desenhar(inteiro n) efeitos io{\n    grafico_limpar(cor_rgb(11,20,30));\n    grafico_retangulo(12,12,296,176,cor_rgb(24,39,49));\n    grafico_texto(20,30,cor_rgb(95,241,190),\"MEU APP P\");\n    grafico_retangulo(80,90,160,40,cor_rgb(30,63,62));\n    grafico_texto(105,103,cor_rgb(95,241,190),\"CLIQUE AQUI\");\n    grafico_texto(20,150,cor_rgb(238,247,248),\"Cliques: \"+inteiro_para_cadeia(n));\n    grafico_apresentar();\n}\n";
        fontes[2]="PROJETO GRAFICO P\n\nIR-PARA nesta pasta. P --VERIFICAR principal.lp e P principal.lp. Clique no botao para contar; Q ou Esc encerra.\nui.lp: modulo com desenho e hit-test. Canvas 320x200, sem acesso ao host.\nEDITOR principal.lp; Ctrl+Shift+G para definicoes; F7 executa.\n";
    }
    if(!resolver(arg,pasta)||pt_reservado(pasta)||arquivos_subarvore("/dados-p",pasta)||arquivos_diretorio(pasta)||arquivos_obter(pasta)||
       !caminho_resolver(pasta,"..",pai)||!arquivos_diretorio(pai)||editor_arquivo_em_uso(pasta))
        return pt_erro("P --NOVO exige pasta inexistente dentro de diretório BRFS válido.",1);
    for(const char *c=pasta;*c;c++)if(!((*c>='a'&&*c<='z')||(*c>='A'&&*c<='Z')||(*c>='0'&&*c<='9')||*c=='/'||*c=='-'||*c=='_'||*c=='.'))
        return pt_erro("P --NOVO: use letras, números, hífen, sublinhado e ponto no caminho.",2);
    for(unsigned i=0;i<3;i++){
        if(!caminho_resolver(pasta,nomes[i],caminhos[i])||!arquivos_subarvore(pasta,caminhos[i])||
           arquivos_obter(caminhos[i])||editor_arquivo_em_uso(caminhos[i])||comprimento(fontes[i])>arquivos_limite_bytes())
            return pt_erro("P --NOVO não pode criar arquivos nesse caminho/volume.",1);
    }
    if(!arquivos_criar_pasta(pasta))return pt_erro(arquivos_erro(),1);
    unsigned feitos=0;
    for(;feitos<3;feitos++)if(!arquivos_gravar(caminhos[feitos],fontes[feitos],comprimento(fontes[feitos])))break;
    if(feitos!=3){
        bool rollback=true;while(feitos){feitos--;if(!arquivos_apagar(caminhos[feitos]))rollback=false;}
        if(!arquivos_apagar(pasta))rollback=false;
        return pt_erro(rollback?"P --NOVO: não foi possível criar; arquivos recém-criados removidos.":"P --NOVO: criação incompleta; confira a nova pasta.",1);
    }
    brsh_escrever("P: projeto criado: ");brsh_linha(pasta);
    brsh_escrever("Verificar: P --VERIFICAR ");brsh_linha(caminhos[0]);
    brsh_escrever("Executar: P ");brsh_linha(caminhos[0]);
    brsh_escrever("Editar: EDITOR ");brsh_linha(caminhos[0]);
    return 0;
}
static int pt_p_cli(char **v,unsigned n){
    if(n==1)return -1; // demonstração histórica pré-compilada
    if(n==2&&iguais_sem_caixa(v[1],"--AJUDA"))return pt_erro("P --NOVO/--NOVO-GUI pasta | P arquivo.lp [args] | P --VERIFICAR arquivo.lp | P --DEPURAR arquivo.lp [args]",0);
    if(iguais_sem_caixa(v[1],"--NOVO")||iguais_sem_caixa(v[1],"--NOVO-GUI"))return n==3?p_novo_projeto(v[2],iguais_sem_caixa(v[1],"--NOVO-GUI")):pt_erro("Uso: P --NOVO/--NOVO-GUI pasta",2);
    bool verificar=iguais_sem_caixa(v[1],"--VERIFICAR"),depurar=iguais_sem_caixa(v[1],"--DEPURAR");unsigned i=(verificar||depurar)?2:1;
    if(i>=n||(verificar&&n!=i+1))return pt_erro("Uso: P [--VERIFICAR|--DEPURAR] arquivo.lp [args]",2);
    char caminho[CAMINHO_MAX];if(!resolver_execucao(v[i],caminho)||!p_extensao(caminho))return pt_erro("P exige um arquivo .lp existente.",1);
    const entrada_arquivo *e=arquivos_obter(caminho);if(!e||e->tipo!=1)return pt_erro("P exige um arquivo .lp existente.",1);
    if(!fonte_p_valida(e))return pt_erro("P: fonte vazio, binário ou inválido.",1);
    if(verificar){
        p_diagnostico d={0};
        if(programa_verificar_arquivo(caminho,e->dados,&d)){brsh_escrever("P: fonte verificado: ");brsh_linha(caminho);return 0;}
        brsh_erro("P: ");brsh_erro(d.arquivo[0]?d.arquivo:caminho);char num[12];
        brsh_erro(":");numero_texto(d.linha,num);brsh_erro(num);brsh_erro(":");numero_texto(d.coluna,num);brsh_erro(num);
        brsh_erro(" ");brsh_erro(d.mensagem[0]?d.mensagem:"Falha de compilação");brsh_erro("\n");return 1;
    }
    p_argumentos a;if(!programa_argumentos_vetor(n-i-1,v+i+1,&a))return pt_erro("P: limite de 9 argumentos.",2);
    ambiente_processo ambiente;brsh_ambiente_exportar(&ambiente);
    int st=lancar_p(caminho,&a,&ambiente);if(!st&&depurar&&!programa_debug_pausar(programa_ultimo_pid()))return 1;return st;
}
static int executar_pt(shell_palavras *p){
    unsigned n=p->argc;char **v=p->argv;if(!n)return 0;
    const char *cmd=apelido_alvo(v[0]);
    if(pt_nome(cmd,"P",0))return pt_p_cli(v,n);
    if(pt_nome(cmd,"APELIDO","REMOVER-APELIDO"))return pt_apelido(cmd,v,n);
    if(iguais_sem_caixa(cmd,"PRANCHETA")){
        if(n==1){unsigned bytes;clipboard_ler(&bytes);brsh_escrever("Área de transferência: ");brsh_numero(bytes);brsh_linha(" bytes na sessão.");return 0;}
        if(n==2&&iguais_sem_caixa(v[1],"--LIMPAR")){clipboard_limpar();brsh_linha("Área de transferência limpa.");return 0;}
        return pt_erro("Uso: PRANCHETA [--LIMPAR]",2);
    }
    if(iguais_sem_caixa(cmd,"HISTORICO")&&n>1){
        if(n!=2||!iguais_sem_caixa(v[1],"--LIMPAR"))return pt_erro("Uso: HISTORICO [--LIMPAR]",2);
        memset(historico,0,sizeof historico);num_historico=0;pos_historico=-1;
        memset(hist_consulta,0,sizeof hist_consulta);hist_tam=0;hist_encontrado=-1;busca_historico=false;
        brsh_linha("Histórico da sessão limpo.");return 0;
    }
    if(pt_nome(cmd,"AJUDA",0)&&n==2){
        const char *alvo=apelido_alvo(v[1]);if(alvo!=v[1]){brsh_escrever("Apelido: ");brsh_escrever(v[1]);brsh_escrever(" -> ");brsh_linha(alvo);}
        for(unsigned i=0;i<sizeof lista_pt/sizeof *lista_pt;i++)if(iguais_sem_caixa(alvo,lista_pt[i].nome)){brsh_linha(lista_pt[i].uso);return 0;}
        return pt_erro("Use AJUDA para o catálogo ou MANUAL para detalhes dos comandos do Furya.",0);
    }
    if(pt_nome(cmd,"AJUDA",0)&&n==1){
        ajuda();brsh_linha("BRSH PT-BR | comandos adicionais:");
        for(unsigned i=0;i<sizeof lista_pt/sizeof *lista_pt;i++)brsh_linha(lista_pt[i].uso);
        for(unsigned i=0;i<sizeof apelidos_pt/sizeof *apelidos_pt;i++){brsh_escrever(apelidos_pt[i].nome);brsh_escrever(" -> ");brsh_linha(apelidos_pt[i].alvo);}
        brsh_linha("Gramática: aspas, variáveis, ; && || | < > >> 2> 2>> 2>&1 (texto síncrono).");brsh_linha("Tab: completar. Ctrl+R: buscar histórico. Ctrl+PgUp/PgDn: saída anterior.");listar_path();return 0;
    }
    if(pt_nome(cmd,"DEPURAR",0)){
        if(n<2)return pt_erro("Uso: DEPURAR arquivo.lp [args]",2);
        char alvo[CAMINHO_MAX];if(!resolver_execucao(v[1],alvo)||!p_extensao(alvo))return pt_erro("DEPURAR exige programa P (.lp).",2);
        p_argumentos a;if(!programa_argumentos_vetor(n-2,v+2,&a))return pt_erro("P: limite de 9 argumentos.",2);
        ambiente_processo ambiente;brsh_ambiente_exportar(&ambiente);
        int st=lancar_p(alvo,&a,&ambiente);if(!st&&!programa_debug_pausar(programa_ultimo_pid()))return 1;return st;
    }
    if(iguais_sem_caixa(cmd,"DEP-ELEMENTO")){
        uint32_t pid,linha,coluna=0;
        if((n!=4&&n!=5)||!pid_ler(v[1],&pid)||!pid||!pid_ler(v[3],&linha)||(n==5&&!pid_ler(v[4],&coluna)))
            return pt_erro("Uso: DEP-ELEMENTO pid nome índice [coluna]",2);
        return programa_debug_elemento(pid,v[2],linha,n==5,coluna)?0:pt_erro("DEP: elemento fora do limite, tipo, escopo ou estado incompatível.",1);
    }
    if(pt_nome(cmd,"DEP-VARS","DEP-VALOR")){
        uint32_t pid=programa_ultimo_pid();bool valor=pt_nome(cmd,"DEP-VALOR",0);
        if((valor&&n!=3)||(!valor&&n>2)||(n>=2&&!pid_ler(v[1],&pid))||!pid)
            return pt_erro("Uso: DEP-VARS [pid] ou DEP-VALOR pid nome.",2);
        return programa_debug_variaveis(pid,valor?v[2]:0)?0:pt_erro("DEP: variável fora do escopo, PID ou estado incompatível.",1);
    }
    if(pt_nome(cmd,"DEP-PONTO","DEP-REMOVER-PONTO")||pt_nome(cmd,"DEP-PONTOS",0)){
        uint32_t pid=programa_ultimo_pid(),l=0;
        bool lista=pt_nome(cmd,"DEP-PONTOS",0);
        if((lista&&n>2)||(!lista&&(n<3||n>4))||(n>=2&&!pid_ler(v[1],&pid))||!pid||(!lista&&!pid_ler(v[2],&l)))
            return pt_erro("Uso: DEP-PONTO pid linha [fonte]; DEP-REMOVER-PONTO pid linha [fonte]; DEP-PONTOS [pid].",2);
        bool ok=lista?programa_debug_pontos(pid):programa_debug_ponto(pid,l,n==4?v[3]:0,pt_nome(cmd,"DEP-REMOVER-PONTO",0));
        return ok?0:pt_erro("DEP: ponto inválido, limite, fonte ou estado incompatível.",1);
    }
    if(pt_nome(cmd,"DEP-PASSO","DEP-LINHA")||pt_nome(cmd,"DEP-ESTADO","DEP-LOCAL")||pt_nome(cmd,"DEP-PAUSAR","DEP-CONTINUAR")){
        uint32_t pid=programa_ultimo_pid(),celula=0;bool local=pt_nome(cmd,"DEP-LOCAL",0);
        if((local&&n!=3)||(!local&&n>2)||(n>=2&&!pid_ler(v[1],&pid))||(local&&!pid_ler(v[2],&celula))||!pid)
            return pt_erro("Uso: DEP-LOCAL pid célula; demais comandos DEP [pid].",2);
        bool ok=local?programa_debug_local(pid,celula):pt_nome(cmd,"DEP-ESTADO",0)?programa_debug_estado(pid):
            pt_nome(cmd,"DEP-PAUSAR",0)?programa_debug_pausar(pid):pt_nome(cmd,"DEP-CONTINUAR",0)?programa_debug_continuar(pid):
            programa_debug_passo(pid,pt_nome(cmd,"DEP-LINHA",0));
        return ok?0:pt_erro("DEP: PID, estado ou célula inválidos.",1);
    }
    if(pt_nome(cmd,"DATA",0)){
        if(n!=1)return pt_erro("Uso: DATA",2);
        data_rtc d;char b[20];if(!rtc_agora(&d))return pt_erro("RTC indisponível ou inválido.",1);
        rtc_formatar(&d,b);brsh_escrever("RTC: ");brsh_linha(b);return 0;
    }
    if(pt_nome(cmd,"CONFIGURACOES",0)){if(n!=1)return pt_erro("Uso: CONFIGURACOES",2);area_configurar();return 0;}
    if(pt_nome(cmd,"NAVEGADOR",0)){
        if(n==1){area_abrir(APP_NAVEGADOR);return 0;}
        if(n==2&&iguais_sem_caixa(v[1],"--REDE")){navegador_abrir_rede();return 0;}
        if(n>=3&&(iguais_sem_caixa(v[1],"--PESQUISAR")||iguais_sem_caixa(v[1],"--WIKI"))){
            char consulta[256];unsigned k=0;
            for(unsigned i=2;i<n;i++){
                unsigned m=(unsigned)comprimento(v[i]);if(k+m+(i>2?1u:0u)>=sizeof consulta)return pt_erro("Pesquisa longa demais.",2);
                if(i>2)consulta[k++]=' ';
                memcpy(consulta+k,v[i],m);k+=m;
            }
            consulta[k]=0;
            return navegador_pesquisar(consulta,iguais_sem_caixa(v[1],"--WIKI"))?0:pt_erro("Pesquisa não iniciada. Verifique a rede e o termo.",1);
        }
        if(n==2&&v[1][0]!='-')return navegador_ir(v[1],false)?0:pt_erro("Navegação não iniciada.",1);
        if(n==3&&iguais_sem_caixa(v[1],"--DIRETO"))return navegador_ir(v[2],true)?0:pt_erro("HTTP direto não iniciado.",1);
        return pt_erro("Uso: NAVEGADOR [URL|--REDE|--PESQUISAR termo|--WIKI termo|--DIRETO URL]",2);
    }
    if(pt_nome(cmd,"PAPEL",0)){
        if(n==1){brsh_escrever("Papel atual: ");brsh_linha(papel_nome());brsh_linha("Papéis: aurora, grade, minimal.");return 0;}
        int st=n==2?papel_definir(v[1]):0;
        if(!st)return pt_erro("Uso: PAPEL [aurora|grade|minimal]",2);
        brsh_escrever("Papel aplicado: ");brsh_linha(papel_nome());
        brsh_linha(st==2?"Preferência gravada no disco virtual.":"Preferência válida nesta sessão.");return 0;
    }
    if(pt_nome(cmd,"TEMA",0)){
        if(n==1){brsh_escrever("Tema atual: ");brsh_linha(tema_nome());brsh_linha("Temas: furya, nebula, ambar.");return 0;}
        int st=n==2?tema_definir(v[1]):0;
        if(!st)return pt_erro("Uso: TEMA [furya|nebula|ambar]",2);
        brsh_escrever("Tema aplicado: ");brsh_linha(tema_nome());
        brsh_linha(st==2?"Preferência gravada no disco virtual.":"Preferência válida nesta sessão.");return 0;
    }
    if(pt_nome(cmd,"QUAL",0)){
        if(n!=2)return pt_erro("Uso: QUAL nome",2);
        if(comando_interno(v[1])){brsh_escrever("Comando interno: ");brsh_linha(v[1]);int a=apelido_buscar(v[1]);if(a>=0){brsh_escrever("Apelido pessoal -> ");brsh_linha(apelidos_usuario[a].alvo);}return 0;}
        char alvo[CAMINHO_MAX];if(!procurar_comando(v[1],alvo))return pt_erro("Comando não encontrado no PATH.",127);
        brsh_linha(alvo);return 0;
    }
    if(pt_nome(cmd,"TESTAR",0))return pt_testar(v,n);
    if(pt_nome(cmd,"CALCULAR",0))return pt_calcular(v,n);
    if(pt_nome(cmd,"AGUARDAR",0))return n<=2?trabalho_aguardar(n==2?v[1]:0):pt_erro("Uso: AGUARDAR [pid]",2);
    if(pt_nome(cmd,"TRABALHOS",0)){if(n!=1)return 2;listar_programas();listar_nativos();return 0;}
    if(pt_nome(cmd,"EXECUTAR-APP",0)){
        if(n<2)return pt_erro("Uso: EXECUTAR-APP caminho [args]",2);
        char alvo[CAMINHO_MAX];if(!resolver_execucao(v[1],alvo))return 2;
        return lancar_expandido(alvo,n-2,v+2);
    }
    if(pt_nome(cmd,"RODAR-SCRIPT","FONTE")||pt_nome(cmd,"SCRIPT",0))return script_iniciar(v,n);
    if(pt_nome(cmd,"IMPRIMIR",0))return pt_imprimir(v,n);
    if(pt_nome(cmd,"CONTAR","BUSCAR")||pt_nome(cmd,"ORDENAR",0))return pt_filtro(cmd,v,n);
    if(pt_nome(cmd,"ARVORE","ESPACO")||pt_nome(cmd,"BUSCAR-ARQUIVO",0))return pt_inspecionar(cmd,v,n);
    if(pt_nome(cmd,"IMPRIMA",0))return pt_erro("Use IMPRIMIR --AJUDA.",2);
    if(pt_nome(cmd,"IR-PARA","ENTRAR"))return n<=2?pt_ir(n==2?v[1]:"/"):pt_erro("Uso: IR-PARA [pasta|-]",2);
    if(pt_nome(cmd,"VOLTAR-DIR",0))return n==1?pt_ir(".."):pt_erro("Uso: VOLTAR-DIR",2);
    if(pt_nome(cmd,"SALTAR-PARA",0))return n==2?pt_ir(v[1]):pt_erro("Uso: SALTAR-PARA <pasta>",2);
    if(pt_nome(cmd,"MOSTRAR-DIR","PRINTAR-DIR"))return n==1?pt_erro(pasta_atual,0):pt_erro("Uso: MOSTRAR-DIR",2);
    if(pt_nome(cmd,"LISTAR-PASTA","LISTAR")){
        unsigned arg=1;if(arg<n&&(iguais_sem_caixa(v[arg],"-A")||iguais_sem_caixa(v[arg],"--TODOS")))arg++;
        if(n>arg+1)return pt_erro("Uso: LISTAR-PASTA [-A] [pasta]",2);
        char caminho[CAMINHO_MAX];if(n==arg+1){if(!resolver(v[arg],caminho))return 2;}else copiar_texto(caminho,pasta_atual,sizeof caminho);
        if(!arquivos_diretorio(caminho))return pt_erro("Pasta não existe.",1);
        listar(caminho);return 0;
    }
    if(pt_nome(cmd,"CRIAR-PASTA","PASTA")||pt_nome(cmd,"CRIAR-ARQUIVO",0)){
        if(n!=2)return pt_erro("Informe um nome válido.",2);
        char caminho[CAMINHO_MAX];if(!resolver(v[1],caminho))return 2;
        if(!iguais_sem_caixa(cmd,"PASTA")&&pt_reservado(caminho))return pt_erro("Caminho de sistema protegido.",1);
        if(arquivos_obter(caminho)||arquivos_diretorio(caminho))return pt_erro("Nome já existe; nenhum dado alterado.",1);
        bool pasta=!iguais_sem_caixa(cmd,"CRIAR-ARQUIVO");
        if(!pasta&&!editor_pode_mover(0,caminho))return pt_erro("Guarde o documento atual.",1);
        if(!(pasta?arquivos_criar_pasta(caminho):arquivos_gravar(caminho,"",0)))return pt_erro(arquivos_erro(),1);
        if(!pasta)editor_atualizar_mudanca(0,caminho);
        return pt_erro(pasta?"Pasta criada.":"Arquivo criado.",0);
    }
    if(pt_nome(cmd,"REMOVER-PASTA","REMOVER-ARQUIVO")){
        if(n!=2)return pt_erro("Informe um nome válido.",2);
        char caminho[CAMINHO_MAX];if(!resolver(v[1],caminho))return 2;
        const entrada_arquivo *e=arquivos_obter(caminho);unsigned tipo=iguais_sem_caixa(cmd,"REMOVER-PASTA")?2u:1u;
        if(!e||e->tipo!=tipo)return pt_erro("Origem inexistente ou tipo incorreto.",1);
        if(pt_reservado(caminho)||brsh_pasta_em_uso(caminho)||editor_arquivo_em_uso(caminho))return pt_erro("Caminho protegido ou documento/pasta em uso.",1);
        if(!arquivos_apagar(caminho))return pt_erro(arquivos_erro(),1);
        return pt_erro("Removido.",0);
    }
    if(pt_nome(cmd,"COPIAR-PARA","MOVER-PARA")){
        if(n!=3)return pt_erro("Informe origem e destino.",2);
        char origem[CAMINHO_MAX];if(!resolver(v[1],origem))return 2;
        const entrada_arquivo *e=arquivos_obter(origem);if(!e)return pt_erro("Origem inexistente.",1);
        bool mover=iguais_sem_caixa(cmd,"MOVER-PARA");
        return pt_transferir(mover?(e->tipo==2?"MOVER-PASTA":"MOVER-ARQUIVO"):(e->tipo==2?"COPIAR-PASTA":"COPIAR-ARQUIVO"),v,n);
    }
    if(pt_nome(cmd,"COPIAR-PASTA","COPIAR-ARQUIVO")||pt_nome(cmd,"MOVER-PASTA","MOVER-ARQUIVO")||
       pt_nome(cmd,"RENOMEAR-PASTA","RENOMEAR-ARQUIVO")||pt_nome(cmd,"SOBRESCREVER-ARQUIVO","ADICIONAR-NO-ARQUIVO"))return pt_transferir(cmd,v,n);
    if(pt_nome(cmd,"LER-ARQUIVO",0)){
        if(n==1&&fluxo_in){brsh_escrever(fluxo_in);return 0;}
        if(n<2)return pt_erro("Uso: LER-ARQUIVO <arquivo> [arquivos...]",2);
        const entrada_arquivo *arquivos[SHELL_PALAVRAS_MAX];
        for(unsigned i=1;i<n;i++){
            char caminho[CAMINHO_MAX];if(!resolver(v[i],caminho))return 2;
            const entrada_arquivo *e=arquivos_obter(caminho);if(!e||e->tipo!=1)return pt_erro("Arquivo não encontrado.",1);
            if(!texto_valido(e->dados,e->tamanho))return pt_erro("Arquivo binário: use o visualizador ou a API de arquivos.",1);
            arquivos[i]=e;
        }
        for(unsigned i=1;i<n;i++){if(fluxo_capturando)brsh_escrever(arquivos[i]->dados);else brsh_linha(arquivos[i]->dados);}
        return 0;
    }
    if(pt_nome(cmd,"VARIAVEIS","EXPORTAR"))return pt_variaveis(v,n,iguais_sem_caixa(cmd,"EXPORTAR"));
    if(pt_nome(cmd,"REMOVER-VARIAVEL",0)){
        if(n<2)return pt_erro("Uso: REMOVER-VARIAVEL nome",2);
        for(unsigned i=1;i<n;i++){if(var_reservada(v[i]))return pt_erro("Variável reservada.",2);int k=var_buscar(v[i]);if(k>=0)memset(&variaveis[k],0,sizeof variaveis[k]);}
        return 0;
    }
    if(pt_nome(cmd,"LER",0)){
        if(n>2||(n==2&&(!var_nome_valido(v[1])||var_reservada(v[1]))))return pt_erro("Uso: LER [variável]",2);
        if(fluxo_in){
            char valor[VAR_VALOR];unsigned i=0;while(fluxo_in[i]&&fluxo_in[i]!='\n'&&fluxo_in[i]!='\r'&&i+1<sizeof valor){valor[i]=fluxo_in[i];i++;}
            if(fluxo_in[i]&&fluxo_in[i]!='\n'&&fluxo_in[i]!='\r')return pt_erro("Linha excede limite de LER.",2);
            valor[i]=0;if(n==2){if(!var_definir(v[1],valor,false))return pt_erro("Variável indisponível.",2);}else brsh_linha(valor);
            return 0;
        }
        copiar_texto(leitura_nome,n==2?v[1]:"",sizeof leitura_nome);leitura_pendente=true;return 0;
    }
    if(pt_nome(cmd,"MODIFICAR-PERMISSOES","ALTERAR-PROPRIEDADE"))return pt_erro("BRFS ainda não possui permissões ou proprietários POSIX.",2);
    if(pt_nome(cmd,"SAIR",0)){
        uint32_t codigo=status_shell;
        if(n>2||(n==2&&(!pid_ler(v[1],&codigo)||codigo>255)))return pt_erro("Uso: SAIR [0..255]",2);
        if(script.ativo){script.encerrar=true;return (int)codigo;}
        brsh_linha("Sessão do terminal recolhida. F1 retorna ao brsh.");area_recolher(APP_TERMINAL);return (int)codigo;
    }
    return -1;
}
typedef struct {
    char entrada[CAMINHO_MAX],saida[CAMINHO_MAX],erro[CAMINHO_MAX];
    bool anexar_saida,anexar_erro,mesclar,tem;
} redirecoes_pt;
static bool destino_fluxo(const char *p){
    const entrada_arquivo *e=arquivos_obter(p);
    return !pt_reservado(p)&&!arquivos_diretorio(p)&&(!e||e->tipo==1)&&editor_pode_mover(0,p);
}
static bool redirecoes_ler(shell_palavras *p,redirecoes_pt *r){
    memset(r,0,sizeof *r);unsigned j=0;
    for(unsigned i=0;i<p->argc;i++){
        unsigned tipo=p->tipo[i];
        if(tipo==SHELL_PALAVRA){p->argv[j]=p->argv[i];p->tipo[j++]=SHELL_PALAVRA;continue;}
        r->tem=true;
        if(tipo==SHELL_RED_MERGE){if(r->mesclar||r->erro[0])return false;r->mesclar=true;continue;}
        char *dest=tipo==SHELL_RED_IN?r->entrada:tipo==SHELL_RED_OUT||tipo==SHELL_RED_APPEND?r->saida:r->erro;
        if(dest[0]||++i>=p->argc||p->tipo[i]!=SHELL_PALAVRA||!p->argv[i][0]||
           !caminho_resolver(pasta_atual,p->argv[i],dest))return false;
        if(tipo==SHELL_RED_APPEND)r->anexar_saida=true;
        if(tipo==SHELL_RED_ERR_APPEND)r->anexar_erro=true;
    }
    p->argc=j;
    return j&&!(r->mesclar&&r->erro[0])&&!(r->saida[0]&&r->erro[0]&&!strcmp(r->saida,r->erro));
}
static bool comando_fluxo(const shell_palavras *p,bool tem_entrada){
    const char *n=apelido_alvo(p->argv[0]);
    if(pt_nome(n,"VARIAVEIS",0))return p->argc==1;
    if(pt_nome(n,"LER",0))return tem_entrada;
    return pt_nome(n,"IMPRIMIR","LER-ARQUIVO")||pt_nome(n,"CONTAR","BUSCAR")||pt_nome(n,"ORDENAR",0)||
           pt_nome(n,"LISTAR","LISTAR-PASTA")||pt_nome(n,"MOSTRAR-DIR","PRINTAR-DIR")||
           (!tem_entrada&&(pt_nome(n,"ARVORE","ESPACO")||pt_nome(n,"BUSCAR-ARQUIVO","DATA")));
}
static bool carregar_fluxo(const char *p){
    const entrada_arquivo *e=arquivos_obter(p);
    if(!e||e->tipo!=1||e->tamanho>FLUXO_MAX||!texto_valido(e->dados,e->tamanho)){
        brsh_linha("Entrada deve ser arquivo de texto de até 4096 bytes.");return false;
    }
    fluxo_entrada.n=e->tamanho;fluxo_entrada.excedeu=false;
    memcpy(fluxo_entrada.texto,e->dados,e->tamanho);fluxo_entrada.texto[e->tamanho]=0;
    fluxo_in=fluxo_entrada.texto;return true;
}
static bool gravar_fluxo(const char *p,const fluxo_texto *f,bool anexar){
    static char dados[ARQ_BYTES];
    if(!destino_fluxo(p)){brsh_linha("Destino de redirecionamento protegido ou inválido.");return false;}
    const entrada_arquivo *e=arquivos_obter(p);
    unsigned anterior=anexar&&e?e->tamanho:0,limite=arquivos_limite_bytes();
    if(anterior>limite||f->n>limite-anterior){brsh_linha("Redirecionamento excede o limite do volume; arquivo preservado.");return false;}
    if(anterior)memcpy(dados,e->dados,anterior);
    memcpy(dados+anterior,f->texto,f->n);
    if(!arquivos_gravar(p,dados,anterior+f->n)){brsh_linha(arquivos_erro());return false;}
    editor_atualizar_mudanca(0,p);
    return true;
}
/* Expande somente o último componente, para nomes BRFS determinísticos.
 * Não há expansão recursiva de diretórios ou de destinos de redirecionamento. */
static bool glob_adicionar(shell_palavras *p,const char *prefixo,unsigned prefixo_n,const char *nome,unsigned tipo){
    unsigned n=(unsigned)comprimento(nome);
    if(p->argc>=SHELL_PALAVRAS_MAX||prefixo_n+n+1>sizeof p->texto-p->usado)return false;
    p->argv[p->argc]=p->texto+p->usado;p->tipo[p->argc++]=tipo;
    memcpy(p->texto+p->usado,prefixo,prefixo_n);p->usado+=prefixo_n;
    memcpy(p->texto+p->usado,nome,n+1);p->usado+=n+1;return true;
}
static bool glob_expandir(shell_palavras *p){
    if(!p->argc||p->tipo[0]!=SHELL_PALAVRA)return true;
    const char *cmd=apelido_alvo(p->argv[0]);
    /* Comandos legados recebem a linha original (inclui argumentos de
     * executáveis e URLs). Não interpretar '?' de uma URL como curinga. */
    const char *suportados[]={"IMPRIMIR","LER-ARQUIVO","LISTAR","LISTAR-PASTA","IR-PARA","ENTRAR",
        "CRIAR-PASTA","CRIAR-ARQUIVO","REMOVER-PASTA","REMOVER-ARQUIVO","COPIAR-PASTA","COPIAR-ARQUIVO",
        "MOVER-PASTA","MOVER-ARQUIVO","RENOMEAR-PASTA","RENOMEAR-ARQUIVO","SOBRESCREVER-ARQUIVO",
        "ADICIONAR-NO-ARQUIVO","COPIAR-PARA","MOVER-PARA","RODAR-SCRIPT","FONTE","SCRIPT"};
    bool aceito=false;
    for(unsigned i=0;i<sizeof suportados/sizeof *suportados;i++)if(iguais_sem_caixa(cmd,suportados[i])){aceito=true;break;}
    if(!aceito)return true;
    bool tem=false;for(unsigned i=0;i<p->usado;i++)if(p->meta[i]){tem=true;break;}
    if(!tem)return true;
    shell_palavras novo;memset(&novo,0,sizeof novo);bool destino=false;
    for(unsigned i=0;i<p->argc;i++){
        const char *s=p->argv[i];unsigned tipo=p->tipo[i];const uint8_t *m=p->meta+(s-p->texto);
        unsigned n=(unsigned)comprimento(s),prefixo=0;bool curinga=false;
        for(unsigned j=0;j<n;j++){if(m[j])curinga=true;if(s[j]=='/')prefixo=j+1;}
        if(tipo!=SHELL_PALAVRA){destino=tipo!=SHELL_RED_MERGE;if(!glob_adicionar(&novo,"",0,s,tipo))return false;continue;}
        if(!curinga||!i){
            if(!glob_adicionar(&novo,"",0,s,tipo))return false;
            destino=false;continue;
        }
        if(destino){brsh_linha("Curingas não são aceitos em redirecionamentos.");return false;}
        for(unsigned j=0;j<prefixo;j++)if(m[j]){brsh_linha("Curingas somente no último componente do caminho.");return false;}
        char pasta[CAMINHO_MAX],base[CAMINHO_MAX];
        if(prefixo>=sizeof base)return false;
        if(prefixo){memcpy(base,s,prefixo);base[prefixo]=0;if(!caminho_resolver(pasta_atual,base,pasta))return false;}
        else copiar_texto(pasta,pasta_atual,sizeof pasta);
        const char *nomes[ARQ_MAX];unsigned total=0;
        for(unsigned j=0;j<ARQ_MAX;j++){
            const entrada_arquivo *e=arquivos_indice(j);if(!e||!e->tipo||!arquivos_filho(pasta,e->caminho))continue;
            const char *nome=e->caminho;for(const char *k=nome;*k;k++)if(*k=='/')nome=k+1;
            if(*nome=='.'&&s[prefixo]!='.')continue;
            if(!shell_glob_combina(s+prefixo,m+prefixo,nome))continue;
            unsigned pos=total;while(pos&&strcmp(nomes[pos-1],nome)>0){nomes[pos]=nomes[pos-1];pos--;}
            nomes[pos]=nome;total++;
        }
        if(!total){brsh_linha("Curinga sem correspondência.");return false;}
        for(unsigned j=0;j<total;j++)if(!glob_adicionar(&novo,s,prefixo,nomes[j],SHELL_PALAVRA)){brsh_linha("Expansão de curingas excede 20 argumentos ou 512 bytes.");return false;}
        novo.expandiu_glob=true;destino=false;
    }
    unsigned offsets[SHELL_PALAVRAS_MAX];
    for(unsigned i=0;i<novo.argc;i++)offsets[i]=(unsigned)(novo.argv[i]-novo.texto);
    *p=novo;for(unsigned i=0;i<p->argc;i++)p->argv[i]=p->texto+offsets[i];return true;
}
static bool analisar_segmento(const char *comando,shell_segmento seg,char *raw,shell_palavras *p,redirecoes_pt *r){
    unsigned tam=seg.fim-seg.inicio;
    memcpy(raw,comando+seg.inicio,tam);raw[tam]=0;
    return shell_lexer(raw,p,var_obter,0)&&glob_expandir(p)&&redirecoes_ler(p,r);
}
static unsigned executar_fluxo(const char *comando,const shell_sequencia *seq,unsigned ini,unsigned fim){
    char raw[TAM_LINHA];shell_palavras p;redirecoes_pt r;
    // Validar a sintaxe, comandos e destinos de toda a pipeline antes de alterar o BRFS.
    for(unsigned i=ini;i<=fim;i++){
        if(!analisar_segmento(comando,seq->itens[i],raw,&p,&r))return (unsigned)pt_erro("Redirecionamento inválido.",2);
        if(!comando_fluxo(&p,i>ini||r.entrada[0]))return (unsigned)pt_erro("Pipe/redirecionamento disponível apenas para comandos de texto síncronos.",2);
        if((r.saida[0]&&!destino_fluxo(r.saida))||(r.erro[0]&&!destino_fluxo(r.erro)))return (unsigned)pt_erro("Destino de redirecionamento protegido ou inválido.",1);
    }
    unsigned resultado=0;memset(&fluxo_anterior,0,sizeof fluxo_anterior);
    for(unsigned i=ini;i<=fim;i++){
        // Sem alteração de variáveis durante a pipeline; LER com variável é a
        // exceção deliberada, por isso os argumentos da etapa são revalidados.
        if(!analisar_segmento(comando,seq->itens[i],raw,&p,&r)||!comando_fluxo(&p,i>ini||r.entrada[0]))return (unsigned)pt_erro("Pipeline inválida.",2);
        fluxo_in=i>ini?fluxo_anterior.texto:0;
        if(r.entrada[0]&&!carregar_fluxo(r.entrada)){fluxo_in=0;return 1;}
        memset(&fluxo_saida,0,sizeof fluxo_saida);memset(&fluxo_erro,0,sizeof fluxo_erro);
        fluxo_mesclar=r.mesclar;fluxo_capturando=true;int n=executar_pt(&p);fluxo_capturando=false;fluxo_mesclar=false;fluxo_in=0;
        if(fluxo_saida.excedeu||fluxo_erro.excedeu){brsh_linha("Fluxo excedeu 4096 bytes; nenhuma saída parcial desta etapa gravada.");return 1;}
        resultado=n<0?127u:(unsigned)n;
        bool ok=true;
        // O destino normal é atualizado apenas quando o comando conclui com
        // sucesso. Erros explícitos ainda podem ser redirecionados em falha.
        if(r.saida[0]&&!resultado)ok=gravar_fluxo(r.saida,&fluxo_saida,r.anexar_saida);
        if(r.erro[0]){if(!gravar_fluxo(r.erro,&fluxo_erro,r.anexar_erro))ok=false;}
        else if(fluxo_erro.n)brsh_escrever(fluxo_erro.texto);
        if(!ok)return 1;
        if(i==fim){if(!r.saida[0])brsh_escrever(fluxo_saida.texto);}
        else if(r.saida[0])memset(&fluxo_anterior,0,sizeof fluxo_anterior);
        else fluxo_anterior=fluxo_saida;
    }
    return resultado;
}
static void executar_partes(char *comando,shell_sequencia seq,unsigned inicio){
    bool estava_script=script.ativo;
    for(unsigned i=inicio;i<seq.total;){
        shell_segmento seg=seq.itens[i];unsigned fim=i;
        while(fim+1<seq.total&&seq.itens[fim+1].condicao==SHELL_PIPE)fim++;
        if((seg.condicao==SHELL_SUCESSO&&status_shell)||(seg.condicao==SHELL_FALHA&&!status_shell)){i=fim+1;continue;}
        char raw[TAM_LINHA];shell_palavras palavras;redirecoes_pt r;
        if(!analisar_segmento(comando,seg,raw,&palavras,&r)){status_shell=2;brsh_linha("Erro de sintaxe ou expansão excede o limite.");break;}
        if(fim>i||r.tem)status_shell=executar_fluxo(comando,&seq,i,fim);
        else{
            int st=executar_pt(&palavras);
            if(st<0){if(palavras.expandiu_glob)st=pt_erro("Curingas disponíveis somente para comandos PT-BR.",2);else{status_legado=0;executar_legado(raw,&palavras);st=(int)status_legado;}}
            status_shell=(unsigned)st;
        }
        i=fim+1;
        if(script.encerrar||(!estava_script&&script.ativo)){if(i<seq.total)brsh_linha("Script programado; restante da sequência não executado.");break;}
        if(leitura_pendente||espera_pid){
            if(i<seq.total){continuacao.ativo=true;continuacao.proximo=i;continuacao.seq=seq;copiar_texto(continuacao.comando,comando,sizeof continuacao.comando);}
            break;
        }
    }
}
static void executar(char *comando){
    shell_sequencia seq;
    if(!shell_separar(comando,&seq)){status_shell=2;brsh_linha("Erro de sintaxe: aspas, operadores ou limite de comandos.");return;}
    executar_partes(comando,seq,0);
}
void brsh_atualizar(void){
    if(console_usuario_edicao())return;
    if(espera_pid){
        unsigned codigo=0;int s=trabalho_status(espera_tipo,espera_pid,&codigo);
        if(s>0)return;
        status_shell=s<0?1:codigo;trabalho_imprimir(espera_tipo,espera_pid,status_shell);espera_pid=0;
    }
    if(leitura_pendente)return;
    if(continuacao.ativo){
        char raw[TAM_LINHA];copiar_texto(raw,continuacao.comando,sizeof raw);
        shell_sequencia seq=continuacao.seq;unsigned i=continuacao.proximo;continuacao.ativo=false;
        executar_partes(raw,seq,i);return;
    }
    if(!script.ativo)return;
    if(script.encerrar){script_terminar(status_shell);return;}
    if(script.avaliando){
        if(status_shell)script.pc=script.instr[script.condicao].salto;
        script.avaliando=false;status_shell=0;
    }
    if(script.checar&&status_shell&&!script.continuar){script_terminar(status_shell);return;}
    script.checar=false;
    /* Uma instrução por rodada, inclusive saltos, e orçamento finito. */
    while(script.pc<script.total){
        unsigned i=script.pc++;script_instr ins=script.instr[i];script.linha=i+1;
        if(ins.tipo==SC_VAZIO)continue;
        if(++script.passos>SCRIPT_PASSOS_MAX){brsh_linha("BRSH: limite de 4096 passos do script.");script_terminar(2);return;}
        if(ins.tipo==SC_SENAO||ins.tipo==SC_FIM_ENQUANTO||ins.tipo==SC_CONTINUE){script.pc=ins.salto;return;}
        if(ins.tipo==SC_PARE){script.pc=script.instr[ins.salto].salto;return;}
        if(ins.tipo==SC_FIM_SE)return;
        char raw[TAM_LINHA];unsigned n=ins.fim-ins.ini;memcpy(raw,script.texto+ins.ini,n);raw[n]=0;
        if(ins.tipo==SC_SE||ins.tipo==SC_ENQUANTO){
            script.avaliando=true;script.condicao=i;executar(raw+ins.off);
        }else{executar(raw);script.checar=true;}
        return;
    }
    script_terminar(status_shell);
}
static void restaurar_historico(int pos){
    if(pos<0||pos>=(int)num_historico)return;
    copiar_texto(entrada,historico[pos],TAM_LINHA);tamanho=comprimento(entrada);cursor=tamanho;
}
bool brsh_console_disponivel(void){return !tamanho&&!leitura_pendente&&!fluxo_capturando&&!busca_historico;}
/* Tab simples: somente palavras sem aspas/escapes, no fim da linha.
 * Candidatos vêm do registro de comandos e do BRFS, nunca do host. */
#define COMPLETAR_MAX 160u
static char completar_lista[COMPLETAR_MAX][CAMINHO_MAX];
static unsigned completar_n;
static bool completar_prefixo(const char *a,const char *b,bool caixa){
    while(*b){char x=*a++,y=*b++;if(caixa){if(x>='A'&&x<='Z')x+=32;if(y>='A'&&y<='Z')y+=32;}if(x!=y)return false;}
    return true;
}
static void completar_adicionar(const char *nome,const char *filtro,bool caixa){
    if(completar_n>=COMPLETAR_MAX||!completar_prefixo(nome,filtro,caixa))return;
    for(unsigned i=0;i<completar_n;i++)if(!strcmp(completar_lista[i],nome))return;
    copiar_texto(completar_lista[completar_n++],nome,CAMINHO_MAX);
}
static const char *nome_final(const char *p){const char *n=p;for(;*p;p++)if(*p=='/')n=p+1;return n;}
static void completar_terminal(void){
    if(leitura_pendente||cursor!=tamanho)return;
    unsigned inicio=0,primeira=0;bool palavra=false;
    for(unsigned i=0;i<tamanho;i++){
        char c=entrada[i];if(c=='"'||c=='\''||c=='\\'||c=='$'||c==';'||c=='|'||c=='&'||c=='<'||c=='>'||c=='*'||c=='?')return;
        if(c==' '||c=='\t'){inicio=i+1;if(palavra)primeira=1;}
        else palavra=true;
    }
    const char *filtro=entrada+inicio;completar_n=0;bool caminho=primeira||tem_barra(filtro);
    if(!caminho){
        char nome[CAMINHO_MAX];
        for(unsigned i=0;i<sizeof nomes_internos/sizeof *nomes_internos;i++){
            copiar_texto(nome,nomes_internos[i],sizeof nome);
            for(char *p=nome;*p;p++)if(*p>='A'&&*p<='Z')*p+=32;
            completar_adicionar(nome,filtro,true);
        }
        for(unsigned i=0;i<sizeof apelidos_pt/sizeof *apelidos_pt;i++){
            copiar_texto(nome,apelidos_pt[i].nome,sizeof nome);
            for(char *p=nome;*p;p++)if(*p>='A'&&*p<='Z')*p+=32;
            completar_adicionar(nome,filtro,true);
        }
        for(unsigned i=0;i<APELIDOS_MAX;i++)if(apelidos_usuario[i].nome[0])completar_adicionar(apelidos_usuario[i].nome,filtro,true);
        const char *path=var_obter("PATH",0);char dir[CAMINHO_MAX];
        while(*path&&path_componente(&path,dir))for(unsigned i=0;i<ARQ_MAX;i++){
            const entrada_arquivo *e=arquivos_indice(i);
            if(e&&arquivos_filho(dir,e->caminho)&&executavel_brfs(e->caminho))completar_adicionar(nome_final(e->caminho),filtro,false);
        }
    }else{
        const char *base=nome_final(filtro);unsigned prefixo=(unsigned)(base-filtro);
        if(prefixo>=CAMINHO_MAX)return;
        char dir[CAMINHO_MAX],parte[CAMINHO_MAX];
        memcpy(parte,filtro,prefixo);parte[prefixo]=0;
        if(!caminho_resolver(pasta_atual,parte,dir))return;
        for(unsigned i=0;i<ARQ_MAX;i++){
            const entrada_arquivo *e=arquivos_indice(i);if(!e||!arquivos_filho(dir,e->caminho))continue;
            const char *nome=nome_final(e->caminho);unsigned n=(unsigned)comprimento(nome);
            if(prefixo+n+(e->tipo==2)>=CAMINHO_MAX)continue;
            char candidato[CAMINHO_MAX];memcpy(candidato,filtro,prefixo);memcpy(candidato+prefixo,nome,n+1);
            if(e->tipo==2){candidato[prefixo+n]='/';candidato[prefixo+n+1]=0;}
            completar_adicionar(candidato,filtro,false);
        }
    }
    if(!completar_n)return;
    unsigned comum=(unsigned)comprimento(completar_lista[0]),antigo=(unsigned)comprimento(filtro);
    for(unsigned i=1;i<completar_n;i++){
        unsigned j=0;while(j<comum&&completar_lista[0][j]==completar_lista[i][j])j++;comum=j;
    }
    if(completar_n==1||comum>antigo){
        bool espaco=completar_n==1&&comum&&completar_lista[0][comum-1]!='/';
        if(inicio+comum+(espaco?1u:0u)>=TAM_LINHA)return;
        memcpy(entrada+inicio,completar_lista[0],comum);tamanho=inicio+comum;
        if(espaco)entrada[tamanho++]=' ';
        entrada[tamanho]=0;cursor=tamanho;pos_historico=-1;
        serial_linha("BRSH: conclusão automática");return;
    }
    brsh_escrever("Opções: ");brsh_numero(completar_n);brsh_linha("");
    unsigned limite=completar_n<12?completar_n:12;
    for(unsigned i=0;i<limite;i++)brsh_linha(completar_lista[i]);
    if(completar_n>limite)brsh_linha("Digite mais letras para restringir.");
}
/* Pesquisa reversa de histórico sem executar a seleção automaticamente. */
static void hist_buscar(int inicio,int direcao){
    hist_encontrado=-1;
    for(int i=inicio;i>=0&&i<(int)num_historico;i+=direcao){
        if(contem_linha(historico[i],(unsigned)comprimento(historico[i]),hist_consulta,true)){hist_encontrado=i;return;}
    }
}
static void hist_tecla(uint16_t tecla){
    if(tecla==TECLA_ESC||tecla==TECLA_CTRL_C){busca_historico=false;area_sujar();return;}
    if(tecla==10){
        if(hist_encontrado>=0){restaurar_historico(hist_encontrado);pos_historico=hist_encontrado;serial_linha("BRSH: histórico recuperado para edição");}
        busca_historico=false;area_sujar();return;
    }
    if(tecla==TECLA_CTRL_R)hist_buscar(hist_encontrado>=0?hist_encontrado-1:(int)num_historico-1,-1);
    else if(tecla==TECLA_CTRL_S)hist_buscar(hist_encontrado>=0?hist_encontrado+1:0,1);
    else if(tecla==8&&hist_tam){hist_consulta[--hist_tam]=0;hist_buscar((int)num_historico-1,-1);}
    else if(tecla>=32&&tecla<256&&hist_tam+1<sizeof hist_consulta){hist_consulta[hist_tam++]=(char)tecla;hist_consulta[hist_tam]=0;hist_buscar((int)num_historico-1,-1);}
    area_sujar();
}
void brsh_rolar(int passos){
    unsigned linhas_atras=pagina_saida>1?pagina_saida-1:1;
    unsigned max=linha>linhas_atras-1?linha-(linhas_atras-1):0;
    int n=(int)rolagem_saida-passos*3;
    rolagem_saida=n<0?0:(unsigned)n>max?max:(unsigned)n;
    serial_linha(rolagem_saida?"BRSH: saída antiga":"BRSH: saída ao vivo");area_sujar();
}
void brsh_tecla(uint16_t tecla){
    if(tecla==TECLA_CTRL_PGUP||tecla==TECLA_CTRL_PGDN){
        unsigned linhas_atras=pagina_saida>1?pagina_saida-1:1;
        unsigned max=linha>linhas_atras-1?linha-(linhas_atras-1):0;
        if(tecla==TECLA_CTRL_PGUP){rolagem_saida+=linhas_atras;if(rolagem_saida>max)rolagem_saida=max;}
        else rolagem_saida=rolagem_saida>linhas_atras?rolagem_saida-linhas_atras:0;
        serial_linha(rolagem_saida?"BRSH: saída antiga":"BRSH: saída ao vivo");area_sujar();return;
    }
    if(tecla==10)rolagem_saida=0;
    if(console_usuario_tecla(tecla))return;
    if(script.ativo&&(tecla==TECLA_ESC||tecla==TECLA_CTRL_C)){
        tamanho=cursor=0;entrada[0]=0;brsh_linha("^C");script_terminar(130);return;
    }
    if(espera_pid){
        if(tecla==TECLA_ESC||tecla==TECLA_CTRL_C){espera_pid=0;continuacao.ativo=false;status_shell=130;brsh_linha("BRSH: espera cancelada; processo não encerrado.");area_sujar();}
        return;
    }
    if(script.ativo&&!leitura_pendente)return;
    if(busca_historico){hist_tecla(tecla);return;}
    if(tecla==TECLA_CTRL_SHIFT_C){
        if(tamanho&&clipboard_gravar(entrada,(unsigned)tamanho))brsh_linha("BRSH: linha copiada para a sessão.");
        else brsh_linha("BRSH: linha vazia ou inválida.");
        area_sujar();return;
    }
    if(tecla==TECLA_CTRL_V||tecla==TECLA_CTRL_SHIFT_V){
        unsigned n;const char *s=clipboard_ler(&n);
        if(!n||n>=TAM_LINHA-tamanho){brsh_linha("BRSH: área de transferência vazia ou linha longa demais.");return;}
        for(unsigned i=0;i<n;i++)if((uint8_t)s[i]<32||(uint8_t)s[i]==127){brsh_linha("BRSH: colagem multilinha ou com controles recusada.");return;}
        memmove(entrada+cursor+n,entrada+cursor,tamanho-cursor+1);memcpy(entrada+cursor,s,n);
        cursor+=n;tamanho+=n;pos_historico=-1;serial_linha("BRSH: texto colado para edição");area_sujar();return;
    }
    if(tecla==TECLA_CTRL_R&&!leitura_pendente){
        busca_historico=true;hist_tam=0;hist_consulta[0]=0;hist_buscar((int)num_historico-1,-1);area_sujar();return;
    }
    if(tecla==10){
        entrada[tamanho]=0;
        if(leitura_pendente){
            if(leitura_nome[0]){status_shell=var_definir(leitura_nome,entrada,false)?0:2;if(status_shell)brsh_linha("Valor excede limite ou variável indisponível.");}
            else brsh_linha(entrada);
            leitura_pendente=false;tamanho=cursor=0;entrada[0]=0;area_sujar();return;
        }
        brsh_escrever("brsh> ");brsh_linha(entrada);
        char copia[TAM_LINHA];copiar_texto(copia,entrada,sizeof copia);
        if(*pular_espacos(copia))registrar(entrada);
        tamanho=cursor=0;entrada[0]=0;pos_historico=-1;
        executar(copia);area_sujar();return;
    }
    if(tecla==TECLA_CTRL_C||tecla==TECLA_CTRL_U){
        tamanho=cursor=0;entrada[0]=0;pos_historico=-1;
        if(tecla==TECLA_CTRL_C){leitura_pendente=false;continuacao.ativo=false;status_shell=130;brsh_linha("^C");}
    }
    else if(tecla==9)completar_terminal();
    else if(tecla==TECLA_HOME||tecla==TECLA_CTRL_A)cursor=0;
    else if(tecla==TECLA_END||tecla==TECLA_PGDN||tecla==TECLA_CTRL_E)cursor=tamanho;
    else if((tecla==TECLA_CIMA||tecla==TECLA_PGUP)&&num_historico&&!leitura_pendente){if(pos_historico<0)pos_historico=(int)num_historico-1;else if(pos_historico>0)pos_historico--;restaurar_historico(pos_historico);}
    else if(tecla==TECLA_BAIXO&&pos_historico>=0){if(pos_historico+1<(int)num_historico)restaurar_historico(++pos_historico);else{pos_historico=-1;tamanho=cursor=0;entrada[0]=0;}}
    else if(tecla==TECLA_ESQUERDA&&cursor)cursor--;
    else if(tecla==TECLA_DIREITA&&cursor<tamanho)cursor++;
    else if(tecla==8&&cursor){memmove(entrada+cursor-1,entrada+cursor,tamanho-cursor+1);cursor--;tamanho--;}
    else if(tecla==TECLA_DELETE&&cursor<tamanho){memmove(entrada+cursor,entrada+cursor+1,tamanho-cursor);tamanho--;}
    else if(tecla>=32&&tecla<256&&tamanho+1<TAM_LINHA){memmove(entrada+cursor+1,entrada+cursor,tamanho-cursor+1);entrada[cursor++]=(char)tecla;tamanho++;entrada[tamanho]=0;}
    area_sujar();
}
void brsh_desenhar(int x,int y,int l,int a,bool ativo){
    const uint32_t fundo=TEMA_FUNDO,texto=TEMA_TEXTO,verde=TEMA_ACENTO,suave=TEMA_SUAVE;
    retangulo(x,y,l,a,fundo);int col=l/LARGURA_FONTE-2,rows=a/ALTURA_FONTE-2;if(col<10||rows<2)return;
    if(busca_historico&&rows>2)rows--;
    int yy=y+8;
    if(rows>=4&&col>=28){
        /* Estado real do terminal, sem alterar prompt ou saída serial. */
        retangulo(x,yy-4,l,ALTURA_FONTE+6,TEMA_SUPERFICIE2);
        texto_grafico(x+8,yy,"BRSH",verde);
        texto_limitado(x+56,yy,pasta_atual,texto,col-22);
        char estado[24],num[12];
        if(espera_pid)copiar_texto(estado,"AGUARDANDO",sizeof estado);
        else if(script.ativo)copiar_texto(estado,"SCRIPT",sizeof estado);
        else if(leitura_pendente)copiar_texto(estado,"ENTRADA",sizeof estado);
        else{
            copiar_texto(estado,"status ",sizeof estado);numero_texto(status_shell,num);
            copiar_texto(estado+7,num,sizeof estado-7);
        }
        int ex=x+l-8-(int)comprimento(estado)*LARGURA_FONTE;
        texto_grafico(ex,yy,estado,(espera_pid||script.ativo||leitura_pendente||!status_shell)?verde:TEMA_ERRO);
        yy+=ALTURA_FONTE+4;rows--;
    }
    pagina_saida=(unsigned)rows;
    if(rolagem_saida&&rows>1){
        rows--;unsigned max=linha>(unsigned)rows-1?linha-((unsigned)rows-1):0;
        if(rolagem_saida>max)rolagem_saida=max;
        if(rolagem_saida){retangulo(x,yy-2,l,ALTURA_FONTE+2,TEMA_DESTAQUE);
            char info[64],n[12];numero_texto(rolagem_saida,n);copiar_texto(info,"Saída anterior: -",sizeof info);
            unsigned k=comprimento(info);copiar_texto(info+k,n,sizeof info-k);
            texto_limitado(x+8,yy,info,verde,col);yy+=ALTURA_FONTE;}
        else rows++;
    }
    unsigned ultima=linha-rolagem_saida;
    int inicio_l=(int)ultima-rows+1;if(inicio_l<0)inicio_l=0;
    for(unsigned r=(unsigned)inicio_l;r<=ultima;r++){
        const uint8_t *reg=saida[(primeira_saida+r)%LINHAS];
        for(int i=0;i<col&&i<(int)COLUNAS&&reg[i];i++)caractere_grafico(x+8+i*LARGURA_FONTE,yy,reg[i],texto);
        yy+=ALTURA_FONTE;
    }
    const char *app=console_usuario_edicao(),*edicao=app?app:busca_historico?hist_consulta:entrada;
    size_t tam=app?comprimento(app):busca_historico?hist_tam:tamanho,pos=app?tam:busca_historico?hist_tam:cursor;
    int base=y+a-ALTURA_FONTE-7;
    if(busca_historico&&!app){
        int candidato=base-ALTURA_FONTE-4;
        retangulo(x,candidato-2,l,ALTURA_FONTE+2,TEMA_DESTAQUE);
        texto_grafico(x+8,candidato,"Hist: ",verde);
        texto_limitado(x+56,candidato,hist_encontrado>=0?historico[hist_encontrado]:"Nenhum resultado",texto,col-6);
    }
    retangulo(x,base-4,l,ALTURA_FONTE+8,TEMA_SUPERFICIE);texto_grafico(x+8,base,app?" APP> ":busca_historico?"busca>":leitura_pendente?"ler > ":espera_pid?"espera":script.ativo?"script":"brsh> ",verde);
    int max=col-6;size_t off=pos>(size_t)(max-1)?pos-(size_t)(max-1):0;
    for(int i=0;i<max&&off+(size_t)i<tam;i++)caractere_grafico(x+8+(i+6)*LARGURA_FONTE,base,(uint8_t)edicao[off+i],texto);
    if(ativo&&(relogio_pulsos()/50)%2==0)retangulo(x+8+(6+(int)(pos-off))*LARGURA_FONTE,base+15,LARGURA_FONTE,2,verde);
    (void)suave;
}
