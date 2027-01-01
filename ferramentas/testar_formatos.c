#define _GNU_SOURCE
// Entradas confinadas por páginas inacessíveis para detectar leituras fora do fim.
#include "executavel.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/mman.h>
#include <unistd.h>
size_t comprimento(const char *s){return strlen(s);}
bool iguais_sem_caixa(const char *a,const char *b){while(*a&&*b){if(tolower((unsigned char)*a++)!=tolower((unsigned char)*b++))return false;}return !*a&&!*b;}
static uint8_t *ler(const char *nome,size_t *n){
    FILE *f=fopen(nome,"rb");assert(f);assert(!fseek(f,0,SEEK_END));long k=ftell(f);assert(k>0&&k<6144);*n=(size_t)k;rewind(f);
    uint8_t *p=malloc(*n);assert(p&&fread(p,1,*n,f)==*n);fclose(f);return p;
}
static uint32_t u32(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void por32(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(8*i));}
static void testar(unsigned tipo,const char *nome,bool reloc){
    size_t n;uint8_t *p=ler(nome,&n);
    const imagem_exec *m=executavel_preparar(tipo,p,n);assert(m&&m->entrada>=USUARIO_IMAGEM&&m->entrada<USUARIO_IMAGEM_FIM);
    assert(m->permissoes[(m->entrada-USUARIO_IMAGEM)/PAGINA]&EXEC_X);
    for(unsigned i=0;i<USUARIO_IMAGEM_PAGINAS;i++)assert((m->permissoes[i]&(EXEC_W|EXEC_X))!=(EXEC_W|EXEC_X));
    uint8_t *q=malloc(n);assert(q);memcpy(q,p,n);
    if(reloc){
        unsigned o=u32(p+60)+24,off=u32(p+o+224+3*40+20);
        uint32_t alvo=u32(p+off)+(p[off+8]|((uint32_t)p[off+9]<<8))%4096;
        unsigned texto=u32(p+o+224+20);
        assert(m->base_preferida==0x00400000u&&m->realocacoes>0&&alvo>=0x1000);
        assert(u32(m->dados+alvo)==USUARIO_IMAGEM+u32(p+texto+alvo-0x1000)-m->base_preferida);
        q[off+9]=(q[off+9]&15)|0xa0;assert(!executavel_preparar(tipo,q,n));memcpy(q,p,n);
        q[off+10]=q[off+8];q[off+11]=q[off+9];assert(!executavel_preparar(tipo,q,n));memcpy(q,p,n);
        por32(q+off+4,0xffffffffu);assert(!executavel_preparar(tipo,q,n));memcpy(q,p,n);
        por32(q+o+136,0);por32(q+o+140,0);assert(!executavel_preparar(tipo,q,n));memcpy(q,p,n);
        por32(q+texto+alvo-0x1000,0x100000);assert(!executavel_preparar(tipo,q,n));memcpy(q,p,n);
    }
    if(tipo==EXEC_ELF){
        unsigned ph=u32(q+28);por32(q+ph+24,7);assert(!executavel_preparar(tipo,q,n));memcpy(q,p,n);
        por32(q+ph+16,0xffffffffu);assert(!executavel_preparar(tipo,q,n));memcpy(q,p,n);
        por32(q+24,0x100000);assert(!executavel_preparar(tipo,q,n));
    }else{
        unsigned o=u32(q+60)+24;por32(q+o+28,reloc?0x00500000:0x00400000);assert(!executavel_preparar(tipo,q,n));memcpy(q,p,n);
        por32(q+o+16,0x20000);assert(!executavel_preparar(tipo,q,n));memcpy(q,p,n);
        por32(q+o+224+36,0xe0000020);assert(!executavel_preparar(tipo,q,n));memcpy(q,p,n);
        por32(q+o+104,0xfffffff0u);assert(!executavel_preparar(tipo,q,n));
    }
    size_t pagina=(size_t)sysconf(_SC_PAGESIZE);assert(pagina>=4096);
    size_t area=((n+pagina-1)/pagina)*pagina;
    uint8_t *map=mmap(0,area+2*pagina,PROT_NONE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);assert(map!=MAP_FAILED);
    assert(!mprotect(map+pagina,area,PROT_READ|PROT_WRITE));
    uint8_t *fim=map+pagina+area;
    for(size_t i=1;i<n;i++){uint8_t *a=fim-i;memcpy(a,p,i);(void)executavel_preparar(tipo,a,i);}

    uint32_t s=0x41424344u;
    for(unsigned i=0;i<2500;i++){
        memcpy(q,p,n);s=s*1664525u+1013904223u;
        size_t j=s%n;q[j]^=(uint8_t)((s>>16)|1);
        uint8_t *a=fim-n;memcpy(a,q,n);(void)executavel_preparar(tipo,a,n);
    }
    assert(!munmap(map,area+2*pagina));free(q);free(p);printf("OK formato %u: W+X, entrada/base/faixa inválidas, truncamentos e 2500 mutações.\n",tipo);
}
int main(int argc,char **argv){assert(argc==4);testar(EXEC_ELF,argv[1],false);testar(EXEC_PE,argv[2],false);testar(EXEC_PE,argv[3],true);puts("OK realocações: HIGHLOW confirmado, tipo desconhecido, duplicata, bloco, tabela ausente e alvo inválidos recusados.");return 0;}
