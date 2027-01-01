#include "executavel.h"
#include "win32.h"
// Carregadores estáticos PE32 e ELF32; apenas a faixa de imagem do nosso ABI.
#define CAP (USUARIO_IMAGEM_PAGINAS*PAGINA)
#define CAP_ARQUIVO 65535u
#define CAP_PE (CAP-PAGINA)
static imagem_exec img;
static const char *erro="";
static const imagem_exec *falha(const char *s){erro=s;return 0;}
const char *executavel_erro(void){return erro;}
static uint16_t u16(const uint8_t *p){return (uint16_t)(p[0]|((uint16_t)p[1]<<8));}
static uint32_t u32(const uint8_t *p){return (uint32_t)u16(p)|((uint32_t)u16(p+2)<<16);}
static void w32(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(i*8));}
static bool faixa(uint32_t off,uint32_t tam,uint32_t limite){return off<=limite&&tam<=limite-off;}
static bool potencia(uint32_t n){return n&&!(n&(n-1));}
static bool mapear(uint32_t off,uint32_t mem,const uint8_t *p,uint32_t n,unsigned perm,uint32_t cap){
    if(!mem||off%PAGINA||n>mem||!faixa(off,mem,cap)||(perm&(EXEC_W|EXEC_X))==(EXEC_W|EXEC_X)||!(perm&EXEC_R))return false;
    unsigned primeiro=off/PAGINA,ultimo=(off+mem-1)/PAGINA;
    for(unsigned i=primeiro;i<=ultimo;i++)if(img.permissoes[i])return false;
    for(unsigned i=primeiro;i<=ultimo;i++)img.permissoes[i]=(uint8_t)perm;
    if(n)memcpy(img.dados+off,p,n);
    return true;
}
static bool mapeado(uint32_t off,uint32_t n,uint32_t cap){
    if(!n||!faixa(off,n,cap))return false;
    for(unsigned i=off/PAGINA;i<=(off+n-1)/PAGINA;i++)if(!img.permissoes[i])return false;
    return true;
}
static const char *string_img(uint32_t off,uint32_t cap){
    for(unsigned i=0;i<64;i++){if(!mapeado(off,1,cap))return 0;if(!img.dados[off])return (const char*)img.dados+off-i;off++;}
    return 0;
}
static const imagem_exec *elf(const uint8_t *p,uint32_t n){
    if(n<52||p[0]!=0x7f||p[1]!='E'||p[2]!='L'||p[3]!='F'||p[4]!=1||p[5]!=1||p[6]!=1||
       u16(p+16)!=2||u16(p+18)!=3||u32(p+20)!=1||u16(p+40)!=52||u16(p+42)!=32)return falha("ELF32: cabeçalho x86 estático inválido.");
    unsigned np=u16(p+44);uint32_t ph=u32(p+28),entrada=u32(p+24);
    if(!np||np>8||!faixa(ph,np*32u,n))return falha("ELF32: tabela de segmentos inválida.");
    bool executavel=false;
    for(unsigned i=0;i<np;i++){
        const uint8_t *s=p+ph+i*32;uint32_t t=u32(s),off=u32(s+4),va=u32(s+8),arq=u32(s+16),mem=u32(s+20),f=u32(s+24),a=u32(s+28);
        if(t==0||t==0x6474e551u)continue; // NULL e GNU_STACK (não mapeiam segmentos).
        if(t!=1)return falha("ELF32: somente segmentos PT_LOAD estáticos.");
        if(!mem&&!arq)continue;
        if(va<USUARIO_IMAGEM||!faixa(off,arq,n)||arq>mem||(f&~7u)||(a>1&&(!potencia(a)||(arq&&((va^off)&(a-1)))))||
           !mapear(va-USUARIO_IMAGEM,mem,p+off,arq,((f&4)?EXEC_R:0)|((f&2)?EXEC_W:0)|((f&1)?EXEC_X:0),CAP_PE))
            return falha("ELF32: segmento inválido/sobreposto, fora da imagem ou W+X.");
        if((f&1)&&entrada>=va&&entrada-va<arq)executavel=true;
    }
    if(!executavel)return falha("ELF32: entrada não está em código carregado.");
    img.entrada=entrada;return &img;
}
static bool imports(uint32_t rva,uint32_t tam,uint32_t cap){
    if(!rva&&!tam)return true;
    if(tam<20||tam>320||!mapeado(rva,tam,cap))return false;
    uint32_t patch[64],valor[64];unsigned np=0;bool fim=false;
    for(unsigned i=0;i+20<=tam;i+=20){
        const uint8_t *d=img.dados+rva+i;
        uint32_t oft=u32(d),tempo=u32(d+4),frente=u32(d+8),nome=u32(d+12),iat=u32(d+16);
        if(!oft&&!tempo&&!frente&&!nome&&!iat){fim=true;break;}
        if(tempo||frente||!nome||!iat)return false;
        const char *dll=string_img(nome,cap);if(!dll)return false;
        uint32_t lookup=oft?oft:iat;bool terminou=false;
        if(lookup%4||iat%4)return false;
        for(unsigned j=0;j<64;j++){
            if(!faixa(lookup,j*4+4,cap)||!faixa(iat,j*4+4,cap)||!mapeado(lookup+j*4,4,cap)||!mapeado(iat+j*4,4,cap))return false;
            uint32_t v=u32(img.dados+lookup+j*4);if(!v){terminou=true;break;}
            if(v&0x80000000u||!mapeado(v,2,cap)||np>=64)return false;
            const char *nome_api=string_img(v+2,cap);if(!nome_api)return false;
            int api=win32_buscar(dll,nome_api);if(api<0)return false;
            uint32_t alvo=iat+j*4;
            for(unsigned k=0;k<np;k++)if(patch[k]==alvo)return false;
            // Somente IAT em página não executável; evitar sobrescrever o código.
            if(img.permissoes[alvo/PAGINA]&EXEC_X)return false;
            patch[np]=alvo;valor[np++]=USUARIO_IMAGEM+CAP_PE+(uint32_t)api*16;
        }
        if(!terminou)return false;
    }
    if(!fim)return false;
    for(unsigned i=0;i<np;i++)w32(img.dados+patch[i],valor[i]);

    return true;
}
static void trampolins(void){
    img.permissoes[USUARIO_IMAGEM_PAGINAS-1]=EXEC_R|EXEC_X;
    for(unsigned i=0;i<win32_quantidade();i++){
        const win_api *a=win32_api(i);uint8_t *b=img.dados+CAP_PE+i*16;
        b[0]=0x53;b[1]=0x8d;b[2]=0x5c;b[3]=0x24;b[4]=4;b[5]=0xb8;w32(b+6,a->syscall);
        b[10]=0xcd;b[11]=0x80;b[12]=0x5b;b[13]=0xc2;b[14]=(uint8_t)(a->argumentos*4);b[15]=0;
    }
}
// Realoca referências absolutas de imagens PE32 (HIGHLOW). Valida todo o conjunto antes de alterar.
static bool realocar(uint32_t base,uint32_t rva,uint32_t tam,uint32_t cap,uint32_t import_rva,uint32_t iat_rva){
    if(!rva&&!tam)return base==USUARIO_IMAGEM;
    if(tam<8||tam>4096||rva%4||!mapeado(rva,tam,cap))return false;
    uint32_t alvos[512],valores[512];unsigned quant=0;
    for(uint32_t i=0;i<tam;){
        if(tam-i<8)return false;
        const uint8_t *bloco=img.dados+rva+i;uint32_t pagina=u32(bloco),t=u32(bloco+4);
        if(pagina%PAGINA||pagina>=cap||t<8||t%4||t>tam-i)return false;
        for(uint32_t j=8;j<t;j+=2){
            uint16_t e=u16(bloco+j);unsigned tipo=e>>12;
            if(tipo==0)continue; // IMAGE_REL_BASED_ABSOLUTE: preenchimento.
            if(tipo!=3||quant>=512)return false; // IMAGE_REL_BASED_HIGHLOW somente.
            uint32_t alvo=pagina+(e&4095u);
            if(alvo<PAGINA||alvo%PAGINA>PAGINA-4||!mapeado(alvo,4,cap)||!(img.permissoes[alvo/PAGINA]&(EXEC_W|EXEC_X)))return false;
            if(alvo<rva+tam&&alvo+4>rva)return false;
            if((import_rva&&alvo/PAGINA==import_rva/PAGINA)||(iat_rva&&alvo/PAGINA==iat_rva/PAGINA))return false;
            for(unsigned k=0;k<quant;k++)if(alvo<alvos[k]+4&&alvo+4>alvos[k])return false;
            uint32_t original=u32(img.dados+alvo);
            if(original<base||!mapeado(original-base,1,cap))return false;
            alvos[quant]=alvo;valores[quant++]=USUARIO_IMAGEM+(original-base);
        }
        i+=t;
    }
    if(base!=USUARIO_IMAGEM&&!quant)return false;
    for(unsigned i=0;i<quant;i++)w32(img.dados+alvos[i],valores[i]);
    img.realocacoes=quant;return true;
}

