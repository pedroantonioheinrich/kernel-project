/* Compilador/VM hospedados para testes sem acesso ao BRFS. */
#include "p_interno.h"
int32_t p_fs_ler(const char *fonte,const char *nome,char *saida,unsigned cap){(void)fonte;(void)nome;(void)saida;(void)cap;return -2;}
int32_t p_fs_escrever(const char *fonte,const char *nome,const char *dados,unsigned n){(void)fonte;(void)nome;(void)dados;(void)n;return -5;}
int32_t p_fs_existe(const char *fonte,const char *nome){(void)fonte;(void)nome;return 0;}
