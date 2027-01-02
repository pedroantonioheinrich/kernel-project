#include "p_interno.h"
#include "ipc.h"
#include "p_json.h"
#include "brsh.h"
#include "p_alu_op.h"
#include "p_memoria.h"
_Static_assert(P_CELULAS==PM_CELULAS && P_PILHA==PM_PILHA && P_COD_MAX==PM_COD,"Limites da VM Assembly");
_Static_assert(P_QUADROS==PM_QUADROS&&sizeof(p_quadro)==PM_QUADRO_BYTES&&__builtin_offsetof(p_quadro,retorno)==PM_QUADRO_RETORNO&&__builtin_offsetof(p_quadro,base)==PM_QUADRO_BASE,"ABI quadro P Assembly");
_Static_assert(__builtin_offsetof(pm_chamadas,pilha)==PMC_PILHA&&__builtin_offsetof(pm_chamadas,quadros)==PMC_QUADROS&&__builtin_offsetof(pm_chamadas,sp)==PMC_SP&&__builtin_offsetof(pm_chamadas,prof)==PMC_PROF&&__builtin_offsetof(pm_chamadas,pc)==PMC_PC&&__builtin_offsetof(pm_chamadas,total)==PMC_TOTAL,"ABI chamadas P Assembly");
_Static_assert(P_VALOR==PM_OP_VALOR&&P_LER==PM_OP_LER&&P_GUARDAR==PM_OP_GUARDAR&&P_ZERAR==PM_OP_ZERAR&&P_SALTO==PM_OP_SALTO&&P_SALTO_FALSO==PM_OP_FALSO&&P_SALTO_VERDADE==PM_OP_VERDADE&&P_DESCARTAR==PM_OP_DESCARTAR,"IDs despacho da VM Assembly");
_Static_assert(__builtin_offsetof(pm_contexto,locais)==PM_CTX_LOCAIS&&__builtin_offsetof(pm_contexto,pilha)==PM_CTX_PILHA&&__builtin_offsetof(pm_contexto,sp)==PM_CTX_SP&&__builtin_offsetof(pm_contexto,pc)==PM_CTX_PC&&__builtin_offsetof(pm_contexto,base)==PM_CTX_BASE&&__builtin_offsetof(pm_contexto,total)==PM_CTX_TOTAL,"ABI contexto Assembly");
_Static_assert(P_SOMAR==PA_SOMA && P_SUBTRAIR==PA_SUB && P_MULTIPLICAR==PA_MUL && P_DIVIDIR==PA_DIV && P_RESTO==PA_MOD && P_NEGAR==PA_NEG && P_NAO==PA_NAO && P_BOOL==PA_BOOL && P_IGUAL==PA_EQ && P_DIFERENTE==PA_NE && P_MENOR==PA_LT && P_MAIOR==PA_GT && P_MENOR_IGUAL==PA_LE && P_MAIOR_IGUAL==PA_GE && P_ABSOLUTO==PA_ABS,"IDs da ALU em Assembly");

void p_prefixo(const p_processo *p){brsh_escrever("[P ");brsh_numero(p->info.pid);brsh_escrever("] ");}
static void falha(p_processo *p,const char *s){
    bool teste=p->em_teste&&p->teste_atual<p->codigo.total_testes&&p->info.passos<P_PASSOS_MAX&&p->codigo.testes[p->teste_atual].fim<p->codigo.tamanho;
    console_usuario_liberar(CONSOLE_DONO_P,p->info.pid);p_http_cancelar(p->info.pid);
    if(!teste){p_ipc_cancelar(p);p->info.estado=PROG_FALHOU;memset(&p->ambiente,0,sizeof p->ambiente);memset(&p->argumentos,0,sizeof p->argumentos);}
    p_prefixo(p);brsh_escrever("Falha: ");brsh_escrever(s);
    if(p->pc&&p->pc<=p->codigo.tamanho){const p_instrucao *i=&p->codigo.instrucoes[p->pc-1];
        brsh_escrever(" (linha ");brsh_numero(i->linha);brsh_escrever(", coluna ");brsh_numero(i->coluna);
        if(p->codigo.total_unidades>1&&i->unidade<p->codigo.total_unidades){brsh_escrever(", arquivo ");brsh_escrever(p->codigo.unidades[i->unidade]);}brsh_escrever(")");}
    brsh_linha("");
    if(teste){
        p->teste_falhas++;p->pc=p->codigo.testes[p->teste_atual].fim;
        p->sp=p->profundidade=0;p->entrada_pendente=p->entrada_aberta=p->rede_pendente=p->dormindo=false;
    }
}
static p_quadro *quadro(p_processo *p){return &p->quadros[p->profundidade];}
static bool empilhar(p_processo *p,int32_t n){if(!p_vm_empilhar(p->pilha,&p->sp,n)){falha(p,"Pilha de valores cheia");return false;}return true;}
/* O resultado inteiro é produzido diretamente em x86 pela ALU nativa.
 * A VM mantém apenas as regras de pilha, diagnóstico e tipo. */
static void alu_aplicar(p_processo *p,int op,int32_t a,int32_t b,bool real){
    int32_t r;
    int estado=p_alu_exec(op,a,b,&r);
    if(estado==PA_OK)empilhar(p,r);
    else if(estado==PA_ZERO)falha(p,"Divisão por zero");
    else if(estado==PA_OVERFLOW)falha(p,real?"Real fora do limite":"Inteiro fora do limite");
    else falha(p,"Instrução inválida");
}

/* Aritmética de endereços e limites em Assembly. C mantém apenas
 * diagnóstico e adaptação ao estado do processo. */
