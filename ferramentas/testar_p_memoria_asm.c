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
    puts("OK P memória Assembly: pilha, guardas, 100 mil vetores, matrizes, referências, locais e saltos; saídas intactas na falha.");
    return 0;
}
#ifdef P_TESTE_I386
void _start(void){sair_teste(main());}
#endif
