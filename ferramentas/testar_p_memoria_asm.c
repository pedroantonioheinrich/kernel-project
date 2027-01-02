/* Oráculo C exclusivo de teste; reproduz os limites da VM com aritmética
 * independente e sentinelas de saída/guardas. Ambas as ABIs. */
#include "p_memoria.h"
#ifdef P_TESTE_I386
static __attribute__((noreturn)) void sair_teste(int c){__asm__ volatile("int $0x80"::"a"(1),"b"(c):"memory");__builtin_unreachable();}
#define assert(x) do{if(!(x))sair_teste((__LINE__%200)+1);}while(0)
#define puts(...) ((void)0)
#else
#include <assert.h>
#include <stdio.h>
#endif
static pm_u32 rng=0xc94f1a71;
static pm_u32 aleatorio(void){rng=rng*1664525u+1013904223u;return rng;}
static int ref_vetor(pm_u32 arg,pm_i32 i,pm_u32 *v){
    pm_u32 base=arg>>8,n=arg&255;
    if(!n||base>=PM_CELULAS||n>PM_CELULAS-base)return 0;
    if(i<0||(pm_u32)i>=n)return -1;
    *v=base+(pm_u32)i;return 1;
}
static int ref_matriz(pm_u32 arg,pm_i32 i,pm_i32 j,pm_u32 *v){
    pm_u32 base=(arg>>16)&255,l=(arg>>8)&255,c=arg&255;
    if(!l||!c||base>=PM_CELULAS||l*c>PM_CELULAS-base)return 0;
    if(i<0||j<0||(pm_u32)i>=l||(pm_u32)j>=c)return -1;
    *v=base+(pm_u32)i*c+(pm_u32)j;return 1;
}
static int ref_referencia(const pm_i32 *locais,pm_u32 arg,pm_u32 *v){
    pm_u32 b=arg>>8,n=arg&255;
    if(n<1||n>2||b>=PM_CELULAS)return 0;
    while(n--){pm_i32 k=locais[b];if(k<0||k>=PM_CELULAS)return -1;b=(pm_u32)k;}
    *v=b;return 1;
}
#define SENT 0x9abcd123u
#define PAR(A,B) do{pm_u32 a=SENT,b=SENT;int ra=(A),rb=(B);assert(ra==rb&&a==b);}while(0)
/* Oráculo do despacho básico: compara estado inteiro e diagnóstico,
 * incluindo pop anterior a salto inválido (contrato original). */