static bool retirar(p_processo *p,int32_t *n){if(!p_vm_retirar(p->pilha,&p->sp,quadro(p)->base,n)){falha(p,"Pilha de valores vazia");return false;}return true;}
static bool local(p_processo *p,int32_t i){if(!p_vm_local(i)){falha(p,"Local inválido");return false;}return true;}
static bool ref_celula(p_processo *p,int32_t arg,unsigned *celula){
    int r=p_vm_referencia(quadro(p)->locais,(uint32_t)arg,celula);
    if(r==1)return true;
    falha(p,r<0?"PTR001: referência fora do quadro":"PTR001: referência inválida");return false;
}
static bool salto(p_processo *p,int32_t i){if(!p_vm_salto(&p->pc,p->codigo.tamanho,i)){falha(p,"Salto inválido");return false;}return true;}
static bool vetor(p_processo *p,int32_t arg,int32_t indice,unsigned *celula){
    int r=p_vm_vetor((uint32_t)arg,indice,celula);
    if(r==1)return true;
    falha(p,r<0?"Índice fora do vetor":"Vetor inválido");return false;
}
static bool matriz(p_processo *p,uint32_t arg,int32_t linha,int32_t coluna,unsigned *celula){
    int r=p_vm_matriz(arg,linha,coluna,celula);
    if(r==1)return true;
    falha(p,r<0?"Índice fora da matriz":"Matriz inválida");return false;
}
static int indice_cadeia(int32_t v){
    if(v<P_CADEIA_BASE+(int32_t)P_CADEIAS)return (int)(v-P_CADEIA_BASE);
    return -1;
}
static const char *texto(p_processo *p,int32_t i){
    int k=indice_cadeia(i);
    if(k>=0){
        if(p->cadeias[k].usada)return p->cadeias[k].texto;
        falha(p,"Cadeia dinâmica inválida");return 0;
    }
    if(i<0||(unsigned)i>=p->codigo.texto_usado){falha(p,"Texto inválido");return 0;}
    return p->codigo.textos+i;
}
static void marcar_cadeia(p_processo *p,bool *marcas,int32_t v){
    int i=indice_cadeia(v);if(i>=0&&p->cadeias[i].usada)marcas[i]=true;
}
static void coletar_cadeias(p_processo *p){
    // Strings são imutáveis e não contêm referências a outros objetos.
    // Valores inteiros coincidentes com handles podem conservar uma string,
    // nunca liberar uma string viva. Marcos de retorno inativos não são raízes.
    bool marcas[P_CADEIAS]={0};
    if(p->em_teste){
        if(p->provedores&P_EFX_FS)marcar_cadeia(p,marcas,p->prov_fs);
        if(p->provedores&P_EFX_REDE)marcar_cadeia(p,marcas,p->prov_rede);
    }
    for(unsigned i=0;i<p->codigo.total_globais&&i<P_GLOBAIS_MAX;i++){
        if(p->codigo.globais[i].flags&(P_DEP_VETOR|P_DEP_REGISTRO)){
            unsigned n=p->codigo.globais[i].n;if(n>P_CELULAS)n=P_CELULAS;
            for(unsigned j=0;j<n;j++){
                if(p->globais_definidas&(1u<<i))marcar_cadeia(p,marcas,p->globais_ag[i][j]);
                if(p->em_teste)marcar_cadeia(p,marcas,p->globais_ag_teste[i][j]);
            }
        }else{
            if(p->globais_definidas&(1u<<i))marcar_cadeia(p,marcas,p->globais[i]);
            if(p->em_teste)marcar_cadeia(p,marcas,p->globais_teste[i]);
        }
    }
    for(unsigned i=0;i<p->sp;i++)marcar_cadeia(p,marcas,p->pilha[i]);
    for(unsigned q=0;q<=p->profundidade;q++)for(unsigned i=0;i<P_CELULAS;i++)marcar_cadeia(p,marcas,p->quadros[q].locais[i]);
    for(unsigned i=0;i<P_CADEIAS;i++)if(p->cadeias[i].usada&&!marcas[i])memset(&p->cadeias[i],0,sizeof p->cadeias[i]);
    p->coletas++;
}
static bool criar_cadeia(p_processo *p,const char *s){
    unsigned n=(unsigned)comprimento(s);
    if(n>=P_CADEIA_BYTES){falha(p,"Cadeia excede 511 bytes");return false;}
    unsigned i=0;while(i<P_CADEIAS&&p->cadeias[i].usada)i++;
    if(i==P_CADEIAS){
        coletar_cadeias(p);i=0;while(i<P_CADEIAS&&p->cadeias[i].usada)i++;
        if(i==P_CADEIAS){falha(p,"Limite de cadeias vivas");return false;}
    }
    p->cadeias[i].usada=true;memcpy(p->cadeias[i].texto,s,n+1);
    return empilhar(p,P_CADEIA_BASE+(int32_t)i);
}
static void rede_erro(p_processo *p,int32_t r){
    char b[12];inteiro_texto(r,b);brsh_linha("");p_prefixo(p);brsh_escrever("P REDE: solicitação indisponível (");brsh_escrever(b);brsh_linha(")");
    criar_cadeia(p,"");
}
static void rede_atualizar_p(p_processo *p){
    char dados[P_CADEIA_BYTES];bool parcial=false;
    int32_t n=p_http_atualizar(p->info.pid,dados,sizeof dados,p->rede_trecho,&parcial);
    if(n==-11)return;
    p->rede_pendente=false;
    if(n<0){rede_erro(p,n);return;}
    if(parcial){brsh_linha("");p_prefixo(p);brsh_linha("P REDE: trecho parcial (limite de 511 bytes)");}
    criar_cadeia(p,dados);
}
static void juntar(p_processo *p,int32_t a,int32_t b){
    const char *x=texto(p,a),*y=texto(p,b);if(!x||!y)return;
    unsigned nx=(unsigned)comprimento(x),ny=(unsigned)comprimento(y);
    if(nx>=P_CADEIA_BYTES||ny>=P_CADEIA_BYTES-nx){falha(p,"Cadeia excede 511 bytes");return;}
    // Copiar antes de coletar: operandos já foram retirados da pilha.
    char local[P_CADEIA_BYTES];memcpy(local,x,nx);memcpy(local+nx,y,ny+1);criar_cadeia(p,local);
}
static pm_chamadas contexto_chamadas(p_processo *p){
    pm_chamadas c={p->pilha,(pm_quadro*)(void*)p->quadros,&p->sp,&p->profundidade,&p->pc,p->codigo.tamanho};return c;
}
static void chamar(p_processo *p,int32_t i){
    if(i<0||(unsigned)i>=p->codigo.total_funcoes){falha(p,"Função inválida");return;}
    const p_funcao *f=&p->codigo.funcoes[i];unsigned n=f->argumentos_celulas;
    if(f->parametros>P_PARAMS||n>P_CELULAS){falha(p,"Argumentos insuficientes");return;}
    pm_chamadas ctx=contexto_chamadas(p);int r=p_vm_chamada(&ctx,n,f->entrada);
    if(r!=PMC_OK)falha(p,r==PMC_ARGS?"Argumentos insuficientes":r==PMC_DEPTH?"Limite de profundidade de chamadas":r==PMC_PC_ERRO?"Salto inválido":"Estado da VM inválido");
}
static void retornar(p_processo *p){
    int32_t n;if(!retirar(p,&n))return;
    if(p->profundidade){
        pm_chamadas ctx=contexto_chamadas(p);int r=p_vm_retorno(&ctx,n);
        if(r!=PMC_OK)falha(p,r==PMC_PC_ERRO?"Salto inválido":r==PMC_CHEIA?"Pilha de valores cheia":"Estado da VM inválido");
        return;
    }
    p_ipc_cancelar(p);p->info.retorno=n;p->info.estado=PROG_FINALIZADO;memset(&p->ambiente,0,sizeof p->ambiente);memset(&p->argumentos,0,sizeof p->argumentos);
    char b[12];inteiro_texto(n,b);brsh_linha("");p_prefixo(p);brsh_escrever("Retorno: ");brsh_linha(b);
}
static bool entrada_inteiro(const char *s,int32_t *v){
    while(*s==' '||*s=='\t')s++;
    bool neg=*s=='-';if(*s=='-'||*s=='+')s++;
    unsigned n=0;uint32_t valor=0,lim=neg?2147483648u:2147483647u;
    while(*s>='0'&&*s<='9'){
        unsigned d=(unsigned)(*s++-'0');if(valor>(lim-d)/10u)return false;valor=valor*10u+d;n++;
    }
    while(*s==' '||*s=='\t')s++;
    if(!n||*s)return false;
    *v=neg?(int32_t)(0u-valor):(int32_t)valor;return true;
}
static bool entrada_palavra(const char *a,const char *b){
    while(*a&&*b){char c=*a++;if(c>='A'&&c<='Z')c=(char)(c+'a'-'A');if(c!=*b++)return false;}
    return !*a&&!*b;
}
static bool entrada_logica(char *s,int32_t *v){
    while(*s==' '||*s=='\t')s++;
    unsigned n=(unsigned)comprimento(s);while(n&&(s[n-1]==' '||s[n-1]=='\t'))s[--n]=0;
    if(!strcmp(s,"1")||entrada_palavra(s,"verdadeiro")){*v=1;return true;}
    if(!strcmp(s,"0")||entrada_palavra(s,"falso")){*v=0;return true;}
    return false;
}
static void entrada_atualizar(p_processo *p){
    if(!p->entrada_aberta){
        int32_t r=console_usuario_abrir(CONSOLE_DONO_P,p->info.pid);
        if(r==-16)return;
        if(r<0){falha(p,"Console indisponível");return;}
        p->entrada_aberta=true;brsh_linha("");p_prefixo(p);brsh_linha("Entrada solicitada. Digite no campo APP> (Enter confirma, Esc cancela).");
    }
    char b[CONSOLE_MAX+1];int32_t r=console_usuario_ler(CONSOLE_DONO_P,p->info.pid,b,sizeof b);
    if(r==-11)return;
    p->entrada_aberta=false;
    if(r==-125){
        p->entrada_pendente=false;p->info.estado=PROG_PARADO;p->info.retorno=130;
        memset(&p->ambiente,0,sizeof p->ambiente);memset(&p->argumentos,0,sizeof p->argumentos);p_prefixo(p);brsh_linha("Entrada cancelada, retorno 130");return;
    }
    if(r<0){falha(p,"Falha na leitura do console");return;}
    int32_t valor=0;bool ok=true;
    if(p->entrada_tipo==1){if(!criar_cadeia(p,b)||!retirar(p,&valor))return;}
    else if(p->entrada_tipo==2)ok=entrada_logica(b,&valor);
    else if(p->entrada_tipo==3)ok=p_real_ler(b,&valor);
    else ok=entrada_inteiro(b,&valor);
    if(!ok){p_prefixo(p);brsh_linha("Valor inválido. Digite novamente.");return;}
    if(!local(p,(int32_t)p->entrada_base))return;
    quadro(p)->locais[p->entrada_base]=valor;p->entrada_pendente=false;
}
static void teste_resetar(p_processo *p){
    memset(p->quadros,0,sizeof p->quadros);p->sp=p->profundidade=0;
    p->provedores=0;p->prov_fs=p->prov_rede=p->prov_relogio=p->prov_aleatorio=0;
    p->ipc_status=0;p->ipc_origem=0;
    p->entrada_pendente=p->entrada_aberta=p->rede_pendente=p->dormindo=false;
    if(p->codigo.total_globais)coletar_cadeias(p);else memset(p->cadeias,0,sizeof p->cadeias);
}
static void teste_iniciar(p_processo *p,unsigned i){
    if(i>=p->codigo.total_testes||p->em_teste){falha(p,"Blood test inválido");return;}
    memcpy(p->globais_teste,p->globais,sizeof p->globais);memcpy(p->globais_ag_teste,p->globais_ag,sizeof p->globais_ag);teste_resetar(p);p->em_teste=true;p->teste_atual=i;p->teste_falhas=0;
}
static void teste_finalizar(p_processo *p,unsigned i){
    if(!p->em_teste||i!=p->teste_atual||i>=p->codigo.total_testes){falha(p,"Blood test inválido");return;}
    brsh_linha("");p_prefixo(p);brsh_escrever(p->teste_falhas?"BLOOD TEST [FALHOU]: ":"BLOOD TEST [PASSOU]: ");
    brsh_linha(p->codigo.testes[i].nome);
    if(p->teste_falhas)p->testes_falhos++;else p->testes_ok++;
    memcpy(p->globais,p->globais_teste,sizeof p->globais);memcpy(p->globais_ag,p->globais_ag_teste,sizeof p->globais_ag);teste_resetar(p);p->em_teste=false;
}
static void teste_resumo(p_processo *p){
    p_prefixo(p);brsh_escrever("Blood tests: ");brsh_numero(p->testes_ok);brsh_escrever(" passaram, ");brsh_numero(p->testes_falhos);brsh_linha(" falharam.");
    if(p->testes_falhos){p_ipc_cancelar(p);p->info.retorno=1;p->info.estado=PROG_FINALIZADO;memset(&p->ambiente,0,sizeof p->ambiente);memset(&p->argumentos,0,sizeof p->argumentos);p_prefixo(p);brsh_linha("Inicio bloqueado por testes; Retorno: 1");}
}
static void teste_prover(p_processo *p,unsigned bit){
    int32_t v;if(!p->em_teste){falha(p,"Provedor fora de blood test");return;}if(!retirar(p,&v))return;
    if(bit==P_EFX_FS)p->prov_fs=v;else if(bit==P_EFX_REDE)p->prov_rede=v;else if(bit==P_EFX_RELOGIO)p->prov_relogio=v;else if(bit==P_EFX_ALEATORIO)p->prov_aleatorio=v;
    else{falha(p,"Provedor inválido");return;}
    p->provedores|=bit;
}
static void teste_afirmar(p_processo *p,bool mensagem){
    int32_t v,m=0;if(!p->em_teste){falha(p,"Afirmar fora de blood test");return;}
    if(mensagem&&!retirar(p,&m))return;
    if(!retirar(p,&v)||v)return;
    const char *s=mensagem?texto(p,m):"Condição falsa";if(!s)return;
    p->teste_falhas++;brsh_linha("");p_prefixo(p);brsh_escrever("BLOOD ASSERT: ");brsh_linha(s);
}
static void entrada_iniciar(p_processo *p,unsigned base,unsigned tipo){
    if(p->em_teste){falha(p,"Blood test não lê console real");return;}
    if(tipo>3){falha(p,"Entrada inválida");return;}
    if(!local(p,(int32_t)base))return;
    p->entrada_base=base;p->entrada_tipo=tipo;p->entrada_pendente=true;p->entrada_aberta=false;
}
/* Decodifica somente para validar limites de ponto de código UTF-8.
 * O índice é de caractere, não de grafema composto; preserva os bytes. */