static const imagem_exec *pe(const uint8_t *p,uint32_t n){
    if(n<64||p[0]!='M'||p[1]!='Z')return falha("PE32: cabeçalho MZ inválido.");
    uint32_t peoff=u32(p+60);
    if(!faixa(peoff,24,n)||u32(p+peoff)!=0x4550u)return falha("PE32: assinatura inválida.");
    const uint8_t *coff=p+peoff+4;unsigned ns=u16(coff+2),opts=u16(coff+16),car=u16(coff+18);
    uint32_t opoff=peoff+24;
    if(u16(coff)!=0x14cu||!ns||ns>8||opts<224||!faixa(opoff,opts,n)||!(car&2u)||(car&0x2000u))
        return falha("PE32: apenas executáveis x86, sem DLL.");
    const uint8_t *o=p+opoff;uint32_t entrada=u32(o+16),base=u32(o+28),al=u32(o+32),fa=u32(o+36),cap=u32(o+56),cab=u32(o+60);
    unsigned sub=u16(o+68);uint32_t dirs=u32(o+92);
    if(u16(o)!=0x10bu||base<0x10000u||base%65536u||base>0xffffffffu-cap||al!=PAGINA||!potencia(fa)||fa<512||fa>4096||
       !cap||cap>CAP_PE||cap%PAGINA||!cab||cab%fa||cab>PAGINA||cab>n||dirs<16||(sub!=2&&sub!=3)||
       !faixa(opoff+opts,ns*40u,cab))return falha("PE32: base, alinhamento, tamanho ou subsistema incompatível.");
    for(unsigned i=0;i<16;i++){
        uint32_t r=u32(o+96+8*i),t=u32(o+100+8*i);
        if((r||t)&&i!=1&&i!=5&&i!=12)return falha("PE32: diretório não suportado (TLS/DLL/CLR etc.).");
        if((r||t)&&(!r||!t||!faixa(r,t,cap)))return falha("PE32: diretório fora da imagem.");
    }
    if(!mapear(0,cab,p,cab,EXEC_R,cap))return falha("PE32: cabeçalhos inválidos.");
    bool ok_entrada=false;
    for(unsigned i=0;i<ns;i++){
        const uint8_t *s=p+opoff+opts+i*40;uint32_t mem=u32(s+8),va=u32(s+12),arq=u32(s+16),off=u32(s+20),f=u32(s+36);
        uint32_t total=mem>arq?mem:arq;
        if(!total||va<PAGINA||(arq&&(!faixa(off,arq,n)||off<cab||off%fa||arq%fa))||
           !mapear(va,total,p+(arq?off:0),arq,((f&0x40000000u)?EXEC_R:0)|((f&0x80000000u)?EXEC_W:0)|((f&0x20000000u)?EXEC_X:0),cap))
            return falha("PE32: seção inválida/sobreposta, fora da imagem ou W+X.");
        if((f&0x20000000u)&&entrada>=va&&entrada-va<arq&&(mem==0||entrada-va<mem))ok_entrada=true;
    }
    if(!ok_entrada)return falha("PE32: entrada não está em código carregado.");
    uint32_t rel=u32(o+136),rel_tam=u32(o+140);
    if((rel&&(car&1u))||!realocar(base,rel,rel_tam,cap,u32(o+104),u32(o+192)))
        return falha("PE32: tabela de realocação inválida ou ausente.");
    img.base_preferida=base;
    if(!imports(u32(o+104),u32(o+108),cap))return falha("PE32: tabela de importação ou API Win32 não suportada.");
    trampolins();img.entrada=USUARIO_IMAGEM+entrada;return &img;
}
const imagem_exec *executavel_preparar(unsigned tipo,const void *dados,size_t n){
    if(!dados||!n||n>CAP_ARQUIVO)return falha("Executável fora do limite BRFS3.");
    memset(&img,0,sizeof img);img.tipo=tipo;erro="";
    if(tipo==EXEC_ELF)return elf(dados,(uint32_t)n);
    if(tipo==EXEC_PE)return pe(dados,(uint32_t)n);
    return falha("Formato executável desconhecido.");
}
unsigned executavel_tipo(const char *p){
    size_t n=comprimento(p);if(n<=4)return 0;
    if(iguais_sem_caixa(p+n-4,".elf"))return EXEC_ELF;
    if(iguais_sem_caixa(p+n-4,".exe"))return EXEC_PE;
    return 0;
}
