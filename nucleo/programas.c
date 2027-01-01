#include "p_interno.h"
#include "brsh.h"
#include "ipc.h"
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
    if(proximo_pid>=IPC_PID_P_BASE){brsh_linha("Limite de PIDs P atingido; reinicie o sistema.");return false;}
    unsigned i;for(i=0;i<PROG_MAX&&processos[i].info.estado==PROG_EXECUTANDO;i++);
    if(i==PROG_MAX){brsh_linha("Limite de programas simultâneos.");return false;}
    p_processo *p=&processos[i];memset(p,0,sizeof *p);
    if(!p_compilar_arquivo(&p->codigo,nome,fonte,d,true))return false;
    if(ambiente&&ambiente->n<=AMBIENTE_MAX)p->ambiente=*ambiente;
    if(args&&args->n<=P_ARGS_MAX)p->argumentos=*args;
    p->pc=p->codigo.entrada;p->info.pid=proximo_pid++;p->info.estado=PROG_EXECUTANDO;p_ipc_preparar(p,i);
    copiar_texto(p->info.nome,nome,sizeof p->info.nome);
    p_prefixo(p);brsh_linha("Compilado e iniciado.");return true;
}
bool programa_iniciar_detalhado_ambiente(const char *nome,const char *fonte,p_diagnostico *d,const ambiente_processo *ambiente){return programa_iniciar_detalhado_args(nome,fonte,d,ambiente,0);}
bool programa_iniciar_detalhado(const char *nome,const char *fonte,p_diagnostico *d){return programa_iniciar_detalhado_ambiente(nome,fonte,d,0);}
bool programa_iniciar(const char *nome,const char *fonte){return programa_iniciar_detalhado(nome,fonte,0);}
static bool pendente(const p_processo *p){return p->entrada_pendente||p->rede_pendente||p->dormindo;}
static bool dep_verificar_ponto(p_processo *p){
    if(pendente(p)||p->pc>=p->codigo.tamanho)return false;
    const p_instrucao *i=&p->codigo.instrucoes[p->pc];
    if(p->dep_ignorar_linha==i->linha&&p->dep_ignorar_unidade==i->unidade)return false;
    p->dep_ignorar_linha=0;
    for(unsigned j=0;j<P_PONTOS_MAX;j++)if(p->pontos[j].linha&&p->pontos[j].linha==i->linha&&p->pontos[j].unidade==i->unidade){
        p->info.depuracao_pausada=true;p_prefixo(p);brsh_linha("DEP: ponto de parada atingido.");
        programa_debug_estado(p->info.pid);return true;
    }
    return false;
}
void programas_atualizar(void){
    for(unsigned i=0;i<PROG_MAX;i++){
        p_processo *p=&processos[i];
        /* Apenas a superfície P selecionada recebe orçamento visual maior.
         * O laço continua limitado, permite rede/drivers e verifica cada breakpoint. */
        unsigned limite=p->info.estado==PROG_EXECUTANDO&&p_grafico_ativo(p->info.pid)?32u:4u;
        for(unsigned j=0;j<limite&&p->info.estado==PROG_EXECUTANDO;j++){
            if(p->info.depuracao_pausada&&!pendente(p))break;
            if(!p->info.depuracao_pausada&&dep_verificar_ponto(p))break;
            p_passo(p);
        }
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
    if(p->pc<p->codigo.tamanho){
        p->dep_ignorar_linha=p->codigo.instrucoes[p->pc].linha;
        p->dep_ignorar_unidade=p->codigo.instrucoes[p->pc].unidade;
    }
    p->info.depuracao_pausada=false;p_prefixo(p);brsh_linha("DEP: execução normal retomada.");return true;
}
bool programa_debug_local(uint32_t pid,unsigned celula){
    p_processo *p=debug_processo(pid);if(!p||p->info.estado!=PROG_EXECUTANDO||!p->info.depuracao_pausada||celula>=P_CELULAS)return false;
    int32_t v=p->quadros[p->profundidade].locais[celula];char b[12];inteiro_texto(v,b);
    p_prefixo(p);brsh_escrever("DEP: célula ");brsh_numero(celula);brsh_escrever(" = ");brsh_escrever(b);brsh_linha(" (valor bruto)");return true;
}
bool programa_debug_ponto(uint32_t pid,unsigned linha,const char *unidade,bool remover){
    p_processo *p=debug_processo(pid);if(!p||p->info.estado!=PROG_EXECUTANDO||!p->info.depuracao_pausada||!linha||linha>65535u)return false;
    unsigned u=p->codigo.instrucoes[p->codigo.entrada].unidade;
    if(unidade&&*unidade){for(u=0;u<p->codigo.total_unidades;u++)if(!strcmp(unidade,p->codigo.unidades[u]))break;}
    if(u>=p->codigo.total_unidades)return false;
    unsigned livre=P_PONTOS_MAX;
    for(unsigned j=0;j<P_PONTOS_MAX;j++){
        if(p->pontos[j].linha==linha&&p->pontos[j].unidade==u){
            if(remover){p->pontos[j].linha=0;p_prefixo(p);brsh_linha("DEP: ponto removido.");}
            else{p_prefixo(p);brsh_linha("DEP: ponto já existe.");}
            return true;
        }
        if(!p->pontos[j].linha&&livre==P_PONTOS_MAX)livre=j;
    }
    if(remover||livre==P_PONTOS_MAX)return false;
    bool valido=false;for(unsigned j=0;j<p->codigo.tamanho;j++)if(p->codigo.instrucoes[j].linha==linha&&p->codigo.instrucoes[j].unidade==u){valido=true;break;}
    if(!valido)return false;
    p->pontos[livre].linha=(uint16_t)linha;p->pontos[livre].unidade=(uint8_t)u;
    p_prefixo(p);brsh_linha("DEP: ponto registrado.");return true;
}
bool programa_debug_pontos(uint32_t pid){
    p_processo *p=debug_processo(pid);if(!p||p->info.estado!=PROG_EXECUTANDO)return false;
    p_prefixo(p);brsh_linha("DEP: pontos de parada");
    unsigned n=0;for(unsigned i=0;i<P_PONTOS_MAX;i++)if(p->pontos[i].linha){
        brsh_escrever(p->codigo.unidades[p->pontos[i].unidade]);brsh_escrever(":");brsh_numero(p->pontos[i].linha);brsh_linha("");n++;
    }
    brsh_escrever("Total: ");brsh_numero(n);brsh_linha("");return true;
}
static bool debug_visivel(const p_processo *p,unsigned idx){
    const p_debug_var *d=&p->codigo.debug_vars[idx];return d->inicio<=p->pc&&p->pc<d->fim;
}
static const char *debug_texto(const p_processo *p,int32_t v){
    if(v<P_CADEIA_BASE+(int32_t)P_CADEIAS){unsigned idx=(unsigned)(v-P_CADEIA_BASE);return p->cadeias[idx].usada?p->cadeias[idx].texto:0;}
    return v>=0&&(unsigned)v<p->codigo.texto_usado?p->codigo.textos+v:0;
}
static void debug_mostrar_texto(const char *t){
    if(!t){brsh_escrever("<cadeia indisponível>");return;}
    char b[256];unsigned n=0,l=0;b[n++]='"';
    while(t[l]&&l<80){
        unsigned char c=(unsigned char)t[l];unsigned bytes=c<128?1:c<224?2:c<240?3:c<248?4:1;
        if(l+bytes>80)break;
        if(c<32||c==127){b[n++]='\\';b[n++]=c=='\n'?'n':c=='\r'?'r':c=='\t'?'t':'?';l++;}
        else if(c=='"'||c=='\\'){b[n++]='\\';b[n++]=(char)c;l++;}
        else {unsigned k=0;while(k<bytes&&t[l]){b[n++]=t[l++];k++;}}
    }
    if(t[l]){b[n++]='.';b[n++]='.';b[n++]='.';}b[n++]='"';b[n]=0;brsh_escrever(b);
}
static void debug_mostrar_var(p_processo *p,const p_debug_var *d,bool global){
    if(global)brsh_escrever("global ");
    brsh_escrever(d->nome);brsh_escrever(" : ");
    brsh_escrever(d->flags&P_DEP_REGISTRO?"registro":d->flags&P_DEP_LOGICO?"logico":d->tipo==P_TIPO_TEXTO?"cadeia":d->tipo==P_TIPO_REAL?"real":"inteiro");
    if(d->flags&P_DEP_VETOR)brsh_escrever("[]");
    for(unsigned i=0;i<d->ref;i++)brsh_escrever("*");
    if(d->flags&P_DEP_CONST)brsh_escrever(" constante");
    if(d->flags&P_DEP_ALIAS)brsh_escrever(" emprestado");
    brsh_escrever(" = ");
    if(p->pc>=d->movido)brsh_escrever("<movido>");
    else if(d->ref){brsh_escrever("<referência ao quadro local>");}
    else if((d->flags&(P_DEP_REGISTRO|P_DEP_VETOR))||d->n!=1){brsh_escrever("[");brsh_numero(d->n);brsh_escrever(" células]");}
    else{
        int32_t v=global?p->globais[d->base]:p->quadros[p->profundidade].locais[d->base];char b[20];
        if(d->flags&P_DEP_LOGICO)brsh_escrever(v?"verdadeiro":"falso");
        else if(d->tipo==P_TIPO_TEXTO)debug_mostrar_texto(debug_texto(p,v));
        else if(d->tipo==P_TIPO_REAL){p_real_texto(v,b);brsh_escrever(b);}
        else{inteiro_texto(v,b);brsh_escrever(b);}
    }
    brsh_linha("");
}
bool programa_debug_variaveis(uint32_t pid,const char *nome){
    p_processo *p=debug_processo(pid);if(!p||p->info.estado!=PROG_EXECUTANDO||!p->info.depuracao_pausada||pendente(p))return false;
    unsigned n=0;
    for(unsigned i=p->codigo.total_debug_vars;i>0;i--){
        const p_debug_var *d=&p->codigo.debug_vars[i-1];
        if(!debug_visivel(p,i-1)||(nome&&strcmp(nome,d->nome)))continue;
        bool sombra=false;for(unsigned j=i;j<p->codigo.total_debug_vars;j++)if(debug_visivel(p,j)&&!strcmp(d->nome,p->codigo.debug_vars[j].nome)){sombra=true;break;}
        if(sombra)continue;
        debug_mostrar_var(p,d,false);n++;if(nome)break;
    }
    if(!nome||!n)for(unsigned i=0;i<p->codigo.total_globais&&i<P_GLOBAIS_MAX;i++){
        if(!(p->globais_definidas&(1u<<i)))continue;
        const p_debug_var *d=&p->codigo.globais[i];if(nome&&strcmp(nome,d->nome))continue;
        bool sombra=false;for(unsigned j=0;j<p->codigo.total_debug_vars;j++)if(debug_visivel(p,j)&&!strcmp(d->nome,p->codigo.debug_vars[j].nome)){sombra=true;break;}
        if(!sombra){debug_mostrar_var(p,d,true);n++;if(nome)break;}
    }
    if(!nome){brsh_escrever("DEP: variáveis visíveis: ");brsh_numero(n);brsh_linha("");}
    if(p->codigo.debug_incompleto)brsh_linha("DEP: limite de metadados; listagem pode estar incompleta.");
    return nome?n!=0:true;
}
/* Inspeção tipada de elemento escalar; não lê qualquer endereço arbitrário. */
bool programa_debug_elemento(uint32_t pid,const char *nome,uint32_t linha,bool duas,uint32_t coluna){
    p_processo *p=debug_processo(pid);if(!p||p->info.estado!=PROG_EXECUTANDO||!p->info.depuracao_pausada||pendente(p)||!nome||!*nome)return false;
    const p_debug_var *d=0;bool global=false;
    for(unsigned i=p->codigo.total_debug_vars;i>0;i--){
        const p_debug_var *c=&p->codigo.debug_vars[i-1];
        if(debug_visivel(p,i-1)&&!strcmp(nome,c->nome)){d=c;break;}
    }
    if(!d)for(unsigned i=0;i<p->codigo.total_globais&&i<P_GLOBAIS_MAX;i++){
        const p_debug_var *c=&p->codigo.globais[i];
        if((p->globais_definidas&(1u<<i))&&!strcmp(nome,c->nome)){d=c;global=true;break;}
    }
    if(!d||!(d->flags&P_DEP_VETOR)||(d->flags&P_DEP_REGISTRO)||d->ref||p->pc>=d->movido||!d->n||d->n>P_CELULAS)return false;
    unsigned cel=linha;
    if(duas){
        if(!d->colunas||d->colunas>d->n||d->n%d->colunas||linha>=d->n/d->colunas||coluna>=d->colunas)return false;
        cel=(unsigned)linha*d->colunas+(unsigned)coluna;
    }
    if(cel>=d->n)return false;
    int32_t v;
    if(global){
        if(d->base>=P_GLOBAIS_MAX||!(p->globais_definidas&(1u<<d->base)))return false;
        v=p->globais_ag[d->base][cel];
        brsh_escrever("global ");
    }else{
        if(d->base>=P_CELULAS||cel>=(unsigned)P_CELULAS-d->base)return false;
        v=p->quadros[p->profundidade].locais[d->base+cel];
    }
    brsh_escrever(d->nome);brsh_escrever("[");brsh_numero(linha);brsh_escrever("]");
    if(duas){brsh_escrever("[");brsh_numero(coluna);brsh_escrever("]");}
    brsh_escrever(" : ");brsh_escrever(d->flags&P_DEP_LOGICO?"logico":d->tipo==P_TIPO_TEXTO?"cadeia":d->tipo==P_TIPO_REAL?"real":"inteiro");
    brsh_escrever(" = ");char buf[20];
    if(d->flags&P_DEP_LOGICO)brsh_escrever(v?"verdadeiro":"falso");
    else if(d->tipo==P_TIPO_TEXTO)debug_mostrar_texto(debug_texto(p,v));
    else if(d->tipo==P_TIPO_REAL){p_real_texto(v,buf);brsh_escrever(buf);}
    else{inteiro_texto(v,buf);brsh_escrever(buf);}
    brsh_linha("");return true;
}
const info_programa *programa_info(unsigned i){return i<PROG_MAX&&processos[i].info.estado!=PROG_LIVRE?&processos[i].info:0;}
bool programa_parar(uint32_t pid){for(unsigned i=0;i<PROG_MAX;i++)if(processos[i].info.pid==pid&&processos[i].info.estado==PROG_EXECUTANDO){console_usuario_liberar(CONSOLE_DONO_P,processos[i].info.pid);p_http_cancelar(pid);p_ipc_cancelar(&processos[i]);processos[i].info.estado=PROG_PARADO;processos[i].info.depuracao_pausada=false;memset(&processos[i].ambiente,0,sizeof processos[i].ambiente);memset(&processos[i].argumentos,0,sizeof processos[i].argumentos);return true;}return false;}
unsigned programas_ipc_status(void){
    unsigned n=0;for(unsigned i=0;i<PROG_MAX;i++){
        p_processo *p=&processos[i];
        if(p->info.estado!=PROG_EXECUTANDO||!p->ipc_valido||!ipc_aberto(p->ipc_slot))continue;
        n++;brsh_escrever("P ");brsh_numero(p->info.pid);brsh_escrever(" | endpoint ");brsh_numero(IPC_PID_P_BASE|p->info.pid);
        brsh_escrever(" | ");brsh_escrever(ipc_nome(p->ipc_slot));brsh_escrever(" | mensagens: ");brsh_numero(ipc_pendentes(p->ipc_slot));brsh_linha(" / 8");
    }
    return n;
}
uint32_t programa_ultimo_pid(void){return proximo_pid-1;}
uint32_t programas_ativos(void){uint32_t n=0;for(unsigned i=0;i<PROG_MAX;i++)if(processos[i].info.estado==PROG_EXECUTANDO)n++;return n;}
