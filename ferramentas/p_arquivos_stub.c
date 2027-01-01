/* Compilador/VM hospedados para testes sem acesso ao BRFS. */
#include "p_interno.h"
int32_t p_fs_ler(const char *fonte,const char *nome,char *saida,unsigned cap){(void)fonte;(void)nome;(void)saida;(void)cap;return -2;}
int32_t p_fs_escrever(const char *fonte,const char *nome,const char *dados,unsigned n){(void)fonte;(void)nome;(void)dados;(void)n;return -5;}
int32_t p_fs_existe(const char *fonte,const char *nome){(void)fonte;(void)nome;return 0;}

int32_t p_fs_listar(const char *fonte,char *saida,unsigned cap){(void)fonte;if(saida&&cap)saida[0]=0;return 0;}
int32_t p_fs_remover(const char *fonte,const char *nome){(void)fonte;(void)nome;return -2;}
int32_t p_fs_renomear(const char *fonte,const char *origem,const char *destino){(void)fonte;(void)origem;(void)destino;return -2;}
int32_t p_fs_anexar(const char *fonte,const char *nome,const char *dados,unsigned n){(void)fonte;(void)nome;(void)dados;(void)n;return -5;}

int32_t p_fs_tamanho(const char *fonte,const char *nome){(void)fonte;(void)nome;return -2;}
int32_t p_fs_ler_trecho(const char *fonte,const char *nome,unsigned off,unsigned max,char *saida,unsigned cap){(void)fonte;(void)nome;(void)off;(void)max;(void)saida;(void)cap;return -2;}
