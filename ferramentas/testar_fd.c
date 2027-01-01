#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "arquivo_fd.h"
#include "arquivos.h"
static entrada_arquivo armazenado;
static bool existe,falha,base,pasta,editor_alterado;
static unsigned editor_atualizacoes;
bool editor_pode_mover(const char *origem,const char *destino){(void)origem;(void)destino;return !editor_alterado;}
void editor_atualizar_mudanca(const char *origem,const char *destino){(void)origem;(void)destino;editor_atualizacoes++;}
size_t comprimento(const char *s){return strlen(s);}
void copiar_texto(char *d,const char *s,size_t cap){if(!cap)return;size_t n=strlen(s);if(n>=cap)n=cap-1;memcpy(d,s,n);d[n]=0;}
const entrada_arquivo *arquivos_obter(const char *p){return existe&&!strcmp(p,armazenado.caminho)?&armazenado:0;}
unsigned arquivos_limite_bytes(void){return 6143;}
bool arquivos_filho(const char *pai,const char *filho){size_t n=strlen(pai);return !strncmp(pai,filho,n)&&filho[n]=='/'&&!strchr(filho+n+1,'/');}
bool arquivos_diretorio(const char *p){return (!strcmp(p,"/dados")&&base)||(!strcmp(p,"/dados/app")&&pasta);}
bool arquivos_criar_pasta(const char *p){if(falha)return false;if(!strcmp(p,"/dados"))return base=true;if(!strcmp(p,"/dados/app")&&base)return pasta=true;return false;}
bool arquivos_gravar(const char *p,const char *d,size_t n){
    if(falha||n>arquivos_limite_bytes())return false;
    armazenado.tipo=1;armazenado.tamanho=n;copiar_texto(armazenado.caminho,p,sizeof armazenado.caminho);
    memcpy(armazenado.dados,d,n);existe=true;return true;
}
#define CAMINHO "/dados/app/dados.bin"
#define FECHAR(d,id) arquivo_fd_fechar((d),(id),"/dados","/dados/app")
int main(void){
    uint8_t bytes[256]={0,0xff,0x12,0};uint8_t out[256];
    assert(arquivo_fd_abrir(0,CAMINHO,FD_LER)==-2);
    int32_t w=arquivo_fd_abrir(0,CAMINHO,FD_GRAVAR);assert(w>0);
    assert(arquivo_fd_gravar(1,w,bytes,4)==-9);
    assert(arquivo_fd_gravar(0,w,bytes,4)==4&&!existe&&arquivo_fd_tamanho(0,w)==4);
    assert(arquivo_fd_buscar(0,w,-2,2)==2);
    assert(arquivo_fd_gravar(0,w,bytes,2)==2);
    assert(arquivo_fd_buscar(0,w,99,0)==-22);
    falha=true;assert(FECHAR(0,w)==-5&&!existe);falha=false;
    editor_alterado=true;assert(FECHAR(0,w)==-16&&!existe&&editor_atualizacoes==0);editor_alterado=false;
    assert(FECHAR(0,w)==0&&existe&&armazenado.tamanho==4&&editor_atualizacoes==1);
    assert(arquivo_fd_tamanho(0,w)==-9);
    int32_t r=arquivo_fd_abrir(0,CAMINHO,FD_LER);
    int32_t a=arquivo_fd_abrir(0,CAMINHO,FD_GRAVAR);
    int32_t b=arquivo_fd_abrir(1,CAMINHO,FD_ATUALIZAR);
    assert(r>0&&a>0&&b>0);
    assert(arquivo_fd_ler(1,r,out,4)==-9);
    assert(arquivo_fd_ler(0,r,out,4)==4&&!memcmp(out,bytes,2)&&!memcmp(out+2,bytes,2));
    assert(arquivo_fd_ler(0,r,out,1)==0);
    assert(arquivo_fd_gravar(0,a,bytes,2)==2&&FECHAR(0,a)==0);
    assert(FECHAR(1,b)==-116);
    assert(arquivo_fd_buscar(0,r,0,0)==0&&arquivo_fd_ler(0,r,out,4)==4);
    assert(arquivo_fd_abortar(1,b)==0&&FECHAR(0,r)==0);
    int32_t ids[3];for(unsigned i=0;i<3;i++){ids[i]=arquivo_fd_abrir(2,CAMINHO,FD_GRAVAR);assert(ids[i]>0);}
    assert(arquivo_fd_abrir(2,CAMINHO,FD_LER)==-24);
    arquivo_fd_resetar(2);assert(arquivo_fd_tamanho(2,ids[0])==-9&&armazenado.tamanho==2);
    w=arquivo_fd_abrir(2,CAMINHO,FD_GRAVAR);assert(w>0&&w!=ids[0]);
    for(unsigned i=0;i<23;i++)assert(arquivo_fd_gravar(2,w,bytes,256)==256);
    assert(arquivo_fd_gravar(2,w,bytes,256)==-28);
    assert(arquivo_fd_abortar(2,w)==0&&armazenado.tamanho==2);
    puts("OK descritores: isolamento, snapshots, conflito, falha de gravação, limites, seek, EOF, aborto e limpeza.");
    return 0;
}
