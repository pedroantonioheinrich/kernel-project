#include "paginacao.h"
#include "ram_mapa.h"
#define PRESENTE 1u
#define ESCRITA 2u
#define USUARIO 4u
#define TABELAS_NUCLEO 80
#define LIMITE_IDENTIDADE RAM_PISO
typedef uint32_t tabela[1024];
static tabela diretorio_nucleo __attribute__((aligned(PAGINA)));
static tabela tabelas_nucleo[TABELAS_NUCLEO] __attribute__((aligned(PAGINA)));
static unsigned tabelas_usadas;
static tabela diretorios[NATIVOS_MAX] __attribute__((aligned(PAGINA)));
static tabela tabelas_usuario[NATIVOS_MAX] __attribute__((aligned(PAGINA)));
// Reserva interna de segurança e RAM disponível acima de 32 MiB.
#define QUADROS_RESERVA 512u
static uint8_t reserva[QUADROS_RESERVA][PAGINA] __attribute__((aligned(PAGINA)));
static uint8_t estados[RAM_QUADROS];
static uint32_t quadros_total,quadros_livres,cursor_quadro;
static uint32_t video_base,video_bytes;
static bool processo_ativo[NATIVOS_MAX];
static uint16_t grupos[NATIVOS_MAX][USUARIO_HEAP_PAGINAS];
static uint16_t grupos_grandes[NATIVOS_MAX][USUARIO_GRANDE_PAGINAS];
_Static_assert(PAGINA==RAM_PAGINA,"Tamanho de página incompatível");
_Static_assert(USUARIO_GRANDE_FIM<=USUARIO_CODIGO+4u*1024*1024u,"Heap grande ultrapassa a tabela do usuário");
static uint32_t cr3_atual(void){uint32_t c;__asm__ volatile("mov %%cr3,%0":"=r"(c));return c;}
static void invalidar(unsigned slot,unsigned i){
    if(cr3_atual()==(uint32_t)(uintptr_t)diretorios[slot]){
        uint32_t e=USUARIO_CODIGO+i*PAGINA;__asm__ volatile("invlpg (%0)"::"r"(e):"memory");
    }
}
static uint32_t quadro_alocar(void){
    if(!quadros_livres)return 0;
    for(unsigned n=0;n<RAM_QUADROS;n++){
        unsigned i=cursor_quadro;cursor_quadro=(cursor_quadro+1)%RAM_QUADROS;
        if(estados[i]!=RAM_LIVRE)continue;
        estados[i]=RAM_USADO;quadros_livres--;uint32_t e=i*PAGINA;memset((void*)(uintptr_t)e,0,PAGINA);return e;
    }return 0;
}
static void quadro_liberar(uint32_t endereco){
    if(endereco>=RAM_TETO||endereco%PAGINA)return;
    unsigned i=endereco/PAGINA;
    if(estados[i]==RAM_USADO){memset((void*)(uintptr_t)endereco,0,PAGINA);estados[i]=RAM_LIVRE;quadros_livres++;if(i<cursor_quadro)cursor_quadro=i;}
}
uint32_t paginacao_quadros_total(void){return quadros_total;}
uint32_t paginacao_quadros_livres(void){return quadros_livres;}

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
/* Reserva contígua do back-buffer de alta resolução antes de ativar
 * paginação, usando somente RAM validada pelo mapa Multiboot. Não pertence
 * ao pool de páginas dos processos. Framebuffer de hardware é excluído. */
