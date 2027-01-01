#include "memoria.h"
#define MARCA 0x42524850u
typedef struct bloco {uint32_t marca;uint32_t tamanho;struct bloco *proximo;uint32_t livre;} bloco;
static uint8_t heap[CAPACIDADE_HEAP] __attribute__((aligned(16)));
static bloco *primeiro;
static uint32_t usado,pico,ram;
void memoria_iniciar(const informacao_multiboot *mb){
    primeiro=(bloco*)heap;primeiro->marca=MARCA;primeiro->tamanho=CAPACIDADE_HEAP-sizeof(bloco);primeiro->proximo=0;primeiro->livre=1;
    usado=pico=0;ram=mb&&(mb->flags&1)?mb->mem_upper+mb->mem_lower:0;
}
void *memoria_alocar(size_t n){
    if(!n||n>CAPACIDADE_HEAP-sizeof(bloco))return 0;
    uint32_t tam=((uint32_t)n+15u)&~15u;
    for(bloco *b=primeiro;b;b=b->proximo){
        if(b->marca!=MARCA)return 0;
        if(!b->livre||b->tamanho<tam)continue;
        if(b->tamanho>=tam+sizeof(bloco)+16){
            bloco *novo=(bloco*)((uint8_t*)(b+1)+tam);
            novo->marca=MARCA;novo->tamanho=b->tamanho-tam-sizeof(bloco);novo->livre=1;novo->proximo=b->proximo;b->proximo=novo;b->tamanho=tam;
        }
        b->livre=0;usado+=b->tamanho;if(usado>pico)pico=usado;
        return b+1;
    }return 0;
}
bool memoria_liberar(void *p){
    if(!p)return false;
    bloco *b=primeiro;while(b&&b+1!=p)b=b->proximo;
    if(!b||b->livre||b->marca!=MARCA)return false;
    usado-=b->tamanho;b->livre=1;
    for(b=primeiro;b&&b->proximo;){
        if(b->livre&&b->proximo->livre){bloco *n=b->proximo;b->tamanho+=sizeof(bloco)+n->tamanho;b->proximo=n->proximo;}
        else b=b->proximo;
    }return true;
}
uint32_t memoria_usada(void){return usado;}
uint32_t memoria_pico(void){return pico;}
uint32_t memoria_livre(void){uint32_t n=0;for(bloco *b=primeiro;b;b=b->proximo)if(b->livre)n+=b->tamanho;return n;}
uint32_t memoria_ram_kib(void){return ram;}
bool memoria_autoteste(void){
    uint32_t antes=memoria_livre();void *a=memoria_alocar(65),*b=memoria_alocar(129);
    if(!a||!b||a==b)return false;
    memset(a,0x5a,65);memset(b,0xa5,129);
    bool ok=((uint8_t*)a)[64]==0x5a&&((uint8_t*)b)[128]==0xa5;
    ok=memoria_liberar(a)&&ok;ok=memoria_liberar(b)&&ok;
    return ok&&memoria_livre()==antes&&!memoria_liberar(a);
}
