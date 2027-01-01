#include "paginacao.h"
#define PRESENTE 1u
#define ESCRITA 2u
#define USUARIO 4u
#define TABELAS_NUCLEO 24
#define LIMITE_IDENTIDADE 0x02000000u
typedef uint32_t tabela[1024];
static tabela diretorio_nucleo __attribute__((aligned(PAGINA)));
static tabela tabelas_nucleo[TABELAS_NUCLEO] __attribute__((aligned(PAGINA)));
static unsigned tabelas_usadas;
static tabela diretorios[NATIVOS_MAX] __attribute__((aligned(PAGINA)));
static tabela tabelas_usuario[NATIVOS_MAX] __attribute__((aligned(PAGINA)));
// Reserva física exclusiva do núcleo. Nenhum endereço arbitrário de RAM/host.
#define QUADROS 512u
static uint8_t quadros[QUADROS][PAGINA] __attribute__((aligned(PAGINA)));
static bool usados[QUADROS],processo_ativo[NATIVOS_MAX];
static uint8_t grupos[NATIVOS_MAX][USUARIO_HEAP_PAGINAS];
static uint32_t cr3_atual(void){uint32_t c;__asm__ volatile("mov %%cr3,%0":"=r"(c));return c;}
static void invalidar(unsigned slot,unsigned i){
    if(cr3_atual()==(uint32_t)(uintptr_t)diretorios[slot]){
        uint32_t e=USUARIO_CODIGO+i*PAGINA;__asm__ volatile("invlpg (%0)"::"r"(e):"memory");
    }
}
static uint32_t quadro_alocar(void){
    for(unsigned i=0;i<QUADROS;i++)if(!usados[i]){usados[i]=true;memset(quadros[i],0,PAGINA);return (uint32_t)(uintptr_t)quadros[i];}
    return 0;
}
static void quadro_liberar(uint32_t endereco){
    uint32_t base=(uint32_t)(uintptr_t)quadros;
    if(endereco<base||endereco-base>=sizeof quadros||(endereco-base)%PAGINA)return;
    unsigned i=(endereco-base)/PAGINA;
    if(usados[i]){memset(quadros[i],0,PAGINA);usados[i]=false;}
}
uint32_t paginacao_quadros_total(void){return QUADROS;}
uint32_t paginacao_quadros_livres(void){uint32_t n=0;for(unsigned i=0;i<QUADROS;i++)if(!usados[i])n++;return n;}

