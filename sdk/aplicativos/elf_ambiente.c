#include "abi.h"
#include <stdbool.h>
#define DIZER(s) sistema_escrever(s,sizeof(s)-1)
#define EXIGIR(x) do{if(!(x))sistema_sair(__LINE__);}while(0)
static bool igual(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static void ambiente_igual(const char *nome,const char *esperado){
    char b[96];int32_t n=sistema_ambiente(nome,b,sizeof b);EXIGIR(n>=0&&igual(b,esperado));
    EXIGIR(sistema_ambiente(nome,0,0)==n);
}
__attribute__((section(".inicio"),noreturn)) void _start(void){
    char b[96],args[128];EXIGIR(sistema_argumentos(args,sizeof args)>=0);
    if(igual(args,"segundo")){
        ambiente_igual("APP_MODE","segundo");ambiente_igual("PWD","/");
        DIZER("AMBIENTE: novo processo recebe novo snapshot.\n");sistema_sair(0);
    }
    ambiente_igual("APP_MODE","primeiro");ambiente_igual("PWD","/notas");ambiente_igual("HOME","/");
    ambiente_igual("VAZIO","");
    EXIGIR(sistema_ambiente("NAO_EXPORTADA",b,sizeof b)==-2);
    EXIGIR(sistema_ambiente("HOME_REAL",b,sizeof b)==-2);
    EXIGIR(sistema_ambiente("bad-name",b,sizeof b)==-22);
    EXIGIR(sistema_ambiente("APP_MODE",b,2)==-34);
    EXIGIR(sistema_ambiente("APP_MODE",b,97)==-22);
    EXIGIR(sistema_ambiente("VAZIO",b,1)==0&&b[0]==0);
    EXIGIR(sistema_ambiente("APP_MODE",(void*)0x100000,96)==-14);
    EXIGIR(sistema_ambiente((const char*)0x100000,b,sizeof b)==-14);
    if(igual(args,"filho")){DIZER("AMBIENTE: filho herdou o snapshot do pai.\n");sistema_sair(0);}
    DIZER("AMBIENTE: pai snapshot (vazios, exportadas, PWD e protecao OK).\n");
    sistema_dormir(700);
    ambiente_igual("APP_MODE","primeiro");ambiente_igual("PWD","/notas");
    const char caminho[]="/apps/amb.elf",filho[]="filho";
    int32_t pid=sistema_criar_processo_args(caminho,sizeof caminho-1,filho,sizeof filho-1);EXIGIR(pid>0);
    EXIGIR(sistema_aguardar_filho((uint32_t)pid,500)==0);
    sistema_resultado_filho r;EXIGIR(sistema_colher_filho((uint32_t)pid,&r)==0&&r.tipo==FILHO_SAIU&&r.retorno==0);
    DIZER("AMBIENTE: pai preservado e filho confirmado.\n");sistema_sair(0);
}
