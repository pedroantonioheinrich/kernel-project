#include "comum.h"
void *memcpy(void *d,const void *s,size_t n){uint8_t *a=d;const uint8_t *b=s;for(size_t i=0;i<n;i++)a[i]=b[i];return d;}
void *memmove(void *d,const void *s,size_t n){uint8_t *a=d;const uint8_t *b=s;if((uintptr_t)a<(uintptr_t)b){for(size_t i=0;i<n;i++)a[i]=b[i];}else{while(n){n--;a[n]=b[n];}}return d;}
void *memset(void *d,int c,size_t n){uint8_t *a=d;while(n--)*a++=(uint8_t)c;return d;}
size_t comprimento(const char *s){size_t n=0;while(s[n])n++;return n;}
int strcmp(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return (unsigned char)*a-(unsigned char)*b;}
void copiar_texto(char *d,const char *s,size_t n){if(!n)return;size_t i=0;while(i+1<n&&s[i]){d[i]=s[i];i++;}d[i]=0;}
static char maiuscula(char c){return c>='a'&&c<='z'?(char)(c-32):c;}
bool iguais_sem_caixa(const char *a,const char *b){while(*a&&maiuscula(*a)==maiuscula(*b)){a++;b++;}return maiuscula(*a)==maiuscula(*b);}
void numero_texto(uint32_t n,char *d){char tmp[11];unsigned i=0;do{tmp[i++]=(char)('0'+n%10);n/=10;}while(n);unsigned j=0;while(i)d[j++]=tmp[--i];d[j]=0;}
void inteiro_texto(int32_t n,char *d){if(n<0){*d++='-';numero_texto(0u-(uint32_t)n,d);}else numero_texto((uint32_t)n,d);}
void serial_iniciar(void){porta_escrever(0x3f9,0);porta_escrever(0x3fb,0x80);porta_escrever(0x3f8,3);porta_escrever(0x3f9,0);porta_escrever(0x3fb,3);porta_escrever(0x3fa,0xc7);porta_escrever(0x3fc,0x0b);}
void serial_char(char c){for(unsigned i=0;i<100000;i++)if(porta_ler(0x3fd)&0x20){porta_escrever(0x3f8,(uint8_t)c);return;}}
void serial_texto(const char *s){while(*s)serial_char(*s++);}
void serial_linha(const char *s){serial_texto(s);serial_char('\n');}
void serial_numero(uint32_t n){char b[12];numero_texto(n,b);serial_texto(b);}