extern uint8_t fim_nucleo[];
static bool identidade(uint32_t endereco){
    unsigned d=endereco>>22,i=(endereco>>12)&1023u;
    if(d==USUARIO_CODIGO>>22)return false;
    tabela *t;
    if(!(diretorio_nucleo[d]&PRESENTE)){
        if(tabelas_usadas>=TABELAS_NUCLEO)return false;
        t=&tabelas_nucleo[tabelas_usadas++];
        memset(t,0,PAGINA);diretorio_nucleo[d]=(uint32_t)(uintptr_t)t|PRESENTE|ESCRITA;
    }else t=(tabela*)(uintptr_t)(diretorio_nucleo[d]&~0xfffu);
    (*t)[i]=(endereco&~0xfffu)|PRESENTE|ESCRITA; // Apenas supervisor.
    return true;
}
bool paginacao_mmio(uint32_t e){
    if(e<0x80000000u||e%PAGINA)return false;
    for(unsigned i=0;i<NATIVOS_MAX;i++)if(processo_ativo[i])return false;
    unsigned d=e>>22,i=(e>>12)&1023u;
    if(diretorio_nucleo[d]&PRESENTE){
        tabela *t=(tabela*)(uintptr_t)(diretorio_nucleo[d]&~0xfffu);
        if((*t)[i]&PRESENTE)return false;
    }
    if(!identidade(e))return false;
    tabela *t=(tabela*)(uintptr_t)(diretorio_nucleo[d]&~0xfffu);
    (*t)[i]|=0x18u; // PWT e PCD: memória de dispositivo não cacheável.
    __asm__ volatile("invlpg (%0)"::"r"(e):"memory");return true;
}
bool paginacao_iniciar(const informacao_multiboot *mb){
    if((uintptr_t)fim_nucleo>=LIMITE_IDENTIDADE||!(mb->flags&1)||mb->mem_upper<31*1024)return false;
    memset(diretorio_nucleo,0,PAGINA);
    for(uint32_t p=PAGINA;p<LIMITE_IDENTIDADE;p+=PAGINA)if(!identidade(p))return false;
    uint64_t fim=mb->framebuffer_addr+(uint64_t)mb->framebuffer_pitch*mb->framebuffer_height;
    for(uint64_t p=mb->framebuffer_addr&~4095ull;p<fim;p+=PAGINA)if(!identidade((uint32_t)p))return false;
    uint32_t cr0,base=(uint32_t)(uintptr_t)diretorio_nucleo;
    __asm__ volatile("mov %0,%%cr3"::"r"(base):"memory");
    __asm__ volatile("mov %%cr0,%0":"=r"(cr0));
    cr0|=0x80010008u; // PG, WP e TS (sem estado FPU de usuário nesta versão).
    __asm__ volatile("mov %0,%%cr0"::"r"(cr0):"memory");
    return true;
}
static void desmapear(unsigned slot,unsigned i){
    uint32_t e=tabelas_usuario[slot][i];tabelas_usuario[slot][i]=0;invalidar(slot,i);
    if(e&PRESENTE)quadro_liberar(e&~0xfffu);
}
void paginacao_encerrar(unsigned slot){
    if(slot>=NATIVOS_MAX||!processo_ativo[slot])return;
    for(unsigned i=0;i<(USUARIO_IMAGEM_FIM-USUARIO_CODIGO)/PAGINA;i++)desmapear(slot,i);
    memset(grupos[slot],0,sizeof grupos[slot]);processo_ativo[slot]=false;
}
static bool mapear(unsigned slot,unsigned i,unsigned flags){
    uint32_t e=quadro_alocar();if(!e)return false;
    tabelas_usuario[slot][i]=e|PRESENTE|USUARIO|flags;invalidar(slot,i);return true;
}
bool paginacao_processo(unsigned slot,const void *codigo,size_t tamanho){
    if(slot>=NATIVOS_MAX||!codigo||!tamanho||tamanho>PAGINA||processo_ativo[slot])return false;
    memcpy(diretorios[slot],diretorio_nucleo,PAGINA);
    memset(tabelas_usuario[slot],0,PAGINA);memset(grupos[slot],0,sizeof grupos[slot]);
    diretorios[slot][USUARIO_CODIGO>>22]=(uint32_t)(uintptr_t)tabelas_usuario[slot]|PRESENTE|ESCRITA|USUARIO;
    processo_ativo[slot]=true;
    if(!mapear(slot,0,0)||!mapear(slot,1,ESCRITA)||!mapear(slot,3,ESCRITA)){paginacao_encerrar(slot);return false;}
    memcpy((void*)(uintptr_t)(tabelas_usuario[slot][0]&~0xfffu),codigo,tamanho);
    return true;
}
bool paginacao_carregar_imagem(unsigned slot,const uint8_t *dados,const uint8_t *permissoes){
    if(slot>=NATIVOS_MAX||!processo_ativo[slot]||!dados||!permissoes)return false;
    unsigned inicio=(USUARIO_IMAGEM-USUARIO_CODIGO)/PAGINA;
    for(unsigned i=0;i<USUARIO_IMAGEM_PAGINAS;i++)if(tabelas_usuario[slot][inicio+i])return false;
    for(unsigned i=0;i<USUARIO_IMAGEM_PAGINAS;i++){
        if(!permissoes[i])continue;
        if(!mapear(slot,inicio+i,(permissoes[i]&2u)?ESCRITA:0)){
            for(unsigned j=0;j<i;j++)desmapear(slot,inicio+j);
            return false;
        }
        memcpy((void*)(uintptr_t)(tabelas_usuario[slot][inicio+i]&~0xfffu),dados+i*PAGINA,PAGINA);
    }
    return true;
}
uint32_t paginacao_diretorio(unsigned slot){return slot<NATIVOS_MAX&&processo_ativo[slot]?(uint32_t)(uintptr_t)diretorios[slot]:0;}
int32_t paginacao_alocar(unsigned slot,uint32_t n){
    if(slot>=NATIVOS_MAX||!processo_ativo[slot]||!n||n>USUARIO_HEAP_PAGINAS)return -22;
    for(unsigned i=0;i+n<=USUARIO_HEAP_PAGINAS;i++){
        unsigned j=0;while(j<n&&!grupos[slot][i+j])j++;
        if(j!=n){i+=j;continue;}
        for(j=0;j<n;j++)if(!mapear(slot,4+i+j,ESCRITA)){
            while(j)desmapear(slot,4+i+--j);
            return -12;
        }
        grupos[slot][i]=(uint8_t)n;for(j=1;j<n;j++)grupos[slot][i+j]=255;
        return (int32_t)(USUARIO_HEAP+i*PAGINA);
    }
    return -12;
}
int32_t paginacao_liberar(unsigned slot,uint32_t e,uint32_t n){
    if(slot>=NATIVOS_MAX||!processo_ativo[slot]||e<USUARIO_HEAP||e>=USUARIO_HEAP_FIM||(e-USUARIO_HEAP)%PAGINA||!n||n>USUARIO_HEAP_PAGINAS)return -22;
    unsigned i=(e-USUARIO_HEAP)/PAGINA;
    if(grupos[slot][i]!=n||i+n>USUARIO_HEAP_PAGINAS)return -22;
    for(unsigned j=0;j<n;j++){desmapear(slot,4+i+j);grupos[slot][i+j]=0;}
    return 0;
}
int32_t paginacao_liberar_bloco(unsigned slot,uint32_t e){
    if(slot>=NATIVOS_MAX||e<USUARIO_HEAP||e>=USUARIO_HEAP_FIM||(e-USUARIO_HEAP)%PAGINA)return -22;
    return paginacao_liberar(slot,e,grupos[slot][(e-USUARIO_HEAP)/PAGINA]);
}
static bool validar(uint32_t e,uint32_t n,bool escrita){
    if(!n||n>256||e<USUARIO_CODIGO||e>=USUARIO_IMAGEM_FIM||n>USUARIO_IMAGEM_FIM-e)return false;
    uint32_t cr3=cr3_atual();unsigned slot=0;
    while(slot<NATIVOS_MAX&&(!processo_ativo[slot]||cr3!=(uint32_t)(uintptr_t)diretorios[slot]))slot++;
    if(slot==NATIVOS_MAX)return false;
    unsigned primeiro=(e-USUARIO_CODIGO)/PAGINA,ultimo=(e+n-1-USUARIO_CODIGO)/PAGINA;
    uint32_t flags=PRESENTE|USUARIO|(escrita?ESCRITA:0);
    for(unsigned i=primeiro;i<=ultimo;i++)if((tabelas_usuario[slot][i]&flags)!=flags)return false;
    return true;
}
bool paginacao_leitura_usuario(uint32_t e,uint32_t n){return validar(e,n,false);}
bool paginacao_escrita_usuario(uint32_t e,uint32_t n){return validar(e,n,true);}
// GDT plana com segmentos de anel 0, anel 3 e TSS de 32 bits.
typedef struct __attribute__((packed)){
    uint32_t anterior,esp0,ss0,reservado[22];
    uint16_t armadilha,mapa_io;
} tss32;
_Static_assert(sizeof(tss32)==104,"TSS de 32 bits incompatível");
_Static_assert(offsetof(tss32,mapa_io)==102,"Posição do mapa de E/S incompatível");
typedef struct __attribute__((packed)){uint16_t limite;uint32_t base;} descritor_gdt;
static uint64_t gdt[6] __attribute__((aligned(8)));
static tss32 tss;
static uint8_t pilha_irq[16384] __attribute__((aligned(16)));
void gdt_usuario_iniciar(void){
    memset(&tss,0,sizeof tss);tss.esp0=(uint32_t)(uintptr_t)(pilha_irq+sizeof pilha_irq);tss.ss0=0x10;tss.mapa_io=sizeof tss;
    uint32_t b=(uint32_t)(uintptr_t)&tss;uint32_t l=sizeof tss-1;
    gdt[0]=0;gdt[1]=0x00cf9a000000ffffull;gdt[2]=0x00cf92000000ffffull;
    gdt[3]=0x00cffa000000ffffull;gdt[4]=0x00cff2000000ffffull;
    gdt[5]=(uint64_t)(l&0xffffu)|((uint64_t)(b&0xffffu)<<16)|((uint64_t)((b>>16)&255u)<<32)|(0x89ull<<40)|((uint64_t)((l>>16)&15u)<<48)|((uint64_t)(b>>24)<<56);
    descritor_gdt desc={sizeof gdt-1,(uint32_t)(uintptr_t)gdt};
    __asm__ volatile("lgdt %0"::"m"(desc):"memory");
    uint16_t seletor=0x28;__asm__ volatile("ltr %0"::"r"(seletor):"memory");
}