static unsigned utf8_passo(const char *s,unsigned n){
    if(!n)return 0;
    uint8_t a=(uint8_t)s[0];if(a<128)return 1;
    unsigned k=a>=0xc2&&a<=0xdf?2:a>=0xe0&&a<=0xef?3:a>=0xf0&&a<=0xf4?4:0;
    if(!k||k>n)return 0;
    for(unsigned i=1;i<k;i++)if(((uint8_t)s[i]&0xc0)!=0x80)return 0;
    uint8_t b=(uint8_t)s[1];
    if((a==0xe0&&b<0xa0)||(a==0xed&&b>=0xa0)||(a==0xf0&&b<0x90)||(a==0xf4&&b>=0x90))return 0;
    return k;
}
/* Recortes em bytes, sempre em fronteira UTF-8. Não lê além do tamanho
 * declarado nem devolve um caractere parcial. Serve também aos mocks blood. */
int32_t p_fs_texto_trecho(const char *dados,unsigned n,unsigned off,unsigned max,char *saida,unsigned cap){
    if(!dados||!saida||!cap||off>n||max>=cap||max>=P_CADEIA_BYTES)return -22;
    unsigned alvo=max>n-off?n:off+max,fim=off;bool fronteira=off==n;
    for(unsigned p=0;p<n;){
        if(!dados[p])return -22;
        unsigned k=utf8_passo(dados+p,n-p);if(!k)return -22;
        if(p==off)fronteira=true;
        if(p>=off&&p+k<=alvo)fim=p+k;
        p+=k;
    }
    if(!fronteira||(!max?false:off<n&&fim==off))return -22;
    unsigned qtd=fim-off;if(qtd)memcpy(saida,dados+off,qtd);saida[qtd]=0;return (int32_t)qtd;
}
static bool texto_marcas(p_processo *p,const char *s,unsigned *marcas,unsigned *total){
    unsigned n=(unsigned)comprimento(s),pos=0,num=0;
    if(n>=P_CADEIA_BYTES){falha(p,"Cadeia excede 511 bytes");return false;}
    while(pos<n){unsigned k=utf8_passo(s+pos,n-pos);if(!k){falha(p,"Cadeia UTF-8 inválida");return false;}
        if(marcas)marcas[num]=pos;
        pos+=k;num++;
    }
    if(marcas)marcas[num]=pos;
    *total=num;return true;
}
static bool texto_branco(char c){return c==' '||c=='\t'||c=='\r'||c=='\n';}
static bool texto_igual_n(const char *a,const char *b,unsigned n){
    for(unsigned i=0;i<n;i++){if(a[i]!=b[i])return false;}
    return true;
}
static void texto_particionar(p_processo *p,const char *s,const char *sep,int32_t indice,bool contar){
    unsigned n=(unsigned)comprimento(s),m=(unsigned)comprimento(sep),validos;
    if(!m||(!contar&&indice<0)){falha(p,"Separador vazio ou índice de parte inválido");return;}
    if(!texto_marcas(p,s,0,&validos)||!texto_marcas(p,sep,0,&validos))return;
    unsigned ini=0,partes=0;
    for(unsigned i=0;;){
        bool fim=i==n,delim=!fim&&m<=n-i&&texto_igual_n(s+i,sep,m);
        if(fim||delim){
            if(!contar&&partes==(unsigned)indice){
                char dados[P_CADEIA_BYTES];unsigned k=i-ini;memcpy(dados,s+ini,k);dados[k]=0;criar_cadeia(p,dados);return;
            }
            partes++;if(fim)break;i+=m;ini=i;
        }else i++;
    }
    if(contar)empilhar(p,(int32_t)partes);else falha(p,"Índice de parte fora do texto");
}
static bool texto_contem(const char *s,const char *termo){
    unsigned n=(unsigned)comprimento(s),m=(unsigned)comprimento(termo);
    if(m>n)return false;
    for(unsigned i=0;i+m<=n;i++){unsigned j=0;while(j<m&&s[i+j]==termo[j])j++;if(j==m)return true;}return false;
}
static void texto_trocar(p_processo *p,const char *s,const char *antes,const char *depois){
    unsigned n=(unsigned)comprimento(s),m=(unsigned)comprimento(antes),k=(unsigned)comprimento(depois);
    if(!m){falha(p,"Substituição exige busca não vazia");return;}
    char saida[P_CADEIA_BYTES];unsigned w=0;
    for(unsigned i=0;i<n;){
        unsigned j=0;while(j<m&&i+j<n&&s[i+j]==antes[j])j++;
        if(j==m){if(k>=sizeof saida-w){falha(p,"Substituição excede 511 bytes");return;}memcpy(saida+w,depois,k);w+=k;i+=m;}
        else{if(w+1>=sizeof saida){falha(p,"Substituição excede 511 bytes");return;}saida[w++]=s[i++];}
    }
    saida[w]=0;criar_cadeia(p,saida);
}
static void dois_data(char *s,unsigned n){s[0]=(char)('0'+n/10%10);s[1]=(char)('0'+n%10);}
static void data_hora_vm(p_processo *p){
    char s[20]="1970-01-01 00:00:00";
    if(p->em_teste){
        /* Mock de relógio é ms desde a época de teste, não hora real. */
        if(p->prov_relogio<0){falha(p,"Data de teste exige relogio não negativo");return;}
        unsigned seg=(unsigned)p->prov_relogio/1000u;
        dois_data(s+8,1+seg/86400u);dois_data(s+11,seg/3600u%24);dois_data(s+14,seg/60u%60);dois_data(s+17,seg%60);
    }else if(!p_data_hora(s)){falha(p,"Relógio RTC indisponível");return;}
    criar_cadeia(p,s);
}
static int ipc_hex_valor(char c){
    if(c>='0'&&c<='9')return c-'0';
    if(c>='a'&&c<='f')return c-'a'+10;
    if(c>='A'&&c<='F')return c-'A'+10;
    return -1;
}
static bool ipc_texto_seguro(const uint8_t *s,unsigned n){
    for(unsigned i=0;i<n;){
        unsigned c=s[i++];
        if(c<128){if(c<32&&c!='\n'&&c!='\r'&&c!='\t')return false;if(c==127)return false;continue;}
        unsigned k=c>=0xc2&&c<=0xdf?1:c>=0xe0&&c<=0xef?2:c>=0xf0&&c<=0xf4?3:0;
        if(!k||n-i<k)return false;
        unsigned b=s[i];if((c==0xe0&&b<0xa0)||(c==0xed&&b>=0xa0)||(c==0xf0&&b<0x90)||(c==0xf4&&b>=0x90))return false;
        while(k--)if((s[i++]&0xc0)!=0x80)return false;
    }
    return true;
}
static void ipc_resultado(p_processo *p,int32_t r){p->ipc_status=r;empilhar(p,r);}
static void ipc_enviar_vm(p_processo *p,bool hex){
    int32_t a,b;if(!retirar(p,&b)||!retirar(p,&a))return;const char *s=texto(p,b);if(!s)return;
    if(p->em_teste){ipc_resultado(p,-13);return;}
    unsigned n=(unsigned)comprimento(s);if(a<=0||!n){ipc_resultado(p,-22);return;}
    if(!hex){
        if(n>IPC_MENSAGEM_MAX||!ipc_texto_seguro((const uint8_t*)s,n)){ipc_resultado(p,-22);return;}
        ipc_resultado(p,p_ipc_enviar(p,(uint32_t)a,s,n));return;
    }
    if((n&1)||n>2u*IPC_MENSAGEM_MAX){ipc_resultado(p,-22);return;}
    uint8_t dados[IPC_MENSAGEM_MAX];for(unsigned i=0;i<n/2;i++){
        int x=ipc_hex_valor(s[2*i]),y=ipc_hex_valor(s[2*i+1]);
        if(x<0||y<0){ipc_resultado(p,-22);return;}dados[i]=(uint8_t)(x*16+y);
    }
    ipc_resultado(p,p_ipc_enviar(p,(uint32_t)a,dados,n/2));
}
static void ipc_receber_vm(p_processo *p,bool hex){
    uint8_t dados[IPC_MENSAGEM_MAX];uint32_t origem=0;char s[2*IPC_MENSAGEM_MAX+1];s[0]=0;
    int32_t n=p->em_teste?-13:p_ipc_receber(p,dados,sizeof dados,&origem);
    p->ipc_origem=0;p->ipc_status=n;
    if(n>0){
        if((unsigned)n>sizeof dados){p->ipc_status=-22;}
        else if(hex){static const char dig[]="0123456789abcdef";for(unsigned i=0;i<(unsigned)n;i++){s[2*i]=dig[dados[i]>>4];s[2*i+1]=dig[dados[i]&15];}s[2*(unsigned)n]=0;p->ipc_origem=origem;}
        else if(ipc_texto_seguro(dados,(unsigned)n)){memcpy(s,dados,(unsigned)n);s[n]=0;p->ipc_origem=origem;}
        else p->ipc_status=-22;
    }
    criar_cadeia(p,s);
}
static void json_falha(p_processo *p,int r){
    falha(p,r==P_JSON_INVALIDO?"JSON001: documento inválido":r==P_JSON_AUSENTE?"JSON002: campo ou índice ausente":
          r==P_JSON_TIPO?"JSON003: tipo de recipiente incompatível":r==P_JSON_DUPLICADO?"JSON004: chave ambígua duplicada":"JSON005: texto contém NUL ou excede limite");
}
static void json_vm(p_processo *p,p_operacao op){
    int32_t x,y=0;bool dois=op==P_JSON_EXISTE||op==P_JSON_OBTER||op==P_JSON_INDICE;
    if(dois&&!retirar(p,&y))return;
    if(!retirar(p,&x))return;
    const char *doc=texto(p,x);if(!doc)return;
    if(op==P_JSON_VALIDAR){empilhar(p,p_json_valido(doc)?1:0);return;}
    if(op==P_JSON_CONTAR){int r=p_json_tamanho(doc);if(r<0)json_falha(p,r);else empilhar(p,r);return;}
    char s[P_CADEIA_BYTES];int r;
    if(op==P_JSON_INDICE)r=y<0?P_JSON_AUSENTE:p_json_indice(doc,(unsigned)y,s,sizeof s);
    else {
        const char *chave=texto(p,y);if(!chave)return;
        r=p_json_campo(doc,chave,op==P_JSON_EXISTE?0:s,sizeof s);
    }
    if(op==P_JSON_EXISTE&&(r==P_JSON_AUSENTE||r==P_JSON_OK)){empilhar(p,r==P_JSON_OK?1:0);return;}
    if(r<0)json_falha(p,r);else criar_cadeia(p,s);
}
static void fs_util_vm(p_processo *p,p_operacao op){
    const char *raiz=p->codigo.total_unidades?p->codigo.unidades[p->codigo.total_unidades-1]:"";
    if(op==P_FS_LISTAR){
        char s[P_CADEIA_BYTES]="";
        if(!p->em_teste&&p_fs_listar(raiz,s,sizeof s)<0){falha(p,"Lista de arquivos P inválida ou acima de 511 bytes");return;}
        criar_cadeia(p,s);return;
    }
    int32_t a,b=0;bool dois=op!=P_FS_REMOVER;
    if(dois&&!retirar(p,&b))return;
    if(!retirar(p,&a))return;
    const char *nome=texto(p,a),*outro=dois?texto(p,b):0;if(!nome||(dois&&!outro))return;
    if(p->em_teste){empilhar(p,-13);return;}
    int32_t r=op==P_FS_REMOVER?p_fs_remover(raiz,nome):op==P_FS_RENOMEAR?p_fs_renomear(raiz,nome,outro):p_fs_anexar(raiz,nome,outro,(unsigned)comprimento(outro));
    empilhar(p,r);
}
static bool global_indice(p_processo *p,int32_t arg,unsigned *cel){
    if(arg<0||(unsigned)arg>=p->codigo.total_globais||(unsigned)arg>=P_GLOBAIS_MAX||!(p->globais_definidas&(1u<<(unsigned)arg))){
        falha(p,"GLO002: agregado global inválido");return false;}
    const p_debug_var *d=&p->codigo.globais[arg];unsigned n=d->n,col=p->codigo.global_colunas[arg];
    if(!(d->flags&(P_DEP_VETOR|P_DEP_REGISTRO))||!n||n>P_CELULAS||(col&&(col>n||n%col))){falha(p,"GLO002: dimensão global inválida");return false;}
    int32_t linha,cc=0;
    if(col&&!retirar(p,&cc))return false;
    if(!retirar(p,&linha))return false;
    if(linha<0||(unsigned)linha>=(col?n/col:n)||(col&&(cc<0||(unsigned)cc>=col))){
        falha(p,"Índice fora do vetor/matriz global");return false;}
    *cel=col?(unsigned)linha*col+(unsigned)cc:(unsigned)linha;return true;
}
static bool global_regiao(p_processo *p,unsigned g,int32_t off,unsigned n){
    if(g>=p->codigo.total_globais||g>=P_GLOBAIS_MAX||!(p->globais_definidas&(1u<<g))){
        falha(p,"GLO002: registro global inválido");return false;}
    const p_debug_var *d=&p->codigo.globais[g];
    if(!(d->flags&P_DEP_REGISTRO)||!n||n>P_CELULAS||d->n>P_CELULAS||n>d->n||off<0||(unsigned)off>d->n-n){
        falha(p,"GLO002: região de registro global inválida");return false;}
    return true;
}
void p_passo(p_processo *p){
    if(p->entrada_pendente){entrada_atualizar(p);return;}
    if(p->rede_pendente){rede_atualizar_p(p);return;}
    if(p->dormindo){if((int32_t)(p_tempo_pulsos()-p->acordar)<0)return;p->dormindo=false;if(p->info.depuracao_pausada)return;}
    if(p->info.passos++>=P_PASSOS_MAX||p->pc>=p->codigo.tamanho){falha(p,"Limite de execução");return;}
    p_instrucao i=p->codigo.instrucoes[p->pc++];int32_t a,b;char buf[12];unsigned cel;
    int32_t *v=quadro(p)->locais;
    pm_contexto ctx={v,p->pilha,&p->sp,&p->pc,quadro(p)->base,p->codigo.tamanho};
    int basico=p_vm_basico(&ctx,i.op,i.arg);
    if(basico!=PMB_NAO_TRATADO){
        if(basico!=PMB_OK)falha(p,basico==PMB_CHEIA?"Pilha de valores cheia":basico==PMB_VAZIA?"Pilha de valores vazia":basico==PMB_LOCAL?"Local inválido":basico==PMB_SALTO?"Salto inválido":basico==PMB_VETOR?"Vetor inválido":"Estado da VM inválido");
        return;
    }
    switch(i.op){
        case P_MODELO_RELATORIO:
            if(i.arg<0||(unsigned)i.arg>=p->codigo.total_modelos){falha(p,"Relatório de modelo inválido");return;}
            p_prefixo(p);brsh_escrever("MODELO [VERIFICADO NA COMPILACAO]: ");brsh_escrever(p->codigo.modelos[i.arg].nome);
            brsh_escrever(" | ");brsh_numero(p->codigo.modelos[i.arg].alcancaveis);brsh_escrever("/");brsh_numero(p->codigo.modelos[i.arg].total);brsh_linha(" estados");return;
        case P_TESTE_INICIO:teste_iniciar(p,(unsigned)i.arg);return;
        case P_TESTE_FIM:teste_finalizar(p,(unsigned)i.arg);return;
        case P_TESTE_RESUMO:teste_resumo(p);return;
        case P_PROVER:teste_prover(p,(unsigned)i.arg);return;
        case P_AFIRMAR:teste_afirmar(p,i.arg!=0);return;
        case P_GUARDA_REFINAMENTO:
            if(retirar(p,&a)){
                if(i.arg<0||(unsigned)i.arg>=p->codigo.total_refinamentos){falha(p,"Refinamento inválido");return;}
                if(a<p->codigo.refinamentos[i.arg].min||a>p->codigo.refinamentos[i.arg].max){falha(p,"REF001: valor fora do intervalo refinado");return;}
                empilhar(p,a);
            }
            return;
        case P_LER_GLOBAL:
            if(i.arg<0||(unsigned)i.arg>=p->codigo.total_globais||(unsigned)i.arg>=P_GLOBAIS_MAX||!(p->globais_definidas&(1u<<(unsigned)i.arg))){falha(p,"GLO002: global ainda não inicializada ou inválida");return;}
            if(p->codigo.globais[i.arg].flags&(P_DEP_VETOR|P_DEP_REGISTRO)){falha(p,"GLO002: use índice global");return;}
            empilhar(p,p->globais[i.arg]);return;
        case P_GUARDAR_GLOBAL:{
            if(i.arg<0||(unsigned)i.arg>=p->codigo.total_globais||(unsigned)i.arg>=P_GLOBAIS_MAX){falha(p,"GLO002: global inválida");return;}
            uint32_t bit=1u<<(unsigned)i.arg;
            if((p->globais_definidas&bit)&&(p->codigo.globais[i.arg].flags&P_DEP_CONST)){falha(p,"GLO002: global constante");return;}
            if(p->codigo.globais[i.arg].flags&(P_DEP_VETOR|P_DEP_REGISTRO)){falha(p,"GLO002: use índice global");return;}
            if(retirar(p,&a)){p->globais[i.arg]=a;p->globais_definidas|=bit;}return;
        }
        case P_LER_REF:if(ref_celula(p,i.arg,&cel))empilhar(p,v[cel]);return;
        case P_GUARDAR_REF:if(retirar(p,&a)&&ref_celula(p,i.arg,&cel))v[cel]=a;return;
        case P_ZERAR_GLOBAL:{
            if(i.arg<0||(unsigned)i.arg>=p->codigo.total_globais||(unsigned)i.arg>=P_GLOBAIS_MAX){falha(p,"GLO002: agregado global inválido");return;}
            unsigned bit=1u<<(unsigned)i.arg;const p_debug_var *d=&p->codigo.globais[i.arg];
            if((p->globais_definidas&bit)||!(d->flags&(P_DEP_VETOR|P_DEP_REGISTRO))||!d->n||d->n>P_CELULAS){falha(p,"GLO002: inicialização global inválida");return;}
            memset(p->globais_ag[i.arg],0,sizeof p->globais_ag[i.arg]);p->globais_definidas|=bit;return;
        }
        case P_LER_GLOBAL_INDICE:
            if(global_indice(p,i.arg,&cel))empilhar(p,p->globais_ag[i.arg][cel]);
            return;
        case P_GUARDAR_GLOBAL_INDICE:
            if(retirar(p,&a)&&global_indice(p,i.arg,&cel)){
                if(p->codigo.globais[i.arg].flags&P_DEP_CONST){falha(p,"GLO002: global constante");return;}
                p->globais_ag[i.arg][cel]=a;
            }return;
        case P_LER_CONSOLE:entrada_iniciar(p,(uint32_t)i.arg&255u,(uint32_t)i.arg>>8);return;
        case P_LER_CONSOLE_VETOR:if(retirar(p,&a)&&vetor(p,i.arg&0xffff,a,&cel))entrada_iniciar(p,cel,(uint32_t)i.arg>>16);return;
        case P_LER_CONSOLE_MATRIZ:if(retirar(p,&b)&&retirar(p,&a)&&matriz(p,(uint32_t)i.arg&0xffffffu,a,b,&cel))entrada_iniciar(p,cel,(uint32_t)i.arg>>24);return;
        case P_INDICE_LIMITE:if(retirar(p,&a)){if(a<0||a>=i.arg)falha(p,"Índice fora do vetor");else empilhar(p,a);}return;
        case P_EMPILHAR_GLOBAL_REGISTRO:{
            unsigned g=(unsigned)i.arg>>8,n=(unsigned)i.arg&255u;
            if(retirar(p,&a)&&global_regiao(p,g,a,n)){
                if(n>P_PILHA-p->sp){falha(p,"Argumento de registro global excede pilha");return;}
                memcpy(p->pilha+p->sp,p->globais_ag[g]+a,n*sizeof(int32_t));p->sp+=n;
            }return;
        }
        case P_GUARDAR_GLOBAL_REGISTRO:{
            unsigned g=(unsigned)i.arg>>8,n=(unsigned)i.arg&255u;
            if(!n||n>P_CELULAS||p->sp-quadro(p)->base<=n){falha(p,"Resultado de registro global inválido");return;}
            unsigned pos=p->sp-n-1;a=p->pilha[pos];
            if(!global_regiao(p,g,a,n))return;
            if(p->codigo.globais[g].flags&P_DEP_CONST){falha(p,"GLO002: registro global constante");return;}
            memcpy(p->globais_ag[g]+a,p->pilha+pos+1,n*sizeof(int32_t));p->sp=pos;return;
        }
        case P_EMPILHAR_REGISTRO:
            if(retirar(p,&a)){
                if(a<0||i.arg<=0||i.arg>P_CELULAS||a>P_CELULAS-i.arg||(unsigned)i.arg>P_PILHA-p->sp){falha(p,"Argumento de registro inválido");return;}
                memcpy(p->pilha+p->sp,v+a,(unsigned)i.arg*sizeof *v);p->sp+=(unsigned)i.arg;
            }return;
        case P_GUARDAR_REGISTRO:{
            unsigned n=(unsigned)i.arg;
            if(i.arg<=0||n>P_CELULAS||p->sp-quadro(p)->base<=n){falha(p,"Resultado de registro inválido");return;}
            unsigned pos=p->sp-n-1;a=p->pilha[pos];
            if(a<0||a>P_CELULAS-i.arg){falha(p,"Destino de registro inválido");return;}
            memcpy(v+a,p->pilha+pos+1,n*sizeof *v);p->sp=pos;return;
        }
        case P_RETORNAR_REGISTRO:{
            unsigned n=(unsigned)i.arg,base=quadro(p)->base,retorno=quadro(p)->retorno;
            if(!p->profundidade||i.arg<=0||n>P_CELULAS||n>p->sp-base||n>P_PILHA-base){falha(p,"Retorno de registro inválido");return;}
            memmove(p->pilha+base,p->pilha+p->sp-n,n*sizeof *v);p->sp=base+n;p->profundidade--;
            salto(p,(int32_t)retorno);return;
        }
        case P_FALHA_RETORNO:falha(p,"Função de registro terminou sem retorno");return;
        case P_FALHA_RETORNO_REFINADO:falha(p,"REF001: função refinada terminou sem retorno");return;
        case P_COPIAR_REGISTRO:
            if(retirar(p,&b)&&retirar(p,&a)){
                if(a<0||b<0||i.arg<=0||i.arg>P_CELULAS||a>P_CELULAS-i.arg||b>P_CELULAS-i.arg){falha(p,"Cópia de registro inválida");return;}
                memmove(v+a,v+b,(unsigned)i.arg*sizeof *v);
            }return;
        case P_LER_VETOR:if(retirar(p,&a)&&vetor(p,i.arg,a,&cel))empilhar(p,v[cel]);return;
        case P_GUARDAR_VETOR:if(retirar(p,&b)&&retirar(p,&a)&&vetor(p,i.arg,a,&cel))v[cel]=b;return;
        case P_LER_MATRIZ:if(retirar(p,&b)&&retirar(p,&a)&&matriz(p,(uint32_t)i.arg,a,b,&cel))empilhar(p,v[cel]);return;
        case P_GUARDAR_MATRIZ:{int32_t valor;if(retirar(p,&valor)&&retirar(p,&b)&&retirar(p,&a)&&matriz(p,(uint32_t)i.arg,a,b,&cel))v[cel]=valor;return;}

        case P_FS_LER:
        case P_FS_EXISTE: {
            if(!retirar(p,&a))return;
            if(p->em_teste){empilhar(p,i.op==P_FS_EXISTE?!!(p->provedores&P_EFX_FS):p->prov_fs);return;}
            const char *nome=texto(p,a);if(!nome)return;
            const char *raiz=p->codigo.total_unidades?p->codigo.unidades[p->codigo.total_unidades-1]:"";
            if(i.op==P_FS_EXISTE){int32_t n=p_fs_existe(raiz,nome);if(n<0)falha(p,"Consulta de arquivo P recusada");else empilhar(p,n);return;}
            char dados[P_CADEIA_BYTES];int32_t n=p_fs_ler(raiz,nome,dados,sizeof dados);
            if(n<0){falha(p,"Leitura de arquivo P recusada ou indisponível");return;}
            criar_cadeia(p,dados);return;
        }
        case P_FS_ESCREVER: {
            if(!retirar(p,&b)||!retirar(p,&a))return;
            if(p->em_teste){empilhar(p,0);return;}
            const char *nome=texto(p,a),*dados=texto(p,b);if(!nome||!dados)return;
            const char *raiz=p->codigo.total_unidades?p->codigo.unidades[p->codigo.total_unidades-1]:"";
            int32_t n=p_fs_escrever(raiz,nome,dados,(unsigned)comprimento(dados));
            if(n<0)falha(p,"Gravação de arquivo P recusada; dados anteriores preservados");
            else empilhar(p,0);
            return;
        }
        case P_NEGAR:if(retirar(p,&a))alu_aplicar(p,i.op,a,0,i.arg!=0);return;
        case P_NAO:if(retirar(p,&a))alu_aplicar(p,i.op,a,0,false);return;
        case P_BOOL:if(retirar(p,&a))alu_aplicar(p,i.op,a,0,false);return;
        case P_CHAMAR:chamar(p,i.arg);return;
        case P_HTTP_GET:case P_HTTP_TRECHO:
            if(retirar(p,&a)){
                if(p->em_teste){empilhar(p,p->prov_rede);return;}
                const char *endereco=texto(p,a);if(!endereco)return;
                int32_t r=p_http_iniciar(p->info.pid,endereco);
                if(r<0){rede_erro(p,r);return;}
                p->rede_pendente=true;p->rede_trecho=i.op==P_HTTP_TRECHO;
            }
            return;
        case P_AGORA:empilhar(p,p->em_teste?p->prov_relogio:(int32_t)(p_tempo_pulsos()*10u));return;
        case P_DATA_HORA:data_hora_vm(p);return;
        case P_IPC_PUBLICAR:case P_IPC_LOCALIZAR:
            if(retirar(p,&a)){
                const char *s=texto(p,a);if(!s)return;unsigned n=(unsigned)comprimento(s);
                ipc_resultado(p,p->em_teste?-13:i.op==P_IPC_PUBLICAR?p_ipc_publicar(p,s,n):p_ipc_localizar(p,s,n));
            }return;
        case P_IPC_ENVIAR:case P_IPC_ENVIAR_HEX:ipc_enviar_vm(p,i.op==P_IPC_ENVIAR_HEX);return;
        case P_IPC_RECEBER:case P_IPC_RECEBER_HEX:ipc_receber_vm(p,i.op==P_IPC_RECEBER_HEX);return;
        case P_IPC_STATUS:empilhar(p,p->ipc_status);return;
        case P_IPC_ORIGEM:empilhar(p,(int32_t)p->ipc_origem);return;
        case P_IPC_FECHAR:ipc_resultado(p,p->em_teste?-13:p_ipc_fechar(p));return;
        case P_JSON_VALIDAR:case P_JSON_CONTAR:case P_JSON_EXISTE:case P_JSON_OBTER:case P_JSON_INDICE:json_vm(p,i.op);return;
        case P_FS_LISTAR:case P_FS_REMOVER:case P_FS_RENOMEAR:case P_FS_ANEXAR:fs_util_vm(p,i.op);return;
        case P_FS_TAMANHO:case P_FS_TRECHO:{
            int32_t off=0,max=0;
            if(i.op==P_FS_TRECHO&&(!retirar(p,&max)||!retirar(p,&off)))return;
            if(!retirar(p,&a))return;
            const char *nome=texto(p,a);if(!nome)return;
            const char *raiz=p->codigo.total_unidades?p->codigo.unidades[p->codigo.total_unidades-1]:"";
            const char *mock=p->em_teste&&(p->provedores&P_EFX_FS)?texto(p,p->prov_fs):0;
            if(i.op==P_FS_TAMANHO){empilhar(p,p->em_teste?(mock?(int32_t)comprimento(mock):-2):p_fs_tamanho(raiz,nome));return;}
            char dados[P_CADEIA_BYTES];int32_t n=-22;
            if(off>=0&&max>=0&&(unsigned)max<P_CADEIA_BYTES){
                if(p->em_teste)n=mock?p_fs_texto_trecho(mock,(unsigned)comprimento(mock),(unsigned)off,(unsigned)max,dados,sizeof dados):-2;
                else n=p_fs_ler_trecho(raiz,nome,(unsigned)off,(unsigned)max,dados,sizeof dados);
            }
            if(n<0){falha(p,"Trecho de arquivo P inválido ou indisponível");return;}
            criar_cadeia(p,dados);return;
        }
        case P_ESPERAR:
            if(retirar(p,&a)){
                if(a<0||a>600000){falha(p,"esperar exige 0 a 600000 ms");return;}
                if(a&&!p->em_teste){p->acordar=p_tempo_pulsos()+((uint32_t)a+9u)/10u;p->dormindo=true;}
                empilhar(p,0);
            }
            return;
        case P_ALEATORIO:{
            if(p->em_teste){empilhar(p,p->prov_aleatorio);return;}
            uint32_t x=p->aleatorio;if(!x)x=(p_tempo_pulsos()+p->info.pid*0x9e3779b9u)^0x6d2b79f5u;
            if(!x)x=1;
            x^=x<<13;x^=x>>17;x^=x<<5;p->aleatorio=x;empilhar(p,(int32_t)(x&0x7fffffffu));return;
        }
        case P_REAL_CONVERTER:if(retirar(p,&a)){if(!p_real_de_inteiro(a,&b))falha(p,"Real fora do limite");else empilhar(p,b);}return;
        case P_REAL_TEXTO:case P_EXIBIR_REAL:if(retirar(p,&a)){char t[20];p_real_texto(a,t);if(i.op==P_REAL_TEXTO)criar_cadeia(p,t);else brsh_escrever(t);}return;
        case P_REAL_RAIZ:if(retirar(p,&a)){if(!p_real_raiz(a,&b))falha(p,"Raiz real inválida");else empilhar(p,b);}return;
        case P_REAL_POTENCIA:{int32_t res;if(retirar(p,&b)&&retirar(p,&a)){if(!p_real_potencia(a,b,&res))falha(p,"Potência real inválida ou fora do limite");else empilhar(p,res);}return;}
        case P_REAL_ARREDONDAR:if(retirar(p,&a))empilhar(p,p_real_arredondar(a));return;
        case P_EXIBIR:if(retirar(p,&a)){inteiro_texto(a,buf);brsh_escrever(buf);}return;
        case P_EXIBIR_TEXTO:if(retirar(p,&a)){const char *s=texto(p,a);if(s)brsh_escrever(s);}return;
        case P_RETORNAR:retornar(p);return;
        case P_TEXTO_INT:
        case P_TEXTO_REAL:
            if(retirar(p,&a)){const char *s=texto(p,a);int32_t v0;if(!s)return;
                bool ok=i.op==P_TEXTO_INT?entrada_inteiro(s,&v0):p_real_ler(s,&v0);
                if(!ok)falha(p,"Conversão de cadeia inválida ou fora do limite");else empilhar(p,v0);
            }return;
        case P_TEXTO_CONTEM:
            if(retirar(p,&b)&&retirar(p,&a)){const char *s=texto(p,a),*t=texto(p,b);if(s&&t)empilhar(p,texto_contem(s,t));}return;
        case P_TEXTO_CARACTERES:
            if(retirar(p,&a)){const char *s=texto(p,a);unsigned n;if(s&&texto_marcas(p,s,0,&n))empilhar(p,(int32_t)n);}return;
        case P_TEXTO_TRECHO:{
            int32_t qtd;if(retirar(p,&qtd)&&retirar(p,&b)&&retirar(p,&a)){
                const char *s=texto(p,a);unsigned marcas[P_CADEIA_BYTES],n;if(!s||!texto_marcas(p,s,marcas,&n))return;
                if(b<0||qtd<0||(unsigned)b>n||(unsigned)qtd>n-(unsigned)b){falha(p,"Trecho de texto fora do limite");return;}
                unsigned inicio=marcas[b],fim=marcas[(unsigned)b+(unsigned)qtd];char dados[P_CADEIA_BYTES];memcpy(dados,s+inicio,fim-inicio);dados[fim-inicio]=0;criar_cadeia(p,dados);
            }return;
        }
        case P_TEXTO_MAIUSC:case P_TEXTO_MINUSC:
            if(retirar(p,&a)){const char *s=texto(p,a);if(!s)return;char dados[P_CADEIA_BYTES];unsigned n=(unsigned)comprimento(s);
                if(n>=sizeof dados){falha(p,"Cadeia excede 511 bytes");return;}
                unsigned val;if(!texto_marcas(p,s,0,&val))return;
                for(unsigned j=0;j<n;){
                    unsigned k=utf8_passo(s+j,n-j);uint8_t ch=(uint8_t)s[j];memcpy(dados+j,s+j,k);
                    if(k==1){
                        if(i.op==P_TEXTO_MAIUSC&&ch>='a'&&ch<='z')dados[j]=(char)(ch-32);
                        else if(i.op==P_TEXTO_MINUSC&&ch>='A'&&ch<='Z')dados[j]=(char)(ch+32);
                    }else if(k==2&&ch==0xc3){
                        uint8_t c=(uint8_t)s[j+1];
                        if(i.op==P_TEXTO_MAIUSC&&c>=0xa0&&c<=0xbe&&c!=0xb7)dados[j+1]=(char)(c-32);
                        else if(i.op==P_TEXTO_MINUSC&&c>=0x80&&c<=0x9e&&c!=0x97)dados[j+1]=(char)(c+32);
                    }
                    j+=k;
                }
                dados[n]=0;criar_cadeia(p,dados);
            }return;
        case P_TEXTO_TROCAR:{
            int32_t d;if(retirar(p,&d)&&retirar(p,&b)&&retirar(p,&a)){const char *s=texto(p,a),*t=texto(p,b),*u=texto(p,d);if(s&&t&&u)texto_trocar(p,s,t,u);}return;
        }
        case P_TEXTO_APARAR:
            if(retirar(p,&a)){
                const char *s=texto(p,a);if(!s)return;unsigned v;
                if(!texto_marcas(p,s,0,&v))return;
                unsigned ini=0,fim=(unsigned)comprimento(s);while(ini<fim&&texto_branco(s[ini]))ini++;while(fim>ini&&texto_branco(s[fim-1]))fim--;
                char dados[P_CADEIA_BYTES];memcpy(dados,s+ini,fim-ini);dados[fim-ini]=0;criar_cadeia(p,dados);
            }return;
        case P_TEXTO_COMECA:case P_TEXTO_TERMINA:
            if(retirar(p,&b)&&retirar(p,&a)){
                const char *s=texto(p,a),*t=texto(p,b);unsigned v;
                if(!s||!t||!texto_marcas(p,s,0,&v)||!texto_marcas(p,t,0,&v))return;
                unsigned n=(unsigned)comprimento(s),m=(unsigned)comprimento(t);
                empilhar(p,m<=n&&texto_igual_n(s+(i.op==P_TEXTO_TERMINA&&m<=n?n-m:0),t,m));
            }return;
        case P_TEXTO_REPETIR:
            if(retirar(p,&b)&&retirar(p,&a)){
                const char *s=texto(p,a);unsigned v;if(!s||!texto_marcas(p,s,0,&v))return;
                unsigned n=(unsigned)comprimento(s);
                if(b<0||(n&&(unsigned)b>(P_CADEIA_BYTES-1)/n)){falha(p,"Repetição de texto fora do limite");return;}
                if(!n||!b){criar_cadeia(p,"");return;}
                char dados[P_CADEIA_BYTES];for(unsigned j=0;j<(unsigned)b;j++)memcpy(dados+j*n,s,n);
                dados[(unsigned)b*n]=0;criar_cadeia(p,dados);
            }return;
        case P_TEXTO_PARTES:case P_TEXTO_PARTE:{
            int32_t ind=0;if(i.op==P_TEXTO_PARTE&&!retirar(p,&ind))return;
            if(retirar(p,&b)&&retirar(p,&a)){const char *s=texto(p,a),*t=texto(p,b);if(s&&t)texto_particionar(p,s,t,ind,i.op==P_TEXTO_PARTES);}return;
        }
        case P_COR_RGB:{
            int32_t c;if(retirar(p,&c)&&retirar(p,&b)&&retirar(p,&a)){
                if(a<0||a>255||b<0||b>255||c<0||c>255){falha(p,"cor_rgb exige componentes entre 0 e 255");return;}
                empilhar(p,(int32_t)(((uint32_t)a<<16)|((uint32_t)b<<8)|(uint32_t)c));
            }return;
        }
        case P_GRAF_ABRIR:empilhar(p,p->em_teste?-13:p_grafico_abrir(p->info.pid));return;
        case P_GRAF_APRES:empilhar(p,p->em_teste?-13:p_grafico_apresentar(p->info.pid));return;
        case P_GRAF_TECLA:empilhar(p,p->em_teste?-13:p_grafico_tecla(p->info.pid));return;
        case P_GRAF_FECHAR:empilhar(p,p->em_teste?-13:p_grafico_fechar(p->info.pid));return;
        case P_GRAF_CLIQUE:empilhar(p,p->em_teste?-13:p_grafico_clique(p->info.pid));return;
        case P_GRAF_PONTEIRO:empilhar(p,p->em_teste?-13:p_grafico_ponteiro(p->info.pid));return;
        case P_GRAF_LIMPAR:
            if(retirar(p,&a))empilhar(p,p->em_teste?-13:p_grafico_retangulo(p->info.pid,0,0,320,200,a));
            return;
        case P_GRAF_LINHA:{
            int32_t fx,fy,cor;if(retirar(p,&cor)&&retirar(p,&fy)&&retirar(p,&fx)&&retirar(p,&b)&&retirar(p,&a))
                empilhar(p,p->em_teste?-13:p_grafico_linha(p->info.pid,a,b,fx,fy,cor));
            return;
        }
        case P_GRAF_CIRCULO:{
            int32_t raio,cor;if(retirar(p,&cor)&&retirar(p,&raio)&&retirar(p,&b)&&retirar(p,&a))
                empilhar(p,p->em_teste?-13:p_grafico_circulo(p->info.pid,a,b,raio,cor));
            return;
        }
        case P_GRAF_RET:{
            int32_t l,alt,cor;
            if(retirar(p,&cor)&&retirar(p,&alt)&&retirar(p,&l)&&retirar(p,&b)&&retirar(p,&a))
                empilhar(p,p->em_teste?-13:p_grafico_retangulo(p->info.pid,a,b,l,alt,cor));
            return;
        }
        case P_GRAF_TEXTO:{
            int32_t cor,txt;
            if(retirar(p,&txt)&&retirar(p,&cor)&&retirar(p,&b)&&retirar(p,&a)){
                const char *s=texto(p,txt);if(!s)return;
                empilhar(p,p->em_teste?-13:p_grafico_texto(p->info.pid,a,b,cor,s));
            }return;
        }
        case P_TAMANHO_TEXTO:if(retirar(p,&a)){const char *s=texto(p,a);if(s)empilhar(p,(int32_t)comprimento(s));}return;
        case P_INTEIRO_TEXTO:if(retirar(p,&a)){inteiro_texto(a,buf);criar_cadeia(p,buf);}return;
        case P_ABSOLUTO:if(retirar(p,&a))alu_aplicar(p,i.op,a,0,false);return;
        case P_JUNTAR:if(retirar(p,&b)&&retirar(p,&a))juntar(p,a,b);return;
        case P_ARG_CONTAR:empilhar(p,p->em_teste?0:(int32_t)p->argumentos.n);return;
        case P_ARG_OBTER:if(retirar(p,&a)){
            if(a<0||(unsigned)a>(p->em_teste?0:p->argumentos.n)){falha(p,"Índice de argumento inválido");return;}
            criar_cadeia(p,p->em_teste?"":a==0?p->info.nome:p->argumentos.itens[(unsigned)a-1]);
        }return;
        case P_AMBIENTE:if(retirar(p,&a)){if(p->em_teste){empilhar(p,0);return;}const char *n=texto(p,a);if(n){const char *v=ambiente_obter(&p->ambiente,n);criar_cadeia(p,v?v:"");}}return;
        default:break;
    }
    if(!retirar(p,&b)||!retirar(p,&a))return;
    if(i.arg&&(i.op>=P_SOMAR&&i.op<=P_RESTO)){
        int32_t res;
        if((!(i.arg&P_REAL_ESQ)&&!p_real_de_inteiro(a,&a))||(!(i.arg&P_REAL_DIR)&&!p_real_de_inteiro(b,&b))){falha(p,"Real fora do limite");return;}
        char op=i.op==P_SOMAR?'+':i.op==P_SUBTRAIR?'-':i.op==P_MULTIPLICAR?'*':i.op==P_DIVIDIR?'/':'%';
        if(!p_real_calcular(op,a,b,&res))falha(p,b==0&&op=='/'?"Divisão por zero":"Real fora do limite ou operação inválida");
        else empilhar(p,res);
        return;
    }
    if(i.arg&&i.op>=P_IGUAL&&i.op<=P_MAIOR_IGUAL){
        int32_t res;
        if(p_alu_comparar_misto(i.op,a,b,i.arg,&res)!=PA_OK)falha(p,"Instrução inválida");
        else empilhar(p,res);
        return;
    }
    if(i.op==P_TEXTO_IGUAL||i.op==P_TEXTO_DIFERENTE){
        const char *x=texto(p,a),*y=texto(p,b);
        if(!x||!y)return;
        bool iguais=!strcmp(x,y);
        empilhar(p,i.op==P_TEXTO_IGUAL?iguais:!iguais);return;
    }
    alu_aplicar(p,i.op,a,b,false);
}