void *paginacao_reservar_video(const informacao_multiboot *mb,uint32_t bytes){
    if(!mb||!bytes||bytes>1920u*1080u*4u||video_base||!(mb->flags&(1u<<6))||
       ((mb->flags&(1u<<3))&&mb->mods_count)||mb->mmap_addr<PAGINA||mb->mmap_addr>=RAM_PISO||
       mb->mmap_length>RAM_PISO-mb->mmap_addr)return 0;
    memset(estados,0,sizeof estados);
    if(!ram_mapa_ler((const void*)(uintptr_t)mb->mmap_addr,mb->mmap_length,estados))return 0;
    uint64_t fb_bytes=(uint64_t)mb->framebuffer_pitch*mb->framebuffer_height;
    ram_mapa_reservar(estados,mb->framebuffer_addr,fb_bytes);
    ram_mapa_reservar(estados,(uintptr_t)mb,sizeof *mb);
    unsigned n=(bytes+PAGINA-1)/PAGINA,seq=0;
    for(unsigned i=RAM_PISO/PAGINA;i<RAM_QUADROS;i++){
        if(estados[i]==RAM_LIVRE){
            if(++seq==n){
                video_base=(i+1-n)*PAGINA;video_bytes=n*PAGINA;
                memset((void*)(uintptr_t)video_base,0,video_bytes);
                return (void*)(uintptr_t)video_base;
            }
        }else seq=0;
    }
    return 0;
}
bool paginacao_iniciar(const informacao_multiboot *mb){
    if(!mb||(uintptr_t)fim_nucleo>=LIMITE_IDENTIDADE||!(mb->flags&1)||mb->mem_upper<31*1024)return false;
    memset(diretorio_nucleo,0,PAGINA);memset(estados,0,sizeof estados);tabelas_usadas=0;
    for(uint32_t p=PAGINA;p<LIMITE_IDENTIDADE;p+=PAGINA)if(!identidade(p))return false;
    uint64_t fb_bytes=(uint64_t)mb->framebuffer_pitch*mb->framebuffer_height;
    uint64_t fim=mb->framebuffer_addr+fb_bytes;
    if(fim<mb->framebuffer_addr||fim>0x100000000ull)return false;
    // GRUB entrega o mapa antes da paginação. Se módulos ou metadados
    // incomuns forem encontrados, conservamos somente a reserva interna.
    bool mapa_ok=(mb->flags&(1u<<6))&&(!(mb->flags&(1u<<3))||!mb->mods_count)&&
        mb->mmap_addr>=PAGINA&&mb->mmap_addr<RAM_PISO&&mb->mmap_length<=RAM_PISO-mb->mmap_addr&&
        ram_mapa_ler((const void*)(uintptr_t)mb->mmap_addr,mb->mmap_length,estados);
    if(!mapa_ok)memset(estados+RAM_PISO/PAGINA,0,RAM_QUADROS-RAM_PISO/PAGINA);
    if(video_base){
        if(!mapa_ok||video_base<RAM_PISO||video_bytes>RAM_TETO-video_base||
           ((uint64_t)video_base<fim&&mb->framebuffer_addr<(uint64_t)video_base+video_bytes))return false;
        for(unsigned p=video_base/PAGINA;p<(video_base+video_bytes)/PAGINA;p++)if(estados[p]!=RAM_LIVRE)return false;
        ram_mapa_reservar(estados,video_base,video_bytes);
        for(uint32_t p=video_base;p<video_base+video_bytes;p+=PAGINA)if(!identidade(p))return false;
        serial_texto("VÍDEO: back-buffer reservado ");serial_numero(video_bytes);serial_linha(" bytes.");
    }
    ram_mapa_reservar(estados,mb->framebuffer_addr,fb_bytes);
    ram_mapa_reservar(estados,(uintptr_t)mb,sizeof *mb);
    for(uint32_t i=RAM_PISO/PAGINA;i<RAM_QUADROS;i++)if(estados[i]==RAM_LIVRE&&!identidade(i*PAGINA))return false;
    for(uint64_t p=mb->framebuffer_addr&~4095ull;p<fim;p+=PAGINA)if(!identidade((uint32_t)p))return false;
    uint32_t base_reserva=(uint32_t)(uintptr_t)reserva/PAGINA;
    for(unsigned i=0;i<QUADROS_RESERVA;i++)estados[base_reserva+i]=RAM_LIVRE;
    quadros_total=0;for(unsigned i=0;i<RAM_QUADROS;i++)if(estados[i]==RAM_LIVRE)quadros_total++;
    quadros_livres=quadros_total;cursor_quadro=base_reserva;
    uint32_t cr0,base=(uint32_t)(uintptr_t)diretorio_nucleo;
    __asm__ volatile("mov %0,%%cr3"::"r"(base):"memory");
    __asm__ volatile("mov %%cr0,%0":"=r"(cr0));
    cr0|=0x80010008u; // PG, WP e TS; FPU habilitada explicitamente pelo escalonador.
    __asm__ volatile("mov %0,%%cr0"::"r"(cr0):"memory");
    serial_texto("RAM FISICA: ");serial_numero(quadros_total);serial_linha(" quadros gerenciados");
    serial_linha(mapa_ok?"RAM FISICA: mapa Multiboot validado.":"RAM FISICA: reserva interna (mapa ausente/incompatível).");
    return true;
}
static void desmapear(unsigned slot,unsigned i){
    uint32_t e=tabelas_usuario[slot][i];tabelas_usuario[slot][i]=0;invalidar(slot,i);
    if(e&PRESENTE)quadro_liberar(e&~0xfffu);
}
void paginacao_encerrar(unsigned slot){
    if(slot>=NATIVOS_MAX||!processo_ativo[slot])return;
    for(unsigned i=0;i<(USUARIO_GRANDE_FIM-USUARIO_CODIGO)/PAGINA;i++)desmapear(slot,i);
    memset(grupos[slot],0,sizeof grupos[slot]);memset(grupos_grandes[slot],0,sizeof grupos_grandes[slot]);processo_ativo[slot]=false;
}
static bool mapear(unsigned slot,unsigned i,unsigned flags){
    uint32_t e=quadro_alocar();if(!e)return false;
    tabelas_usuario[slot][i]=e|PRESENTE|USUARIO|flags;invalidar(slot,i);return true;
}
bool paginacao_processo(unsigned slot,const void *codigo,size_t tamanho){
    if(slot>=NATIVOS_MAX||!codigo||!tamanho||tamanho>PAGINA||processo_ativo[slot])return false;
    memcpy(diretorios[slot],diretorio_nucleo,PAGINA);
    memset(tabelas_usuario[slot],0,PAGINA);memset(grupos[slot],0,sizeof grupos[slot]);memset(grupos_grandes[slot],0,sizeof grupos_grandes[slot]);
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
/* BRX2: código puro RO em páginas consecutivas da janela de imagem.
 * Sem cabeçalho executável, sem flags do arquivo, rollback integral. */
bool paginacao_carregar_codigo(unsigned slot,const uint8_t *dados,size_t tamanho){
    if(slot>=NATIVOS_MAX||!processo_ativo[slot]||!dados||!tamanho||tamanho>8u*PAGINA)return false;
    unsigned inicio=(USUARIO_IMAGEM-USUARIO_CODIGO)/PAGINA;
    unsigned n=(unsigned)((tamanho+PAGINA-1)/PAGINA);
    for(unsigned i=0;i<n;i++)if(tabelas_usuario[slot][inicio+i])return false;
    for(unsigned i=0;i<n;i++){
        if(!mapear(slot,inicio+i,0)){while(i)desmapear(slot,inicio+--i);return false;}
        size_t parte=tamanho-i*PAGINA;if(parte>PAGINA)parte=PAGINA;
        uint8_t *d=(uint8_t*)(uintptr_t)(tabelas_usuario[slot][inicio+i]&~0xfffu);
        memcpy(d,dados+i*PAGINA,parte);if(parte<PAGINA)memset(d+parte,0,PAGINA-parte);
    }
    return true;
}
uint32_t paginacao_diretorio(unsigned slot){return slot<NATIVOS_MAX&&processo_ativo[slot]?(uint32_t)(uintptr_t)diretorios[slot]:0;}
static int32_t alocar_area(unsigned slot,uint32_t n,uint32_t base,unsigned limite,uint16_t *g){
    if(!processo_ativo[slot]||!n||n>limite)return -22;
    unsigned primeiro=(base-USUARIO_CODIGO)/PAGINA;
    for(unsigned i=0;i+n<=limite;i++){
        unsigned j=0;while(j<n&&!g[i+j])j++;
        if(j!=n){i+=j;continue;}
        for(j=0;j<n;j++)if(!mapear(slot,primeiro+i+j,ESCRITA)){
            while(j)desmapear(slot,primeiro+i+--j);
            return -12;
        }
        g[i]=(uint16_t)n;for(j=1;j<n;j++)g[i+j]=0xffffu;
        return (int32_t)(base+i*PAGINA);
    }
    return -12;
}
static int32_t liberar_area(unsigned slot,uint32_t e,uint32_t n,uint32_t base,unsigned limite,uint16_t *g){
    if(!processo_ativo[slot]||e<base||e>=base+limite*PAGINA||(e-base)%PAGINA||!n||n>limite)return -22;
    unsigned i=(e-base)/PAGINA,primeiro=(base-USUARIO_CODIGO)/PAGINA;
    if(g[i]!=n||i+n>limite)return -22;
    for(unsigned j=0;j<n;j++){desmapear(slot,primeiro+i+j);g[i+j]=0;}
    return 0;
}
int32_t paginacao_alocar(unsigned slot,uint32_t n){return slot<NATIVOS_MAX?alocar_area(slot,n,USUARIO_HEAP,USUARIO_HEAP_PAGINAS,grupos[slot]):-22;}
int32_t paginacao_liberar(unsigned slot,uint32_t e,uint32_t n){return slot<NATIVOS_MAX?liberar_area(slot,e,n,USUARIO_HEAP,USUARIO_HEAP_PAGINAS,grupos[slot]):-22;}
int32_t paginacao_alocar_grande(unsigned slot,uint32_t n){return slot<NATIVOS_MAX?alocar_area(slot,n,USUARIO_HEAP_GRANDE,USUARIO_GRANDE_PAGINAS,grupos_grandes[slot]):-22;}
int32_t paginacao_liberar_grande(unsigned slot,uint32_t e,uint32_t n){return slot<NATIVOS_MAX?liberar_area(slot,e,n,USUARIO_HEAP_GRANDE,USUARIO_GRANDE_PAGINAS,grupos_grandes[slot]):-22;}
int32_t paginacao_liberar_bloco(unsigned slot,uint32_t e){
    if(slot>=NATIVOS_MAX)return -22;
    if(e>=USUARIO_HEAP&&e<USUARIO_HEAP_FIM&&!(e%PAGINA))return paginacao_liberar(slot,e,grupos[slot][(e-USUARIO_HEAP)/PAGINA]);
    if(e>=USUARIO_HEAP_GRANDE&&e<USUARIO_GRANDE_FIM&&!(e%PAGINA))return paginacao_liberar_grande(slot,e,grupos_grandes[slot][(e-USUARIO_HEAP_GRANDE)/PAGINA]);
    return -22;
}
static bool validar(uint32_t e,uint32_t n,bool escrita){
    if(!n||n>256||e<USUARIO_CODIGO||e>=USUARIO_GRANDE_FIM||n>USUARIO_GRANDE_FIM-e)return false;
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
