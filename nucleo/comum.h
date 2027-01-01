#ifndef COMUM_H
#define COMUM_H
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
static inline void porta_escrever(uint16_t p,uint8_t v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static inline uint8_t porta_ler(uint16_t p){uint8_t v;__asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
static inline void espera_io(void){porta_escrever(0x80,0);}
static inline uint32_t suspender_interrupcoes(void){uint32_t f;__asm__ volatile("pushfl; popl %0; cli":"=r"(f)::"memory");return f;}
static inline void restaurar_interrupcoes(uint32_t f){if(f&0x200)__asm__ volatile("sti":::"memory");}
void serial_iniciar(void);
void serial_char(char c);
void serial_texto(const char *s);
void serial_linha(const char *s);
void serial_numero(uint32_t n);
void numero_texto(uint32_t n,char *destino);
void inteiro_texto(int32_t n,char *destino);
void copiar_texto(char *dest,const char *src,size_t limite);
bool iguais_sem_caixa(const char *a,const char *b);
size_t comprimento(const char *s);
void *memcpy(void *dest,const void *src,size_t n);
void *memmove(void *dest,const void *src,size_t n);
void *memset(void *dest,int c,size_t n);
int strcmp(const char *a,const char *b);
#endif
