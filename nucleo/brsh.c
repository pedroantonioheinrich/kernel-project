#include "brsh.h"
#include "identidade.h"
#include "video.h"
#include "tema.h"
#include "entrada.h"
#include "arquitetura.h"
#include "memoria.h"
#include "tarefas.h"
#include "area_trabalho.h"
#include "aplicativos.h"
#include "arquivos.h"
#include "programas.h"
#include "manual.h"
#include "nativos.h"
#include "brx.h"
#include "executavel.h"
#include "rede.h"
#include "driver.h"
#include "midia_fat.h"
#include "fpu.h"
#include "shell_pt.h"
extern int lp_programa(void);
#define COLUNAS 88
#define LINHAS 56
#define TAM_LINHA 160
#define MAX_HISTORICO 500
static uint8_t saida[LINHAS][COLUNAS];
static unsigned linha,coluna,largura_saida=COLUNAS;
static char entrada[TAM_LINHA];
static size_t tamanho,cursor;
static char historico[MAX_HISTORICO][TAM_LINHA];
static unsigned num_historico;
static int pos_historico=-1;
static char pasta_atual[CAMINHO_MAX]="/",pasta_anterior[CAMINHO_MAX]="/";
static unsigned status_shell,status_legado;
#define VAR_MAX 24u
#define VAR_NOME 32u
#define VAR_VALOR 96u
typedef struct {char nome[VAR_NOME],valor[VAR_VALOR];bool exportada;} variavel_shell;
static variavel_shell variaveis[VAR_MAX];
static bool leitura_pendente;
static char leitura_nome[VAR_NOME],status_texto[12];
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
    coluna=0;if(++linha>=LINHAS){memmove(saida[0],saida[1],(LINHAS-1)*COLUNAS);memset(saida[LINHAS-1],0,COLUNAS);linha=LINHAS-1;}
}
static void saida_caractere(uint8_t c){
    if(c=='\n'){nova_linha();return;}if(c=='\r'){coluna=0;return;}if(c=='\t')c=' ';
    if(coluna>=largura_saida)nova_linha();
    saida[linha][coluna++]=c;
}
void brsh_escrever(const char *s){if(fluxo_capturando){fluxo_adicionar(&fluxo_saida,s);return;}serial_texto(s);while(*s)saida_caractere(ler_grafema(&s));area_sujar();}
void brsh_linha(const char *s){brsh_escrever(s);brsh_escrever("\n");}
static void brsh_erro(const char *s){
    if(fluxo_capturando)fluxo_adicionar(fluxo_mesclar?&fluxo_saida:&fluxo_erro,s);
    else brsh_escrever(s);
}
void brsh_numero(uint32_t n){char b[12];numero_texto(n,b);brsh_escrever(b);}
void brsh_limpar(void){memset(saida,0,sizeof saida);linha=coluna=0;area_sujar();}
void brsh_iniciar(void){
    int colunas=(video_largura()-42)/LARGURA_FONTE;if(colunas>30&&colunas<COLUNAS)largura_saida=(unsigned)colunas;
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
    brsh_linha("EXEMPLO <funcoes|vetores|textos|fluxo|cadeias>  Abre exemplo");
    brsh_linha("NATIVO <nome> / PROCESSOS / ENCERRAR <pid>");
    brsh_linha("REDE / DHCP / PING    Rede virtual e endereço DHCP");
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
        brsh_numero(p->pid);brsh_escrever(" | ");brsh_escrever(estados[p->estado]);brsh_escrever(" | ");brsh_linha(p->nome);}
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
    int i=var_buscar(n);return i>=0?variaveis[i].valor:"";
}
static bool var_definir(const char *n,const char *v,bool exportar){
    if(!var_nome_valido(n)||var_reservada(n)||comprimento(v)>=VAR_VALOR)return false;
    int i=var_buscar(n);
    if(i<0){for(unsigned k=0;k<VAR_MAX;k++)if(!variaveis[k].nome[0]){i=(int)k;break;}}
    if(i<0)return false;
    copiar_texto(variaveis[i].nome,n,VAR_NOME);copiar_texto(variaveis[i].valor,v,VAR_VALOR);
    if(exportar)variaveis[i].exportada=true;
    return true;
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
    bool nova=true,esc=false,erro_saida=false;const char *sep=" ";unsigned i=1;
    while(i<n){
        const char *o=v[i];
        if(!strcmp(o,"--")){i++;break;}
        if(iguais_sem_caixa(o,"-N")||iguais_sem_caixa(o,"--SEM-NOVA-LINHA"))nova=false;
        else if(iguais_sem_caixa(o,"-E")||iguais_sem_caixa(o,"--SEQUENCIAS"))esc=true;
        else if(iguais_sem_caixa(o,"--SEPARADOR")){if(++i==n)return pt_erro("Uso: IMPRIMIR --SEPARADOR texto argumentos",2);sep=v[i];}
        else if(iguais_sem_caixa(o,"--AJUDA"))return pt_erro("IMPRIMIR [-N] [-E] [--SEPARADOR texto] [--] [texto ...]",0);
        else if(iguais_sem_caixa(o,"--ERRO"))erro_saida=true;
        else if(iguais_sem_caixa(o,"--FORMATO"))return pt_erro("Formatação avançada ainda não disponível.",2);
        else break;
        i++;
    }
    char buf[512];unsigned pos=0;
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
    if(exportar)brsh_linha("Variáveis marcadas; herança em processos ainda não disponível.");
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
static void executar_legado(char *comando){
    char *nome=pular_espacos(comando);if(!*nome)return;
    char *arg=nome;while(*arg&&*arg!=' '&&*arg!='\t')arg++;
    if(*arg)*arg++=0;
    arg=pular_espacos(arg);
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
        if(iguais_sem_caixa(arg,"ABNT2"))teclado_layout(true);else if(iguais_sem_caixa(arg,"US"))teclado_layout(false);else if(*arg){brsh_linha("Uso: TECLADO US ou TECLADO ABNT2");return;}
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
        if(resolver(arg,p)){
            if(app_extensao(p))nativo_iniciar_arquivo_args(p,args);
            else if(*args)brsh_linha("Argumentos disponíveis apenas para aplicativos BRX/ELF32/PE32.");
            else{const entrada_arquivo *e=arquivos_obter(p);if(e&&e->tipo==1)programa_iniciar(p,e->dados);else brsh_linha("Arquivo não encontrado.");}
        }
    }
    else if(iguais_sem_caixa(nome,"INSTALAR")){if(!*arg)brsh_linha("Uso: INSTALAR <nome> do catálogo NATIVO");else nativo_instalar(arg);}
    else if(iguais_sem_caixa(nome,"IMPORTAR")){if(!brx_importar())brsh_linha(brx_erro());}
    else if(iguais_sem_caixa(nome,"APLICATIVOS")){if(arquivos_diretorio(BRX_PASTA))listar(BRX_PASTA);else brsh_linha("Nenhum aplicativo instalado. Use INSTALAR ou IMPORTAR.");}
    else if(iguais_sem_caixa(nome,"EXEMPLO")){
        const char *caminho,*fonte=programa_exemplo(arg,&caminho);
        if(!fonte){brsh_linha("Exemplos: funcoes, vetores, textos, fluxo, cadeias.");return;}
        if(!arquivos_obter(caminho)){if(!arquivos_gravar(caminho,fonte,comprimento(fonte))){brsh_linha(arquivos_erro());return;}brsh_escrever("Exemplo criado: ");brsh_linha(caminho);}
        else brsh_linha("Exemplo já existe; abrindo a versão guardada.");
        if(editor_caminho(caminho))area_abrir(APP_EDITOR);else brsh_linha("Salve uma aba ou verifique o arquivo antes de abrir o exemplo.");
    }
    else if(iguais_sem_caixa(nome,"PROGRAMAS"))listar_programas();
    else if(iguais_sem_caixa(nome,"PROCESSOS"))listar_nativos();
    else if(iguais_sem_caixa(nome,"IPC"))nativos_ipc_status();
    else if(iguais_sem_caixa(nome,"FPU"))brsh_linha(!fpu_recursos()?"FPU: indisponível.":(fpu_recursos()&FPU_SSE2)?"FPU: x87, SSE, SSE2 | contexto privado por processo.":"FPU: x87, SSE | contexto privado por processo.");
    else if(iguais_sem_caixa(nome,"JOGAR")){if(arquivos_obter("/apps/cobra.brx"))nativo_iniciar_arquivo("/apps/cobra.brx");else nativo_iniciar("cobra");}
    else if(iguais_sem_caixa(nome,"GRAFICOS"))area_abrir(APP_GRAFICO);
    else if(iguais_sem_caixa(nome,"PCI"))pci_listar();
    else if(iguais_sem_caixa(nome,"DRIVERS"))drivers_listar();
    else if(iguais_sem_caixa(nome,"DRIVER"))driver_diagnosticar(arg);
    else if(iguais_sem_caixa(nome,"PAGINAS")){brsh_escrever("Quadros livres: ");brsh_numero(paginacao_quadros_livres());brsh_escrever(" / ");brsh_numero(paginacao_quadros_total());brsh_linha(" (4 KiB por quadro)");}
    else if(iguais_sem_caixa(nome,"PROTECAO")){brsh_linha("Paginação x86 e modo usuário ativos.");brsh_linha("Núcleo supervisor; código RO, dados e pilha privados; página de guarda.");}
    else if(iguais_sem_caixa(nome,"NATIVO")){
        if(iguais_sem_caixa(arg,"DUPLA")){nativo_iniciar("isolamento");nativo_iniciar("isolamento");}
        else if(iguais_sem_caixa(arg,"MEMDUPLA")){if(nativos_ativos()>NATIVOS_MAX-2)brsh_linha("RAM: libere dois slots.");else if(nativo_iniciar("memgrande"))nativo_iniciar("memgrande");}
        else if(iguais_sem_caixa(arg,"FPUDUPLA")){if(nativos_ativos()>NATIVOS_MAX-2)brsh_linha("FPU: libere dois slots.");else if(nativo_iniciar("fpu_contexto"))nativo_iniciar("fpu_contexto");}
        else if(iguais_sem_caixa(arg,"IPCDUPLA")){if(nativos_ativos()>NATIVOS_MAX-2)brsh_linha("IPC: libere dois slots para a demonstração.");else if(nativo_iniciar("ipcreceptor"))nativo_iniciar("ipcemissor");}
        else if(!*arg||!nativo_iniciar(arg))brsh_linha("NATIVO: ola, calculo, cobra, isolamento, dupla, falha, privilegio, ponteiro, guarda, codigo, teste_grafico");
    }
    else if(iguais_sem_caixa(nome,"ENCERRAR")){uint32_t pid;if(pid_ler(arg,&pid)&&nativo_encerrar(pid))brsh_linha("Processo encerrado.");else brsh_linha("Processo ativo não encontrado.");}
    else if(iguais_sem_caixa(nome,"PARAR")){uint32_t pid;if(pid_ler(arg,&pid)&&programa_parar(pid))brsh_linha("Programa parado.");else brsh_linha("Programa ativo não encontrado.");}
    else if(iguais_sem_caixa(nome,"CALCULADORA"))area_abrir(APP_CALCULADORA);
    else if(iguais_sem_caixa(nome,"MONITOR"))area_abrir(APP_MONITOR);
    else if(iguais_sem_caixa(nome,"ARQUIVOS"))area_abrir(APP_ARQUIVOS);
    else if(iguais_sem_caixa(nome,"NAVEGADOR"))area_abrir(APP_NAVEGADOR);
    else if(iguais_sem_caixa(nome,"P")){brsh_linha("Executando exemplo pré-compilado da LinguagemP...");int r=lp_programa();brsh_escrever("\nP: retorno=");brsh_numero((uint32_t)r);brsh_linha("");}
    else {brsh_escrever("Comando desconhecido: ");brsh_linha(nome);status_legado=127;}
}
typedef struct {const char *nome,*uso;} ajuda_pt;
static const ajuda_pt lista_pt[]={
    {"IR-PARA","IR-PARA [pasta|-] - muda pasta, HOME ou OLDPWD"},{"VOLTAR-DIR","VOLTAR-DIR - sobe um nível"},
    {"SALTAR-PARA","SALTAR-PARA <pasta>"},{"CRIAR-PASTA","CRIAR-PASTA <nome>"},{"REMOVER-PASTA","REMOVER-PASTA <pasta vazia>"},
    {"LISTAR-PASTA","LISTAR-PASTA [pasta]"},{"COPIAR-PASTA","COPIAR-PASTA <origem> <destino>"},
    {"MOVER-PASTA","MOVER-PASTA <origem> <destino>"},{"RENOMEAR-PASTA","RENOMEAR-PASTA <origem> <destino>"},
    {"CRIAR-ARQUIVO","CRIAR-ARQUIVO <arquivo>"},{"REMOVER-ARQUIVO","REMOVER-ARQUIVO <arquivo>"},
    {"COPIAR-ARQUIVO","COPIAR-ARQUIVO <origem> <destino>"},{"MOVER-ARQUIVO","MOVER-ARQUIVO <origem> <destino>"},
    {"RENOMEAR-ARQUIVO","RENOMEAR-ARQUIVO <origem> <destino>"},{"LER-ARQUIVO","LER-ARQUIVO <arquivo>"},
    {"SOBRESCREVER-ARQUIVO","SOBRESCREVER-ARQUIVO <origem> <destino>"},{"ADICIONAR-NO-ARQUIVO","ADICIONAR-NO-ARQUIVO <origem> <destino>"},
    {"MOSTRAR-DIR","MOSTRAR-DIR / PRINTAR-DIR - mostra PWD"},
    {"VARIAVEIS","VARIAVEIS [NOME=valor ...]"},{"EXPORTAR","EXPORTAR NOME[=valor] - marca variável"},
    {"REMOVER-VARIAVEL","REMOVER-VARIAVEL NOME ..."},{"LER","LER [NOME] - lê a próxima linha"},
    {"IMPRIMIR","IMPRIMIR [-N] [-E] [--ERRO] [--SEPARADOR TEXTO] [--] texto"},
    {"CONTAR","CONTAR [LINHAS|BYTES] - lê fluxo de texto"},
    {"BUSCAR","BUSCAR <texto> - filtra linhas do fluxo"},
    {"ORDENAR","ORDENAR - ordena linhas do fluxo"},
    {"HISTORICO","HISTORICO - últimos 500 comandos"},{"SAIR","SAIR [0..255] - oculta terminal"}
};
static bool pt_nome(const char *n,const char *a,const char *b){return iguais_sem_caixa(n,a)||(b&&iguais_sem_caixa(n,b));}
static bool texto_valido(const char *s,unsigned n){
    for(unsigned i=0;i<n;i++){uint8_t c=(uint8_t)s[i];if(c<32&&c!='\n'&&c!='\r'&&c!='\t')return false;}
    return true;
}
static bool contem_linha(const char *p,unsigned n,const char *busca){
    unsigned m=(unsigned)comprimento(busca);
    if(m>n)return false;
    for(unsigned i=0;i+m<=n;i++){
        unsigned j=0;while(j<m&&p[i+j]==busca[j])j++;
        if(j==m)return true;
    }return false;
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
        if(n!=2)return pt_erro("Uso: BUSCAR <texto>",2);
        unsigned achou=0;
        for(unsigned i=0;i<tam;){
            unsigned fim=i;while(fim<tam&&s[fim]!='\n')fim++;
            if(contem_linha(s+i,fim-i,v[1])){exibir_linha_fluxo(s+i,fim-i);achou++;}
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
static int executar_pt(shell_palavras *p){
    unsigned n=p->argc;char **v=p->argv;if(!n)return 0;
    const char *cmd=v[0];
    if(pt_nome(cmd,"AJUDA",0)&&n==2){
        for(unsigned i=0;i<sizeof lista_pt/sizeof *lista_pt;i++)if(iguais_sem_caixa(v[1],lista_pt[i].nome)){brsh_linha(lista_pt[i].uso);return 0;}
        return pt_erro("Use AJUDA para o catálogo ou MANUAL para detalhes dos comandos do Furya.",0);
    }
    if(pt_nome(cmd,"AJUDA",0)&&n==1){
        ajuda();brsh_linha("BRSH PT-BR | comandos adicionais:");
        for(unsigned i=0;i<sizeof lista_pt/sizeof *lista_pt;i++)brsh_linha(lista_pt[i].uso);
        brsh_linha("Gramática: aspas, variáveis, ; && || | < > >> 2> 2>> 2>&1 (texto síncrono).");return 0;
    }
    if(pt_nome(cmd,"IMPRIMIR",0))return pt_imprimir(v,n);
    if(pt_nome(cmd,"CONTAR","BUSCAR")||pt_nome(cmd,"ORDENAR",0))return pt_filtro(cmd,v,n);
    if(pt_nome(cmd,"IMPRIMA",0))return pt_erro("Use IMPRIMIR --AJUDA.",2);
    if(pt_nome(cmd,"IR-PARA","ENTRAR"))return n<=2?pt_ir(n==2?v[1]:"/"):pt_erro("Uso: IR-PARA [pasta|-]",2);
    if(pt_nome(cmd,"VOLTAR-DIR",0))return n==1?pt_ir(".."):pt_erro("Uso: VOLTAR-DIR",2);
    if(pt_nome(cmd,"SALTAR-PARA",0))return n==2?pt_ir(v[1]):pt_erro("Uso: SALTAR-PARA <pasta>",2);
    if(pt_nome(cmd,"MOSTRAR-DIR","PRINTAR-DIR"))return n==1?pt_erro(pasta_atual,0):pt_erro("Uso: MOSTRAR-DIR",2);
    if(pt_nome(cmd,"LISTAR-PASTA","LISTAR")){
        if(n>2)return pt_erro("Uso: LISTAR-PASTA [pasta]",2);
        char caminho[CAMINHO_MAX];if(n==2){if(!resolver(v[1],caminho))return 2;}else copiar_texto(caminho,pasta_atual,sizeof caminho);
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
    if(pt_nome(cmd,"COPIAR-PASTA","COPIAR-ARQUIVO")||pt_nome(cmd,"MOVER-PASTA","MOVER-ARQUIVO")||
       pt_nome(cmd,"RENOMEAR-PASTA","RENOMEAR-ARQUIVO")||pt_nome(cmd,"SOBRESCREVER-ARQUIVO","ADICIONAR-NO-ARQUIVO"))return pt_transferir(cmd,v,n);
    if(pt_nome(cmd,"LER-ARQUIVO",0)){
        if(n==1&&fluxo_in){brsh_escrever(fluxo_in);return 0;}
        if(n!=2)return pt_erro("Uso: LER-ARQUIVO <arquivo>",2);
        char caminho[CAMINHO_MAX];if(!resolver(v[1],caminho))return 2;
        const entrada_arquivo *e=arquivos_obter(caminho);if(!e||e->tipo!=1)return pt_erro("Arquivo não encontrado.",1);
        if(!texto_valido(e->dados,e->tamanho))return pt_erro("Arquivo binário: use o visualizador ou a API de arquivos.",1);
        if(fluxo_capturando)brsh_escrever(e->dados);else brsh_linha(e->dados);return 0;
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
    const char *n=p->argv[0];
    if(pt_nome(n,"VARIAVEIS",0))return p->argc==1;
    if(pt_nome(n,"LER",0))return tem_entrada;
    return pt_nome(n,"IMPRIMIR","LER-ARQUIVO")||pt_nome(n,"CONTAR","BUSCAR")||pt_nome(n,"ORDENAR",0)||
           pt_nome(n,"LISTAR","LISTAR-PASTA")||pt_nome(n,"MOSTRAR-DIR","PRINTAR-DIR");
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
static bool analisar_segmento(const char *comando,shell_segmento seg,char *raw,shell_palavras *p,redirecoes_pt *r){
    unsigned tam=seg.fim-seg.inicio;
    memcpy(raw,comando+seg.inicio,tam);raw[tam]=0;
    return shell_lexer(raw,p,var_obter,0)&&redirecoes_ler(p,r);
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
static void executar(char *comando){
    shell_sequencia seq;
    if(!shell_separar(comando,&seq)){status_shell=2;brsh_linha("Erro de sintaxe: aspas, operadores ou limite de comandos.");return;}
    for(unsigned i=0;i<seq.total;){
        shell_segmento seg=seq.itens[i];unsigned fim=i;
        while(fim+1<seq.total&&seq.itens[fim+1].condicao==SHELL_PIPE)fim++;
        if((seg.condicao==SHELL_SUCESSO&&status_shell)||(seg.condicao==SHELL_FALHA&&!status_shell)){i=fim+1;continue;}
        char raw[TAM_LINHA];shell_palavras palavras;redirecoes_pt r;
        if(!analisar_segmento(comando,seg,raw,&palavras,&r)){status_shell=2;brsh_linha("Erro de sintaxe ou expansão excede o limite.");break;}
        if(fim>i||r.tem)status_shell=executar_fluxo(comando,&seq,i,fim);
        else{
            int st=executar_pt(&palavras);
            if(st<0){status_legado=0;executar_legado(raw);st=(int)status_legado;}
            status_shell=(unsigned)st;
        }
        i=fim+1;
        if(leitura_pendente&&i<seq.total){brsh_linha("LER suspende a sequência; digite a resposta.");break;}
    }
}
static void restaurar_historico(int pos){
    if(pos<0||pos>=(int)num_historico)return;
    copiar_texto(entrada,historico[pos],TAM_LINHA);tamanho=comprimento(entrada);cursor=tamanho;
}
bool brsh_console_disponivel(void){return !tamanho&&!leitura_pendente&&!fluxo_capturando;}
void brsh_tecla(uint16_t tecla){
    if(nativo_console_tecla(tecla))return;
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
        if(tecla==TECLA_CTRL_C){leitura_pendente=false;status_shell=130;brsh_linha("^C");}
    }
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
    int inicio_l=(int)linha-rows+1;if(inicio_l<0)inicio_l=0;
    int yy=y+8;for(unsigned r=(unsigned)inicio_l;r<=linha;r++){for(int i=0;i<col&&i<(int)COLUNAS&&saida[r][i];i++)caractere_grafico(x+8+i*LARGURA_FONTE,yy,saida[r][i],texto);yy+=ALTURA_FONTE;}
    const char *app=nativo_console_edicao(),*edicao=app?app:entrada;
    size_t tam=app?comprimento(app):tamanho,pos=app?tam:cursor;
    int base=y+a-ALTURA_FONTE-7;retangulo(x,base-4,l,ALTURA_FONTE+8,TEMA_SUPERFICIE);texto_grafico(x+8,base,app?" APP> ":leitura_pendente?"ler > ":"brsh> ",verde);
    int max=col-6;size_t off=pos>(size_t)(max-1)?pos-(size_t)(max-1):0;
    for(int i=0;i<max&&off+(size_t)i<tam;i++)caractere_grafico(x+8+(i+6)*LARGURA_FONTE,base,(uint8_t)edicao[off+i],texto);
    if(ativo&&(relogio_pulsos()/50)%2==0)retangulo(x+8+(6+(int)(pos-off))*LARGURA_FONTE,base+15,LARGURA_FONTE,2,verde);
    (void)suave;
}
