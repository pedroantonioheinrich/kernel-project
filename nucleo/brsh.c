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
bool brsh_pasta_em_uso(const char *caminho){return arquivos_subarvore(caminho,pasta_atual);}
static void nova_linha(void){
    coluna=0;if(++linha>=LINHAS){memmove(saida[0],saida[1],(LINHAS-1)*COLUNAS);memset(saida[LINHAS-1],0,COLUNAS);linha=LINHAS-1;}
}
static void saida_caractere(uint8_t c){
    if(c=='\n'){nova_linha();return;}if(c=='\r'){coluna=0;return;}if(c=='\t')c=' ';
    if(coluna>=largura_saida)nova_linha();
    saida[linha][coluna++]=c;
}
void brsh_escrever(const char *s){serial_texto(s);while(*s)saida_caractere(ler_grafema(&s));area_sujar();}
void brsh_linha(const char *s){brsh_escrever(s);brsh_escrever("\n");}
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
    brsh_linha("EXEMPLO <funcoes|vetores|textos|fluxo>  Abre exemplo");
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
static int pt_erro(const char *s,int codigo){brsh_linha(s);return codigo;}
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
    bool nova=true,esc=false;const char *sep=" ";unsigned i=1;
    while(i<n){
        const char *o=v[i];
        if(!strcmp(o,"--")){i++;break;}
        if(iguais_sem_caixa(o,"-N")||iguais_sem_caixa(o,"--SEM-NOVA-LINHA"))nova=false;
        else if(iguais_sem_caixa(o,"-E")||iguais_sem_caixa(o,"--SEQUENCIAS"))esc=true;
        else if(iguais_sem_caixa(o,"--SEPARADOR")){if(++i==n)return pt_erro("Uso: IMPRIMIR --SEPARADOR texto argumentos",2);sep=v[i];}
        else if(iguais_sem_caixa(o,"--AJUDA"))return pt_erro("IMPRIMIR [-N] [-E] [--SEPARADOR texto] [--] [texto ...]",0);
        else if(iguais_sem_caixa(o,"--ERRO"))return pt_erro("Saída separada de erros ainda não disponível.",2);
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
    buf[pos]=0;if(nova)brsh_linha(buf);else brsh_escrever(buf);return 0;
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
        if(*arg){char p[CAMINHO_MAX];if(!resolver(arg,p))return;if(app_extensao(p)){brsh_linha(brx_extensao(p)?"BRX é executável; use EXECUTAR.":"Arquivo executável; use EXECUTAR.");return;}if(!editor_caminho(p)){brsh_linha("Arquivo inválido ou documento atual não guardado. Verifique a pasta.");return;}}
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
        if(!fonte){brsh_linha("Exemplos: funcoes, vetores, textos, fluxo.");return;}
        if(!arquivos_obter(caminho)){if(!arquivos_gravar(caminho,fonte,comprimento(fonte))){brsh_linha(arquivos_erro());return;}brsh_escrever("Exemplo criado: ");brsh_linha(caminho);}
        else brsh_linha("Exemplo já existe; abrindo a versão guardada.");
        if(editor_caminho(caminho))area_abrir(APP_EDITOR);else brsh_linha("Guarde o documento atual antes de abrir o exemplo.");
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
    {"IMPRIMIR","IMPRIMIR [-N] [-E] [--SEPARADOR TEXTO] [--] texto"},
    {"HISTORICO","HISTORICO - últimos 500 comandos"},{"SAIR","SAIR [0..255] - oculta terminal"}
};
static bool pt_nome(const char *n,const char *a,const char *b){return iguais_sem_caixa(n,a)||(b&&iguais_sem_caixa(n,b));}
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
        brsh_linha("Gramática: aspas, variáveis, ; && ||. Pipes e redirecionamento ainda não disponíveis.");return 0;
    }
    if(pt_nome(cmd,"IMPRIMIR",0))return pt_imprimir(v,n);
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
        if(n!=2)return pt_erro("Uso: LER-ARQUIVO <arquivo>",2);
        char caminho[CAMINHO_MAX];if(!resolver(v[1],caminho))return 2;
        const entrada_arquivo *e=arquivos_obter(caminho);if(!e||e->tipo!=1)return pt_erro("Arquivo não encontrado.",1);
        for(unsigned i=0;i<e->tamanho;i++){uint8_t c=(uint8_t)e->dados[i];if(c<32&&c!='\n'&&c!='\r'&&c!='\t')return pt_erro("Arquivo binário: use o visualizador ou a API de arquivos.",1);}
        brsh_linha(e->dados);return 0;
    }
    if(pt_nome(cmd,"VARIAVEIS","EXPORTAR"))return pt_variaveis(v,n,iguais_sem_caixa(cmd,"EXPORTAR"));
    if(pt_nome(cmd,"REMOVER-VARIAVEL",0)){
        if(n<2)return pt_erro("Uso: REMOVER-VARIAVEL nome",2);
        for(unsigned i=1;i<n;i++){if(var_reservada(v[i]))return pt_erro("Variável reservada.",2);int k=var_buscar(v[i]);if(k>=0)memset(&variaveis[k],0,sizeof variaveis[k]);}
        return 0;
    }
    if(pt_nome(cmd,"LER",0)){
        if(n>2||(n==2&&(!var_nome_valido(v[1])||var_reservada(v[1]))))return pt_erro("Uso: LER [variável]",2);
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
static void executar(char *comando){
    shell_sequencia seq;
    if(!shell_separar(comando,&seq)){status_shell=2;brsh_linha("Erro de sintaxe: aspas, operadores ou limite de comandos.");return;}
    for(unsigned i=0;i<seq.total;i++){
        shell_segmento seg=seq.itens[i];
        if((seg.condicao==SHELL_SUCESSO&&status_shell)||(seg.condicao==SHELL_FALHA&&!status_shell))continue;
        char linha_local[TAM_LINHA];unsigned tam=seg.fim-seg.inicio;
        memcpy(linha_local,comando+seg.inicio,tam);linha_local[tam]=0;
        shell_palavras palavras;
        if(!shell_lexer(linha_local,&palavras,var_obter,0)){status_shell=2;brsh_linha("Erro de sintaxe ou expansão excede o limite.");break;}
        int r=executar_pt(&palavras);
        if(r<0){status_legado=0;executar_legado(linha_local);r=(int)status_legado;}
        status_shell=(unsigned)r;
        if(leitura_pendente&&i+1<seq.total){brsh_linha("LER suspende a sequência; digite a resposta.");break;}
    }
}
static void restaurar_historico(int pos){
    if(pos<0||pos>=(int)num_historico)return;
    copiar_texto(entrada,historico[pos],TAM_LINHA);tamanho=comprimento(entrada);cursor=tamanho;
}
void brsh_tecla(uint16_t tecla){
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
    int base=y+a-ALTURA_FONTE-7;retangulo(x,base-4,l,ALTURA_FONTE+8,TEMA_SUPERFICIE);texto_grafico(x+8,base,leitura_pendente?"ler > ":"brsh> ",verde);
    int max=col-6;size_t off=cursor>(size_t)(max-1)?cursor-(size_t)(max-1):0;
    for(int i=0;i<max&&off+(size_t)i<tamanho;i++)caractere_grafico(x+8+(i+6)*LARGURA_FONTE,base,(uint8_t)entrada[off+i],texto);
    if(ativo&&(relogio_pulsos()/50)%2==0)retangulo(x+8+(6+(int)(cursor-off))*LARGURA_FONTE,base+15,LARGURA_FONTE,2,verde);
    (void)suave;
}
