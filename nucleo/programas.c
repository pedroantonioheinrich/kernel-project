#include "p_interno.h"
#include "brsh.h"
static p_processo processos[PROG_MAX];
static uint32_t proximo_pid=1;
bool programa_verificar(const char *fonte,p_diagnostico *d){
    static p_codigo temporario;
    return p_compilar_detalhado(&temporario,fonte,d,false);
}
bool programa_verificar_arquivo(const char *caminho,const char *fonte,p_diagnostico *d){
    static p_codigo temporario;return p_compilar_arquivo(&temporario,caminho,fonte,d,false);
}
bool programa_argumentos_vetor(unsigned n,char *const *v,p_argumentos *args){
    memset(args,0,sizeof *args);if(n>P_ARGS_MAX)return false;
    for(unsigned i=0;i<n;i++){
        unsigned tam=(unsigned)comprimento(v[i]);if(tam>=P_ARG_BYTES){memset(args,0,sizeof *args);return false;}
        memcpy(args->itens[i],v[i],tam+1);
    }
    args->n=n;return true;
}
bool programa_argumentos_linha(const char *linha,p_argumentos *args){
    memset(args,0,sizeof *args);
    while(*linha){
        while(*linha==' '||*linha=='\t')linha++;
        if(!*linha)break;
        if(args->n==P_ARGS_MAX)goto erro;
        unsigned tam=0;char aspas=0,*dest=args->itens[args->n];
        while(*linha&&(aspas||(*linha!=' '&&*linha!='\t'))){
            char ch=*linha++;
            if(ch=='\\'&&aspas!='\''){if(!*linha)goto erro;ch=*linha++;}
            else if(ch=='\''||ch=='"'){
                if(!aspas){aspas=ch;continue;}
                if(aspas==ch){aspas=0;continue;}
            }
            if(tam+1>=P_ARG_BYTES)goto erro;
            dest[tam++]=ch;
        }
        if(aspas)goto erro;
        dest[tam]=0;args->n++;
    }
    return true;
erro:
    memset(args,0,sizeof *args);return false;
}
bool programa_iniciar_detalhado_args(const char *nome,const char *fonte,p_diagnostico *d,const ambiente_processo *ambiente,const p_argumentos *args){
    if(d)memset(d,0,sizeof *d);
    unsigned i;for(i=0;i<PROG_MAX&&processos[i].info.estado==PROG_EXECUTANDO;i++);
    if(i==PROG_MAX){brsh_linha("Limite de programas simultâneos.");return false;}
    p_processo *p=&processos[i];memset(p,0,sizeof *p);
    if(!p_compilar_arquivo(&p->codigo,nome,fonte,d,true))return false;
    if(ambiente&&ambiente->n<=AMBIENTE_MAX)p->ambiente=*ambiente;
    if(args&&args->n<=P_ARGS_MAX)p->argumentos=*args;
    p->pc=p->codigo.entrada;p->info.pid=proximo_pid++;p->info.estado=PROG_EXECUTANDO;
    copiar_texto(p->info.nome,nome,sizeof p->info.nome);
    p_prefixo(p);brsh_linha("Compilado e iniciado.");return true;
}
bool programa_iniciar_detalhado_ambiente(const char *nome,const char *fonte,p_diagnostico *d,const ambiente_processo *ambiente){return programa_iniciar_detalhado_args(nome,fonte,d,ambiente,0);}
bool programa_iniciar_detalhado(const char *nome,const char *fonte,p_diagnostico *d){return programa_iniciar_detalhado_ambiente(nome,fonte,d,0);}
bool programa_iniciar(const char *nome,const char *fonte){return programa_iniciar_detalhado(nome,fonte,0);}
static bool pendente(const p_processo *p){return p->entrada_pendente||p->rede_pendente||p->dormindo;}
void programas_atualizar(void){
    for(unsigned i=0;i<PROG_MAX;i++)for(int j=0;j<4&&processos[i].info.estado==PROG_EXECUTANDO;j++){
        p_processo *p=&processos[i];if(p->info.depuracao_pausada&&!pendente(p))break;p_passo(p);
    }
}
static p_processo *debug_processo(uint32_t pid){
    for(unsigned i=0;i<PROG_MAX;i++)if(processos[i].info.pid==pid&&processos[i].info.estado!=PROG_LIVRE)return &processos[i];
    return 0;
}
bool programa_debug_estado(uint32_t pid){
    p_processo *p=debug_processo(pid);if(!p)return false;
    p_prefixo(p);brsh_escrever("DEP: ");
    if(p->info.estado!=PROG_EXECUTANDO){brsh_linha("processo encerrado.");return true;}
    brsh_escrever(p->info.depuracao_pausada?"pausado":"executando");
    if(pendente(p))brsh_escrever(" (operação pendente)");
    if(p->pc<p->codigo.tamanho){
        const p_instrucao *i=&p->codigo.instrucoes[p->pc];brsh_escrever(" | ");
        brsh_escrever(i->unidade<p->codigo.total_unidades?p->codigo.unidades[i->unidade]:p->info.nome);
        brsh_escrever(" | linha ");brsh_numero(i->linha);brsh_escrever(":");brsh_numero(i->coluna);
    }
    brsh_escrever(" | PC ");brsh_numero(p->pc);brsh_escrever(" | passos ");brsh_numero(p->info.passos);
    brsh_escrever(" | quadro ");brsh_numero(p->profundidade);brsh_escrever(" | pilha ");brsh_numero(p->sp);brsh_linha("");return true;
}
bool programa_debug_pausar(uint32_t pid){
    p_processo *p=debug_processo(pid);if(!p||p->info.estado!=PROG_EXECUTANDO)return false;
    p->info.depuracao_pausada=true;return programa_debug_estado(pid);
}
bool programa_debug_passo(uint32_t pid,bool linha){
    p_processo *p=debug_processo(pid);if(!p||p->info.estado!=PROG_EXECUTANDO||!p->info.depuracao_pausada)return false;
    if(pendente(p)){brsh_linha("DEP: aguarde a operação pendente antes do próximo passo.");return false;}
    unsigned unidade=0,l=0;
    if(p->pc<p->codigo.tamanho){unidade=p->codigo.instrucoes[p->pc].unidade;l=p->codigo.instrucoes[p->pc].linha;}
    unsigned limite=linha?128u:1u;
    while(limite--&&p->info.estado==PROG_EXECUTANDO&&!pendente(p)){
        p_passo(p);
        if(!linha||p->pc>=p->codigo.tamanho||p->codigo.instrucoes[p->pc].linha!=l||p->codigo.instrucoes[p->pc].unidade!=unidade)break;
    }
    return programa_debug_estado(pid);
}
bool programa_debug_continuar(uint32_t pid){
    p_processo *p=debug_processo(pid);if(!p||p->info.estado!=PROG_EXECUTANDO||!p->info.depuracao_pausada)return false;
    p->info.depuracao_pausada=false;p_prefixo(p);brsh_linha("DEP: execução normal retomada.");return true;
}
bool programa_debug_local(uint32_t pid,unsigned celula){
    p_processo *p=debug_processo(pid);if(!p||p->info.estado!=PROG_EXECUTANDO||!p->info.depuracao_pausada||celula>=P_CELULAS)return false;
    int32_t v=p->quadros[p->profundidade].locais[celula];char b[12];inteiro_texto(v,b);
    p_prefixo(p);brsh_escrever("DEP: célula ");brsh_numero(celula);brsh_escrever(" = ");brsh_escrever(b);brsh_linha(" (valor bruto)");return true;
}
const info_programa *programa_info(unsigned i){return i<PROG_MAX&&processos[i].info.estado!=PROG_LIVRE?&processos[i].info:0;}
bool programa_parar(uint32_t pid){for(unsigned i=0;i<PROG_MAX;i++)if(processos[i].info.pid==pid&&processos[i].info.estado==PROG_EXECUTANDO){console_usuario_liberar(CONSOLE_DONO_P,processos[i].info.pid);p_http_cancelar(pid);processos[i].info.estado=PROG_PARADO;processos[i].info.depuracao_pausada=false;memset(&processos[i].ambiente,0,sizeof processos[i].ambiente);memset(&processos[i].argumentos,0,sizeof processos[i].argumentos);return true;}return false;}
uint32_t programa_ultimo_pid(void){return proximo_pid-1;}
uint32_t programas_ativos(void){uint32_t n=0;for(unsigned i=0;i<PROG_MAX;i++)if(processos[i].info.estado==PROG_EXECUTANDO)n++;return n;}
