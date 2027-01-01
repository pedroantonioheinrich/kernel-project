#include "arquitetura.h"
#include "entrada.h"
typedef struct __attribute__((packed)){uint16_t baixa,seletor;uint8_t zero,atributos;uint16_t alta;} porta_idt;
typedef struct __attribute__((packed)){uint16_t tamanho;uint32_t base;} descritor_idt;
static porta_idt idt[256];
static volatile uint32_t pulsos;
extern void excecao_padrao(void),irq_relogio(void),irq_teclado(void),irq_mouse(void),irq_espurio(void),chamada_usuario(void);
extern void (*excecoes_tabela[32])(void);
static void instalar_porta(unsigned n,void(*rotina)(void)){
    uintptr_t a=(uintptr_t)rotina;idt[n]=(porta_idt){(uint16_t)a,0x08,0,0x8e,(uint16_t)(a>>16)};
}
void interrupcoes_iniciar(void){
    __asm__ volatile("cli");
    for(unsigned i=0;i<256;i++)instalar_porta(i,excecao_padrao);
    for(unsigned i=0;i<32;i++)instalar_porta(i,excecoes_tabela[i]);
    instalar_porta(128,chamada_usuario);idt[128].atributos=0xee;
    for(unsigned i=32;i<48;i++)instalar_porta(i,irq_espurio);
    instalar_porta(32,irq_relogio);instalar_porta(33,irq_teclado);instalar_porta(44,irq_mouse);
    descritor_idt desc={sizeof(idt)-1,(uint32_t)(uintptr_t)idt};
    __asm__ volatile("lidt %0"::"m"(desc):"memory");
    porta_escrever(0x20,0x11);espera_io();porta_escrever(0xa0,0x11);espera_io();
    porta_escrever(0x21,0x20);espera_io();porta_escrever(0xa1,0x28);espera_io();
    porta_escrever(0x21,0x04);espera_io();porta_escrever(0xa1,0x02);espera_io();
    porta_escrever(0x21,0x01);espera_io();porta_escrever(0xa1,0x01);espera_io();
    porta_escrever(0x21,0xff);porta_escrever(0xa1,0xff);
    uint16_t div=1193182u/FREQUENCIA_RELOGIO;porta_escrever(0x43,0x36);
    porta_escrever(0x40,(uint8_t)div);porta_escrever(0x40,(uint8_t)(div>>8));
}
void interrupcoes_ativar(void){porta_escrever(0x21,0xf8);porta_escrever(0xa1,0xef);__asm__ volatile("sti":::"memory");}
void tratar_relogio(void){pulsos++;porta_escrever(0x20,0x20);}
void tratar_entrada(uint32_t irq){
    entrada_tratar_byte();if(irq>=8)porta_escrever(0xa0,0x20);porta_escrever(0x20,0x20);
}
uint32_t relogio_pulsos(void){return pulsos;}
uint32_t relogio_segundos(void){return pulsos/FREQUENCIA_RELOGIO;}
void falha_processador(void){serial_linha("ERRO: exceção do processador. Núcleo interrompido.");for(;;)__asm__ volatile("cli; hlt");}