static int ref_basico(pm_contexto *c,pm_i32 op,pm_i32 arg){
    pm_i32 v=arg;
    switch(op){
    case PM_OP_LER:
        if((pm_u32)arg>=PM_CELULAS)return PMB_LOCAL;
        v=c->locais[arg];
        /* fall through */
    case PM_OP_VALOR:
        if(*c->sp>=PM_PILHA)return PMB_CHEIA;
        c->pilha[(*c->sp)++]=v;return PMB_OK;
    case PM_OP_GUARDAR:
        if((pm_u32)arg>=PM_CELULAS)return PMB_LOCAL;
        if(*c->sp>PM_PILHA||*c->sp<=c->base)return PMB_VAZIA;
        c->locais[arg]=c->pilha[--*c->sp];return PMB_OK;
    case PM_OP_ZERAR:{
        pm_u32 b=(pm_u32)arg>>8,n=(pm_u32)arg&255u;
        if(!n||b>=PM_CELULAS||n>PM_CELULAS-b)return PMB_VETOR;
        for(pm_u32 i=0;i<n;i++)c->locais[b+i]=0;
        return PMB_OK;}
    case PM_OP_DESCARTAR:case PM_OP_FALSO:case PM_OP_VERDADE:
        if(*c->sp>PM_PILHA||*c->sp<=c->base)return PMB_VAZIA;
        v=c->pilha[--*c->sp];
        if(op==PM_OP_DESCARTAR||(op==PM_OP_FALSO&&v)||(op==PM_OP_VERDADE&&!v))return PMB_OK;
        /* fall through */
    case PM_OP_SALTO:
        if(c->total>PM_COD||(pm_u32)arg>=c->total)return PMB_SALTO;
        *c->pc=(pm_u32)arg;return PMB_OK;
    default:return PMB_NAO_TRATADO;
    }
}
static void despacho(void){
    const int ops[]={PM_OP_VALOR,PM_OP_LER,PM_OP_GUARDAR,PM_OP_ZERAR,PM_OP_SALTO,PM_OP_FALSO,PM_OP_VERDADE,PM_OP_DESCARTAR,15,999};
    static pm_i32 l1[PM_CELULAS+2],l2[PM_CELULAS+2],p1[PM_PILHA+2],p2[PM_PILHA+2];
    for(unsigned j=0;j<100000;j++){
        for(unsigned i=0;i<PM_CELULAS+2;i++)l1[i]=l2[i]=(pm_i32)aleatorio();
        for(unsigned i=0;i<PM_PILHA+2;i++)p1[i]=p2[i]=(pm_i32)(aleatorio()%5)-2;
        pm_u32 sp1=aleatorio()%(PM_PILHA+3),sp2=sp1,pc1=aleatorio(),pc2=pc1,b=aleatorio()%30,total=aleatorio()%(PM_COD+8);
        pm_contexto a={l1+1,p1+1,&sp1,&pc1,b,total},c={l2+1,p2+1,&sp2,&pc2,b,total};
        int op=ops[(aleatorio()>>12)%(sizeof ops/sizeof *ops)];
        pm_i32 arg=(pm_i32)(aleatorio()%90)-10;
        if(op==PM_OP_ZERAR)arg=(pm_i32)(((aleatorio()%70)<<8)|(aleatorio()%70));
        if(op==PM_OP_SALTO||op==PM_OP_VERDADE||op==PM_OP_FALSO)arg=(pm_i32)(aleatorio()%(PM_COD+20))-10;
        assert(p_vm_basico(&a,op,arg)==ref_basico(&c,op,arg)&&sp1==sp2&&pc1==pc2);
        for(unsigned i=0;i<PM_CELULAS+2;i++)assert(l1[i]==l2[i]);
        for(unsigned i=0;i<PM_PILHA+2;i++)assert(p1[i]==p2[i]);
    }
    assert(p_vm_basico(0,PM_OP_VALOR,1)==PMB_ESTADO&&p_vm_basico(0,999,1)==PMB_NAO_TRATADO);
    puts("OK P despacho Assembly: 100 mil estados de oito opcodes, diagnosticos, guardas e PC/SP.");
}
static void limpar_quadro(pm_quadro *q){
    for(unsigned i=0;i<PM_CELULAS;i++)q->locais[i]=0;
    q->base=q->retorno=0;
}
static int ref_chamada(pm_chamadas *c,pm_u32 n,pm_u32 entrada){
    if(c->total>PM_COD||entrada>=c->total||*c->pc>=c->total)return PMC_PC_ERRO;
    if(n>PM_CELULAS)return PMC_ARGS;
    if(*c->prof>=PM_QUADROS-1)return PMC_DEPTH;
    pm_u32 base=c->quadros[*c->prof].base,sp=*c->sp;
    if(sp>PM_PILHA||sp<base)return PMC_ESTADO;
    if(n>sp-base)return PMC_ARGS;
    base=sp-n;pm_quadro *q=&c->quadros[++*c->prof];limpar_quadro(q);
    q->retorno=*c->pc;q->base=base;
    for(pm_u32 i=0;i<n;i++)q->locais[i]=c->pilha[base+i];
    *c->sp=base;*c->pc=entrada;return PMC_OK;
}
static int ref_retorno(pm_chamadas *c,pm_i32 valor){
    if(!*c->prof||*c->prof>=PM_QUADROS)return PMC_ESTADO;
    pm_quadro *q=&c->quadros[*c->prof];pm_u32 b=q->base;
    if(b>=PM_PILHA)return PMC_CHEIA;
    if(*c->sp>PM_PILHA||*c->sp<b)return PMC_ESTADO;
    if(c->total>PM_COD||q->retorno>=c->total)return PMC_PC_ERRO;
    c->pilha[b]=valor;*c->sp=b+1;*c->pc=q->retorno;--*c->prof;limpar_quadro(q);return PMC_OK;
}
static void quadros(void){
    static pm_quadro q1[PM_QUADROS+2],q2[PM_QUADROS+2];
    static pm_i32 p1[PM_PILHA+2],p2[PM_PILHA+2];
    for(unsigned j=0;j<30000;j++){
        for(unsigned i=0;i<PM_QUADROS+2;i++){
            for(unsigned k=0;k<PM_CELULAS;k++)q1[i].locais[k]=q2[i].locais[k]=(pm_i32)aleatorio();
            q1[i].base=q2[i].base=(aleatorio()>>12)%130;
            q1[i].retorno=q2[i].retorno=(aleatorio()>>10)%(PM_COD+10);
        }
        for(unsigned i=0;i<PM_PILHA+2;i++)p1[i]=p2[i]=(pm_i32)aleatorio();
        pm_u32 prof1=(aleatorio()>>12)%(PM_QUADROS+2),prof2=prof1,total=PM_COD;
        pm_u32 sp1=(aleatorio()>>10)%(PM_PILHA+3),sp2=sp1,pc1=(aleatorio()>>8)%(PM_COD+10),pc2=pc1;
        pm_chamadas a={p1+1,q1+1,&sp1,&prof1,&pc1,total},b={p2+1,q2+1,&sp2,&prof2,&pc2,total};
        pm_u32 n=(aleatorio()>>12)%70,entrada=(aleatorio()>>9)%(PM_COD+10);
        pm_i32 v=(pm_i32)aleatorio();
        if(j%2==0)assert(p_vm_chamada(&a,n,entrada)==ref_chamada(&b,n,entrada));
        else assert(p_vm_retorno(&a,v)==ref_retorno(&b,v));
        assert(sp1==sp2&&prof1==prof2&&pc1==pc2);
        for(unsigned i=0;i<PM_PILHA+2;i++)assert(p1[i]==p2[i]);
        for(unsigned i=0;i<PM_QUADROS+2;i++){
            assert(q1[i].base==q2[i].base&&q1[i].retorno==q2[i].retorno);
            for(unsigned k=0;k<PM_CELULAS;k++)assert(q1[i].locais[k]==q2[i].locais[k]);
        }
    }
    assert(p_vm_chamada(0,0,0)==PMC_ESTADO&&p_vm_retorno(0,0)==PMC_ESTADO);
    puts("OK P quadros Assembly: 30 mil estados, argumentos, retorno, profundidade e guardas.");
}
int main(void){
    pm_i32 pilha[PM_PILHA+2],locais[PM_CELULAS];
    pilha[0]=123456;pilha[PM_PILHA+1]=-123456;
    pm_u32 sp=0;
    assert(!p_vm_empilhar(0,&sp,3)&&!p_vm_empilhar(pilha+1,0,3)&&sp==0);
    for(pm_u32 i=0;i<PM_PILHA;i++)assert(p_vm_empilhar(pilha+1,&sp,(pm_i32)i)&&sp==i+1);
    assert(!p_vm_empilhar(pilha+1,&sp,1000)&&sp==PM_PILHA);
    pm_i32 saida=-9;
    assert(!p_vm_retirar(pilha+1,&sp,PM_PILHA,&saida)&&saida==-9&&sp==PM_PILHA);
    for(pm_u32 i=PM_PILHA;i>2;i--)assert(p_vm_retirar(pilha+1,&sp,2,&saida)&&saida==(pm_i32)(i-1)&&sp==i-1);
    assert(!p_vm_retirar(pilha+1,&sp,2,&saida)&&saida==2&&sp==2);
    assert(pilha[0]==123456&&pilha[PM_PILHA+1]==-123456);
    sp=PM_PILHA+1;saida=-99;
    assert(!p_vm_retirar(pilha+1,&sp,0,&saida)&&saida==-99&&sp==PM_PILHA+1);
    assert(!p_vm_empilhar(pilha+1,&sp,1)&&sp==PM_PILHA+1);
    assert(!p_vm_retirar(pilha+1,&sp,0,0)&&!p_vm_retirar(0,&sp,0,&saida));
    for(unsigned i=0;i<100000;i++){
        pm_u32 base=aleatorio()%80,n=aleatorio()%80,lin=aleatorio()%16,col=aleatorio()%16;
        pm_i32 ind=(pm_i32)(aleatorio()%96)-16,l=(pm_i32)(aleatorio()%20)-2,c=(pm_i32)(aleatorio()%20)-2;
        pm_u32 arg=i%3?(base<<8)|n:aleatorio();
        PAR(p_vm_vetor(arg,ind,&a),ref_vetor(arg,ind,&b));
        arg=i%3?(base<<16)|(lin<<8)|col:aleatorio();
        PAR(p_vm_matriz(arg,l,c,&a),ref_matriz(arg,l,c,&b));
        for(unsigned j=0;j<PM_CELULAS;j++)locais[j]=(pm_i32)(aleatorio()%80)-8;
        arg=i%3?(base<<8)|(aleatorio()%4):aleatorio();
        PAR(p_vm_referencia(locais,arg,&a),ref_referencia(locais,arg,&b));
        assert(p_vm_local(ind)==(ind>=0&&ind<PM_CELULAS));
        pm_u32 total=aleatorio()%(PM_COD+20),pc=SENT;pm_i32 dst=(pm_i32)(aleatorio()%(PM_COD+30))-10;
        int ok=total<=PM_COD&&dst>=0&&(pm_u32)dst<total;
        assert(p_vm_salto(&pc,total,dst)==ok&&pc==(ok?(pm_u32)dst:SENT));
    }
    pm_u32 a=SENT;assert(!p_vm_vetor(1,0,0)&&!p_vm_matriz(0x101,0,0,0)&&!p_vm_referencia(0,1,&a)&&a==SENT);
    despacho();
    quadros();
    puts("OK P memória Assembly: pilha, guardas, 100 mil vetores, matrizes, referências, locais e saltos; saídas intactas na falha.");
    return 0;
}
#ifdef P_TESTE_I386
void _start(void){sair_teste(main());}
#endif
