#include "abi.h"
#define EXIGIR(x) do{if(!(x))sistema_sair(__LINE__);}while(0)
static int iguais(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static void dizer(const char *s,uint32_t n){EXIGIR(sistema_escrever(s,n)==(int32_t)n);}
#define DIZER(s) dizer(s,sizeof(s)-1)
static void colher(int32_t pid){
    sistema_resultado_filho r;
    EXIGIR(pid>0&&sistema_aguardar_filho((uint32_t)pid,1000)==0);
    EXIGIR(sistema_colher_filho((uint32_t)pid,&r)==0&&r.tipo==FILHO_SAIU&&r.retorno==0);
}
__attribute__((section(".inicio"),noreturn)) void _start(void){
    char args[128];int32_t n=sistema_argumentos(0,0);
    EXIGIR(n>=0&&n<=127);
    EXIGIR(sistema_argumentos(args,sizeof args)==n&&args[n]==0);
    EXIGIR(sistema_argumentos((char*)(uintptr_t)0x1000,128)==-14);
    EXIGIR(sistema_argumentos(args,129)==-22);
    if(!n){DIZER("ARGUMENTOS ELF: sem argumentos.\n");sistema_sair(0);}
    EXIGIR(sistema_argumentos(args,(uint32_t)n)==-34);
    if(iguais(args,"pai")){
        const char caminho[]="/apps/args.elf",texto[]="filho \"texto com espacos\"";
        EXIGIR(sistema_criar_processo_args(caminho,sizeof caminho-1,texto,128)==-22);
        EXIGIR(sistema_criar_processo_args(caminho,sizeof caminho-1,(const char*)(uintptr_t)0x1000,1)==-14);
        const char nulo[3]={'a',0,'b'};
        EXIGIR(sistema_criar_processo_args(caminho,sizeof caminho-1,nulo,3)==-22);
        EXIGIR(sistema_chamada(72,0x1000,0)==-14);
        int32_t pid=sistema_criar_processo_args(caminho,sizeof caminho-1,texto,sizeof texto-1);
        colher(pid);
        EXIGIR(iguais(args,"pai"));
        char longo[127];for(unsigned i=0;i<sizeof longo;i++)longo[i]='x';
        colher(sistema_criar_processo_args(caminho,sizeof caminho-1,longo,sizeof longo));
        colher(sistema_criar_processo(caminho,sizeof caminho-1));
        DIZER("ARGUMENTOS ELF: pai, filhos, limites e cópia privada OK.\n");
    }else if(iguais(args,"filho \"texto com espacos\"")){
        DIZER("ARGUMENTOS ELF: texto do filho intacto.\n");
    }else if(n==127){
        for(unsigned i=0;i<127;i++)EXIGIR(args[i]=='x');
        DIZER("ARGUMENTOS ELF: limite de 127 bytes validado.\n");
    }else{
        EXIGIR(iguais(args,"--modo teste \"texto com espacos\""));
        DIZER("ARGUMENTOS ELF: linha do terminal intacta.\n");
    }
    sistema_sair(0);
}
