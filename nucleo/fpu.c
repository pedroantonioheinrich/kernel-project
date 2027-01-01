#include "fpu.h"
#include "paginacao.h"

/* FXSAVE/FXRSTOR: a área de 512 bytes de cada processo é alinhada a 16.
   O kernel é compilado sem uso implícito de ponto flutuante. */
typedef struct __attribute__((aligned(16))) {uint8_t bytes[512];} estado_fpu;
_Static_assert(sizeof(estado_fpu)==512&&_Alignof(estado_fpu)>=16,"Estado FPU inválido");
static estado_fpu inicial,estados[NATIVOS_MAX];
static unsigned recursos;
static bool existe_cpuid(void){
    uint32_t a,b;
    __asm__ volatile("pushfl; popl %0":"=r"(a));
    uint32_t t=a^(1u<<21);
    __asm__ volatile("pushl %0; popfl"::"r"(t):"cc","memory");
    __asm__ volatile("pushfl; popl %0":"=r"(b));
    __asm__ volatile("pushl %0; popfl"::"r"(a):"cc","memory");
    return ((a^b)&(1u<<21))!=0;
}
static uint32_t cpu_edx(void){
    uint32_t a,b,c,d;
    if(!existe_cpuid())return 0;
    __asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"0"(0),"2"(0));
    if(a<1)return 0;
    __asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"0"(1),"2"(0));
    return d;
}
static void bloquear(void){
    uint32_t cr0;__asm__ volatile("mov %%cr0,%0":"=r"(cr0));cr0|=8u;
    __asm__ volatile("mov %0,%%cr0"::"r"(cr0):"memory");
}
void fpu_iniciar(void){
    recursos=0;uint32_t d=cpu_edx();
    const uint32_t necessario=(1u<<0)|(1u<<24)|(1u<<25); // x87, FXSR, SSE.
    if((d&necessario)!=necessario){bloquear();serial_linha("FPU: indisponível (CPU sem FXSR/SSE).");return;}
    uint32_t cr0,cr4;
    __asm__ volatile("mov %%cr0,%0":"=r"(cr0));
    cr0=(cr0&~((1u<<2)|(1u<<3)))|(1u<<1)|(1u<<5); // EM=0, TS=0, MP=1, NE=1.
    __asm__ volatile("mov %0,%%cr0"::"r"(cr0):"memory");
    __asm__ volatile("mov %%cr4,%0":"=r"(cr4));cr4|=(1u<<9)|(1u<<10);
    __asm__ volatile("mov %0,%%cr4"::"r"(cr4):"memory"); // OSFXSR, OSXMMEXCPT.
    const uint32_t mxcsr=0x1f80u;
    /* FNINIT não apaga os dados físicos dos registradores x87. Preencher
       a pilha com zeros antes do segundo FNINIT evita dados residuais. */
    __asm__ volatile("fninit; fldz; fldz; fldz; fldz; fldz; fldz; fldz; fldz; fninit; "
                     "xorps %%xmm0,%%xmm0; xorps %%xmm1,%%xmm1; xorps %%xmm2,%%xmm2; xorps %%xmm3,%%xmm3; "
                     "xorps %%xmm4,%%xmm4; xorps %%xmm5,%%xmm5; xorps %%xmm6,%%xmm6; xorps %%xmm7,%%xmm7; "
                     "ldmxcsr %0"::"m"(mxcsr):"memory");
    __asm__ volatile("fxsave %0":"=m"(inicial)::"memory");
    recursos=FPU_X87|FPU_SSE|((d&(1u<<26))?FPU_SSE2:0);
    bloquear();
    serial_linha((recursos&FPU_SSE2)?"FPU: x87, SSE e SSE2 com contexto privado.":"FPU: x87 e SSE com contexto privado.");
}
unsigned fpu_recursos(void){return recursos;}
void fpu_novo(unsigned slot){if(recursos&&slot<NATIVOS_MAX)memcpy(&estados[slot],&inicial,sizeof inicial);}
void fpu_restaurar(unsigned slot){
    if(!recursos||slot>=NATIVOS_MAX)return;
    __asm__ volatile("clts; fxrstor %0"::"m"(estados[slot]):"memory");
}
void fpu_salvar(unsigned slot){
    if(!recursos||slot>=NATIVOS_MAX)return;
    __asm__ volatile("fxsave %0":"=m"(estados[slot])::"memory");bloquear();
}
void fpu_limpar(unsigned slot){if(slot<NATIVOS_MAX)memset(&estados[slot],0,sizeof estados[slot]);}
