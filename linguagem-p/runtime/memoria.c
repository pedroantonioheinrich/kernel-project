/* Runtime ELF32 freestanding da Linguagem P. Heap privado e GC conservador. */
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include "abi.h"
#include "lp_gc.h"

size_t strlen(const char *s){size_t n=0;while(s[n])n++;return n;}
int strcmp(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return (int)(uint8_t)*a-(int)(uint8_t)*b;}
int strncmp(const char *a,const char *b,size_t n){while(n&&*a&&*a==*b){a++;b++;n--;}return n?(int)(uint8_t)*a-(int)(uint8_t)*b:0;}
char *strcpy(char *d,const char *s){char *r=d;while((*d++=*s++));return r;}
char *strcat(char *d,const char *s){strcpy(d+strlen(d),s);return d;}
void *memcpy(void *d,const void *s,size_t n){uint8_t *x=d;const uint8_t *y=s;while(n--)*x++=*y++;return d;}
void *memset(void *d,int c,size_t n){uint8_t *x=d;while(n--)*x++=(uint8_t)c;return d;}
void *memmove(void *d,const void *s,size_t n){uint8_t *x=d;const uint8_t *y=s;if((uintptr_t)x<(uintptr_t)y)return memcpy(d,s,n);while(n){n--;x[n]=y[n];}return d;}
#define PAGINAS_HEAP_LP 128u
#define HEAP_BYTES (PAGINAS_HEAP_LP*4096u)
#define BLOCO_USADO 1u
#define BLOCO_GC 2u
#define BLOCO_MARCA 4u
#define BLOCO_VISITADO 8u
typedef struct bloco_lp {uint32_t tamanho,flags;struct bloco_lp *prox;uint32_t reservado;} bloco_lp;
_Static_assert(sizeof(bloco_lp)==16,"Heap LP alinhado");
static bloco_lp *arena;
static void **raizes[128];
static unsigned n_raizes,alocacoes,coletas;
extern uint8_t inicio_dados_lp[],fim_dados_lp[];
static void *dados(bloco_lp *b){return b+1;}
void lp_gc_iniciar(void){
    if(arena)return;
    int32_t r=sistema_alocar_grande(PAGINAS_HEAP_LP);
    if(r<=0)return;
    arena=(bloco_lp*)(uintptr_t)(uint32_t)r;
    *arena=(bloco_lp){HEAP_BYTES-sizeof *arena,0,0,0};
}
static bloco_lp *buscar_bloco(void *p){
    if(!p)return 0;
    for(bloco_lp *b=arena;b;b=b->prox)if((b->flags&BLOCO_USADO)&&dados(b)==p)return b;
    return 0;
}
static void unir(void){
    for(bloco_lp *b=arena;b&&b->prox;){
        if(!(b->flags&BLOCO_USADO)&&!(b->prox->flags&BLOCO_USADO)){
            b->tamanho+=sizeof *b+b->prox->tamanho;b->prox=b->prox->prox;
        }else b=b->prox;
    }
}
static void *alocar(size_t n,bool gc){
    if(!n)n=1;
    if(n>HEAP_BYTES-32u)return 0;
    n=(n+15u)&~15u;
    lp_gc_iniciar();
    for(bloco_lp *b=arena;b;b=b->prox){
        if((b->flags&BLOCO_USADO)||b->tamanho<n)continue;
        if(b->tamanho-n>=sizeof *b+16u){
            bloco_lp *prox=(bloco_lp*)((uint8_t*)dados(b)+n);
            *prox=(bloco_lp){b->tamanho-n-sizeof *b,0,b->prox,0};b->prox=prox;b->tamanho=n;
        }
        b->flags=BLOCO_USADO|(gc?BLOCO_GC:0);
        if(gc)memset(dados(b),0,b->tamanho);
        return dados(b);
    }
    return 0;
}
void *malloc(size_t n){return alocar(n,false);}
void *calloc(size_t n,size_t k){if(k&&n>HEAP_BYTES/k)return 0;size_t tam=n*k;void *p=malloc(tam);if(p)memset(p,0,tam);return p;}
void free(void *p){bloco_lp *b=buscar_bloco(p);if(b){b->flags=0;unir();}}
void *realloc(void *p,size_t n){
    if(!p)return malloc(n);
    if(!n){free(p);return 0;}
    bloco_lp *b=buscar_bloco(p);if(!b)return 0;if(b->tamanho>=n)return p;
    void *q=alocar(n,(b->flags&BLOCO_GC)!=0);if(q){memcpy(q,p,b->tamanho);free(p);}return q;
}
static bool intervalo(uintptr_t p,uintptr_t a,uintptr_t z){return p>=a&&p<=z&&sizeof(uintptr_t)<=z-p;}
static bool raiz_valida(void **p){
    uintptr_t e=(uintptr_t)p;
    if(intervalo(e,0x40003000u,0x40004000u)||intervalo(e,(uintptr_t)inicio_dados_lp,(uintptr_t)fim_dados_lp))return true;
    return arena&&intervalo(e,(uintptr_t)arena,(uintptr_t)arena+HEAP_BYTES);
}
void lp_gc_registrar_raiz(void **p){
    if(!raiz_valida(p))return;
    for(unsigned i=0;i<n_raizes;i++)if(raizes[i]==p)return;
    if(n_raizes<sizeof raizes/sizeof *raizes)raizes[n_raizes++]=p;
}
static bool marcar(uintptr_t p){
    for(bloco_lp *b=arena;b;b=b->prox){
        uintptr_t a=(uintptr_t)dados(b);
        if((b->flags&BLOCO_USADO)&&p>=a&&p-a<b->tamanho){
            if(!(b->flags&BLOCO_MARCA)){b->flags|=BLOCO_MARCA;return true;}
            return false;
        }
    }return false;
}
static void marcar_intervalo(uintptr_t inicio,uintptr_t fim){
    inicio=(inicio+3u)&~3u;
    while(inicio<=fim&&sizeof(uintptr_t)<=fim-inicio){
        uintptr_t v;memcpy(&v,(const void*)inicio,sizeof v);marcar(v);inicio+=sizeof v;
    }
}
void lp_gc_coletar(void){
    if(!arena)return;
    for(bloco_lp *b=arena;b;b=b->prox){
        b->flags&=~(BLOCO_MARCA|BLOCO_VISITADO);
        if((b->flags&BLOCO_USADO)&&!(b->flags&BLOCO_GC))b->flags|=BLOCO_MARCA;
    }
    uintptr_t esp=0;
    __asm__ volatile("mov %%esp,%0":"=r"(esp)::"memory");
    if(esp>=0x40003000u&&esp<0x40004000u)marcar_intervalo(esp,0x40004000u);
    marcar_intervalo((uintptr_t)inicio_dados_lp,(uintptr_t)fim_dados_lp);
    // Registradores preservados e raízes explícitas. A compilação P mantém
    // quadros de pilha e não faz otimizações que escondam a vida dos ponteiros.
    uintptr_t regs[4];
    __asm__ volatile("mov %%ebx,%0; mov %%esi,%1; mov %%edi,%2; mov %%ebp,%3"
                     :"=m"(regs[0]),"=m"(regs[1]),"=m"(regs[2]),"=m"(regs[3])::"memory");
    for(unsigned i=0;i<4;i++)marcar(regs[i]);
    for(unsigned i=0;i<n_raizes;i++)if(raiz_valida(raizes[i])){uintptr_t v;memcpy(&v,raizes[i],sizeof v);marcar(v);}
    // Marcação transitiva de objetos alcançados, inclusive ponteiros interiores.
    bool progresso;
    do{
        progresso=false;
        for(bloco_lp *b=arena;b;b=b->prox)if((b->flags&(BLOCO_MARCA|BLOCO_VISITADO))==BLOCO_MARCA){
            b->flags|=BLOCO_VISITADO;uintptr_t a=(uintptr_t)dados(b);marcar_intervalo(a,a+b->tamanho);progresso=true;
        }
    }while(progresso);
    for(bloco_lp *b=arena;b;b=b->prox)if((b->flags&(BLOCO_USADO|BLOCO_GC|BLOCO_MARCA))==(BLOCO_USADO|BLOCO_GC))b->flags=0;
    unir();coletas++;alocacoes=0;
}
void *lp_gc_alocar(size_t n){
    if(alocacoes>=128u)lp_gc_coletar();
    void *p=alocar(n,true);
    if(!p){lp_gc_coletar();p=alocar(n,true);}
    if(p)alocacoes++;
    return p;
}
char *lp_gc_duplicar_texto(const char *s){
    if(!s)s="";
    size_t n=strlen(s)+1;char *p=lp_gc_alocar(n);if(p)memcpy(p,s,n);return p;
}
char *lp_gc_concatenar_texto(const char *a,const char *b){
    if(!a)a="";
    if(!b)b="";
    size_t x=strlen(a),y=strlen(b);if(x>=HEAP_BYTES||y>HEAP_BYTES-x-1u)return 0;
    char *p=lp_gc_alocar(x+y+1);if(p){memcpy(p,a,x);memcpy(p+x,b,y+1);}return p;
}
size_t lp_gc_bytes_vivos(void){size_t n=0;for(bloco_lp *b=arena;b;b=b->prox)if((b->flags&(BLOCO_USADO|BLOCO_GC))==(BLOCO_USADO|BLOCO_GC))n+=b->tamanho;return n;}
size_t lp_gc_quantidade_colecoes(void){return coletas;}
void lp_gc_finalizar(void){
    if(arena)sistema_liberar_grande((uint32_t)(uintptr_t)arena,PAGINAS_HEAP_LP);
    arena=0;n_raizes=alocacoes=coletas=0;
}
