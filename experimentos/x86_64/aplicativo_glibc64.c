/* Prova genuína da ABI Linux e do alocador dinâmico da libc local. */
#include <errno.h>
#include <malloc.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int zeros(const unsigned char *p,size_t n){
    for(size_t i=0;i<n;i++)if(p[i])return 0;
    return 1;
}
static int padrao(const unsigned char *p,size_t n,unsigned char valor){
    for(size_t i=0;i<n;i++)if(p[i]!=valor)return 0;
    return 1;
}
int main(void){
    /* Sem forçar implementações: APIs públicas da glibc para manter o
       heap expandido durante a prova e obter mmap acima do limiar. */
    if(!mallopt(M_MMAP_THRESHOLD,128*1024)||!mallopt(M_TOP_PAD,0)||
       !mallopt(M_TRIM_THRESHOLD,-1))return 82;
    uintptr_t inicio=(uintptr_t)sbrk(0);
    if(inicio==(uintptr_t)-1)return 83;
    unsigned char *pequeno=malloc(4096),*zero=calloc(4096,4),*medio=malloc(96*1024);
    if(!pequeno||!zero||!medio||!zeros(zero,16384))return 84;
    memset(pequeno,0x5a,4096);memset(medio,0x37,96*1024);
    unsigned char *crescido=realloc(pequeno,70*1024);
    if(!crescido||!padrao(crescido,4096,0x5a))return 85;
    memset(crescido+4096,0xa6,70*1024-4096);
    uintptr_t fim=(uintptr_t)sbrk(0);
    if(fim<=inicio||fim-inicio<32768||(uintptr_t)medio>=fim||
       (uintptr_t)crescido>=fim)return 86;
    unsigned char *grande=calloc(1024,400);
    if(!grande||!zeros(grande,400*1024))return 87;
    if((uintptr_t)grande>=inicio&&(uintptr_t)grande<fim)return 88;
    memset(grande,0xcf,400*1024);
    if(!padrao(grande,400*1024,0xcf)||!padrao(medio,96*1024,0x37)||
       !padrao(crescido+4096,70*1024-4096,0xa6)||!zeros(zero,16384))return 89;
    free(grande);free(crescido);free(medio);free(zero);
    unsigned char *reuso=malloc(32768);
    if(!reuso)return 90;
    memset(reuso,0xdb,32768);
    if(!padrao(reuso,32768,0xdb))return 91;
    free(reuso);
    /* Overflow de calloc deve falhar sem alocar, via errno TLS genuíno. */
    volatile size_t enorme=SIZE_MAX;
    errno=0;
    void *invalido=calloc(enorme,2);
    if(invalido||errno!=ENOMEM){free(invalido);return 92;}
    const char *mensagem="FURYA64: APLICATIVO LINUX GLIBC WRITE STRLEN OK\n"
                         "FURYA64: GLIBC MALLOC CALLOC REALLOC FREE HEAP MMAP OK\n";
    size_t n=strlen(mensagem);
    if(getpid()<=0||write(STDOUT_FILENO,mensagem,n)!=(ssize_t)n)return 81;
    return 0;
}
