#include "abi.h"
#define EXIGIR(x) do{if(!(x))sistema_sair(__LINE__);}while(0)
static uint8_t bloco[256];
static void preencher(unsigned pagina){for(unsigned i=0;i<sizeof bloco;i++)bloco[i]=(uint8_t)(i^pagina);}
static void conferir(int32_t fd){
    EXIGIR(sistema_arquivo_tamanho(fd)==4096);
    for(unsigned p=0;p<16;p++){
        EXIGIR(sistema_arquivo_ler(fd,bloco,sizeof bloco)==sizeof bloco);
        for(unsigned i=0;i<sizeof bloco;i++)EXIGIR(bloco[i]==(uint8_t)(i^p));
    }
    EXIGIR(sistema_arquivo_ler(fd,bloco,sizeof bloco)==0);
}
__attribute__((section(".inicio"),noreturn)) void _start(void){
    EXIGIR(sistema_arquivo_abrir("../segredo",SISTEMA_ARQ_LER)==-22);
    EXIGIR(sistema_arquivo_abrir("ruim.exe",SISTEMA_ARQ_GRAVAR)==-22);
    EXIGIR(sistema_arquivo_abrir("inacabado.bin",SISTEMA_ARQ_LER)==-2);
    int32_t fd=sistema_arquivo_abrir("dados.bin",SISTEMA_ARQ_LER);
    if(fd==-2){
        fd=sistema_arquivo_abrir("dados.bin",SISTEMA_ARQ_GRAVAR);EXIGIR(fd>0);
        EXIGIR(sistema_arquivo_abrir("dados.bin",SISTEMA_ARQ_LER)==-2);
        for(unsigned p=0;p<16;p++){preencher(p);EXIGIR(sistema_arquivo_gravar(fd,bloco,sizeof bloco)==sizeof bloco);}
        EXIGIR(sistema_arquivo_fechar(fd)==0);
    }else{
        EXIGIR(fd>0);conferir(fd);EXIGIR(sistema_arquivo_fechar(fd)==0);
        const char persistiu[]="ARQUIVOS ELF: persistência binária confirmada após reiniciar.\n";sistema_escrever(persistiu,sizeof persistiu-1);
    }
    int32_t r=sistema_arquivo_abrir("dados.bin",SISTEMA_ARQ_LER);
    int32_t w1=sistema_arquivo_abrir("dados.bin",SISTEMA_ARQ_ATUALIZAR);
    int32_t w2=sistema_arquivo_abrir("dados.bin",SISTEMA_ARQ_ATUALIZAR);
    EXIGIR(r>0&&w1>0&&w2>0&&w1!=w2);
    EXIGIR(sistema_arquivo_abrir("dados.bin",SISTEMA_ARQ_LER)==-24);
    EXIGIR(sistema_arquivo_gravar(r,bloco,1)==-9);
    EXIGIR(sistema_arquivo_ler(r,(void*)(uintptr_t)0x1000,1)==-14);
    EXIGIR(sistema_arquivo_ler(r,bloco,257)==-22);
    EXIGIR(sistema_arquivo_buscar(w1,0,SISTEMA_ARQ_ATUAL)==4096);
    EXIGIR(sistema_arquivo_buscar(w1,0,SISTEMA_ARQ_INICIO)==0);
    EXIGIR(sistema_arquivo_buscar(w2,-4096,SISTEMA_ARQ_FIM)==0);
    bloco[0]=0xa5;EXIGIR(sistema_arquivo_gravar(w1,bloco,1)==1);
    bloco[0]=0x5a;EXIGIR(sistema_arquivo_gravar(w2,bloco,1)==1);
    EXIGIR(sistema_arquivo_fechar(w1)==0);
    EXIGIR(sistema_arquivo_fechar(w2)==-116);EXIGIR(sistema_arquivo_abortar(w2)==0);
    conferir(r);EXIGIR(sistema_arquivo_fechar(r)==0);
    EXIGIR(sistema_arquivo_ler(r,bloco,1)==-9);
    fd=sistema_arquivo_abrir("dados.bin",SISTEMA_ARQ_LER);EXIGIR(fd>0);
    EXIGIR(sistema_arquivo_ler(fd,bloco,1)==1&&bloco[0]==0xa5);
    EXIGIR(sistema_arquivo_fechar(fd)==0);
    fd=sistema_arquivo_abrir("dados.bin",SISTEMA_ARQ_ATUALIZAR);EXIGIR(fd>0);
    EXIGIR(sistema_arquivo_buscar(fd,1,SISTEMA_ARQ_FIM)==-22);
    EXIGIR(sistema_arquivo_buscar(fd,0,SISTEMA_ARQ_INICIO)==0);
    bloco[0]=0;EXIGIR(sistema_arquivo_gravar(fd,bloco,1)==1);
    EXIGIR(sistema_arquivo_fechar(fd)==0);
    fd=sistema_arquivo_abrir("abortado.bin",SISTEMA_ARQ_GRAVAR);EXIGIR(fd>0);
    EXIGIR(sistema_arquivo_gravar(fd,bloco,1)==1&&sistema_arquivo_abortar(fd)==0);
    EXIGIR(sistema_arquivo_abrir("abortado.bin",SISTEMA_ARQ_LER)==-2);
    fd=sistema_arquivo_abrir("inacabado.bin",SISTEMA_ARQ_GRAVAR);EXIGIR(fd>0);
    EXIGIR(sistema_arquivo_gravar(fd,bloco,1)==1);
    const char msg[]="ARQUIVOS ELF: 4096 bytes binários, snapshots, busca, conflito e aborto OK.\n";
    sistema_escrever(msg,sizeof msg-1);sistema_sair(0);
}
