#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "brx.h"
static uint8_t buf[BRX_CABECALHO+BRX_COD_MAX_P+1];
static uint32_t hash(const uint8_t *p,unsigned n){uint32_t h=2166136261u;while(n--){h^=*p++;h*=16777619u;}return h;}
static void pacote(unsigned v,unsigned n,unsigned entrada){
    memset(buf,0,sizeof buf);
    uint32_t h[]={0x31585242u,v,1,n,entrada,hash(buf+BRX_CABECALHO,n)};
    memcpy(buf,h,sizeof h);
}
static void recusa(unsigned n){
    unsigned v=777;uint32_t len=777,e=777;const uint8_t *ptr=buf;
    assert(!brx_validar_versao(buf,n,&ptr,&len,&e,&v));
    assert(ptr==buf&&len==777&&e==777&&v==777);
}
int main(void){
    unsigned v;uint32_t n,e;const uint8_t *ptr;
    pacote(1,4096,4095);assert(brx_validar_versao(buf,24+4096,&ptr,&n,&e,&v)&&ptr==buf+24&&n==4096&&e==4095&&v==1);
    pacote(1,4097,0);recusa(24+4097);
    pacote(2,4097,4096);assert(brx_validar_versao(buf,24+4097,&ptr,&n,&e,&v)&&n==4097&&e==4096&&v==2);
    pacote(2,32768,32767);assert(brx_validar_versao(buf,24+32768,&ptr,&n,&e,&v)&&n==32768&&v==2);
    pacote(2,32769,0);recusa(24+32769);
    pacote(2,4097,4097);recusa(24+4097);
    pacote(2,4097,0);buf[24+4096]^=1;recusa(24+4097);
    pacote(3,4097,0);recusa(24+4097);
    pacote(2,4097,0);recusa(24+4096);
    puts("OK BRX1/BRX2: limites por versão, entrada, checksum, truncamento e saída transacional.");
}
