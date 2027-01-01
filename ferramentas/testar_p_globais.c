#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "p_interno.h"
size_t comprimento(const char *s){return strlen(s);}
void copiar_texto(char *d,const char *s,size_t cap){if(!cap)return;size_t n=strlen(s);if(n>=cap)n=cap-1;memcpy(d,s,n);d[n]=0;}
bool iguais_sem_caixa(const char *a,const char *b){return strcmp(a,b)==0;}
void brsh_escrever(const char *s){fputs(s,stdout);}
void brsh_linha(const char *s){puts(s);}
void brsh_numero(uint32_t n){printf("%u",n);}
void inteiro_texto(int32_t n,char *s){snprintf(s,12,"%d",n);}
static p_processo p;
static void rodar(const char *s,int32_t retorno){
    memset(&p,0,sizeof p);assert(p_compilar(&p.codigo,s));
    p.pc=p.codigo.entrada;p.info.estado=PROG_EXECUTANDO;
    while(p.info.estado==PROG_EXECUTANDO)p_passo(&p);
    assert(p.info.estado==PROG_FINALIZADO&&p.info.retorno==retorno);
}
static void rejeitar(const char *s,const char *codigo){
    p_diagnostico d;memset(&p,0,sizeof p);
    assert(!p_compilar_detalhado(&p.codigo,s,&d,false));
    if(codigo)assert(strstr(d.mensagem,codigo));
}
int main(void){
    rodar("inteiro contador=40;funcao inteiro inc() efeitos estado{contador+=1;retorne contador;}inicio(){inc();retorne inc();}",42);
    rodar("inteiro x=40;inteiro y=x+2;funcao inteiro xlocal(inteiro x) efeitos nenhum{retorne x;}inicio(){inteiro x=3;retorne y+xlocal(x)-3;}",42);
    rodar("funcao inteiro f() efeitos estado{retorne x;}inteiro x=42;inicio(){retorne f();}",42);
    rodar("real r=1.5;logico b=verdadeiro;constante inteiro x=42;cadeia m=\"fu\"+\"rya\";inicio(){se(r==1.5&&b&&m==\"furya\"){retorne x;}retorne 0;}",42);
    rodar("inteiro{1..42} x=1;funcao vazio mudar() efeitos estado{x=42;}inicio(){mudar();retorne x;}",42);
    rodar("cadeia m=\"ori\"+\"ginal\";inteiro x=42;blood test alterar{x=2;m=\"outro\";cadeia t;para(inteiro i=0;i<200;i++){t=inteiro_para_cadeia(i);}afirmar(m==\"outro\");}blood test isolado{afirmar(x==42&&m==\"original\");}inicio(){se(m==\"original\"){retorne x;}retorne 0;}",42);
    rodar("cadeia s=\"a\";funcao vazio f() efeitos estado{juntar(s,\"b\");}inicio(){f();se(s==\"ab\"){retorne 42;}retorne 0;}",42);
    rejeitar("inteiro x=1;inteiro x=2;inicio(){}","GLO001");
    rejeitar("inteiro x=y;inteiro y=2;inicio(){}",0);
    rejeitar("inteiro x=valor_absoluto(1);inicio(){}","GLO003");
    rejeitar("inteiro x=1;funcao inteiro f() efeitos nenhum{retorne x;}inicio(){}","EFX001");
    rejeitar("inteiro x=1;funcao vazio f() efeitos nenhum{x=2;}inicio(){}","EFX001");
    rejeitar("constante inteiro x=1;inicio(){x=2;}",0);
    rejeitar("inteiro x=1;funcao vazio f() efeitos estado{inteiro* p=&x;}inicio(){}","PTR002");
    rejeitar("inteiro x=1;inicio(){inteiro y=mover x;}","OWN003");
    rejeitar("inteiro x=1;inicio(){ler(x);}",0);
    rejeitar("inteiro x=1;inicio(){para(x=0;x<2;x++){}}",0);
    rejeitar("inteiro x=1;registro x{inteiro y;}inicio(){}",0);
    memset(&p,0,sizeof p);p.codigo.tamanho=1;p.codigo.total_globais=1;p.codigo.instrucoes[0]=(p_instrucao){.op=P_LER_GLOBAL,.arg=0};
    p.info.estado=PROG_EXECUTANDO;p_passo(&p);assert(p.info.estado==PROG_FALHOU);
    const p_unidade u[]={{"/util.lp","funcao inteiro ler_global() efeitos estado{retorne x;}"},{"/main.lp","usar \"util.lp\";inteiro x=42;inicio(){retorne ler_global();}"}};
    memset(&p,0,sizeof p);assert(p_compilar_unidades(&p.codigo,u,2,0,false,true));p.pc=p.codigo.entrada;p.info.estado=PROG_EXECUTANDO;
    while(p.info.estado==PROG_EXECUTANDO)p_passo(&p);
    assert(p.info.retorno==42&&p.info.estado==PROG_FINALIZADO);
    const p_unidade mods[]={
        {"/base.lp","constante inteiro base=40;cadeia texto_base=\"fu\";"},
        {"/util.lp","usar \"base.lp\";inteiro contador=base+1;funcao inteiro avancar() efeitos estado{contador+=1;retorne contador;}"},
        {"/main.lp","usar \"util.lp\";cadeia nome=texto_base+\"rya\";inicio(){se(nome==\"furya\"){retorne avancar();}retorne 0;}"}
    };
    memset(&p,0,sizeof p);assert(p_compilar_unidades(&p.codigo,mods,3,0,false,true));
    p.pc=p.codigo.entrada;p.info.estado=PROG_EXECUTANDO;
    while(p.info.estado==PROG_EXECUTANDO)p_passo(&p);
    assert(p.info.retorno==42&&p.info.estado==PROG_FINALIZADO);
    const p_unidade erro_mod[]={{"/util.lp","\ninteiro x=y;"},{"/main.lp","usar \"util.lp\";inteiro y=2;inicio(){}"}};
    p_diagnostico d;assert(!p_compilar_unidades(&p.codigo,erro_mod,2,&d,false,true));
    assert(!strcmp(d.arquivo,"/util.lp")&&d.linha==2);
    const p_unidade dup[]={{"/util.lp","inteiro x=1;"},{"/main.lp","usar \"util.lp\";inteiro x=2;inicio(){}"}};
    assert(!p_compilar_unidades(&p.codigo,dup,2,&d,false,true)&&strstr(d.mensagem,"GLO001"));
    static p_processo outro;
    memset(&p,0,sizeof p);memset(&outro,0,sizeof outro);
    const char *fonte="inteiro x=40;inicio(){x+=1;x+=1;retorne x;}";
    assert(p_compilar(&p.codigo,fonte)&&p_compilar(&outro.codigo,fonte));
    p.pc=p.codigo.entrada;outro.pc=outro.codigo.entrada;p.info.estado=outro.info.estado=PROG_EXECUTANDO;
    while(p.info.estado==PROG_EXECUTANDO||outro.info.estado==PROG_EXECUTANDO){
        if(p.info.estado==PROG_EXECUTANDO)p_passo(&p);
        if(outro.info.estado==PROG_EXECUTANDO)p_passo(&outro);
    }
    assert(p.info.retorno==42&&outro.info.retorno==42);
    puts("OK P globais: inicialização ordenada, tipos, refinamento, sombra, função/módulo, efeito estado, GC, testes isolados e erros.");
}
