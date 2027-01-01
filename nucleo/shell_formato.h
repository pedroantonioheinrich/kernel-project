#ifndef SHELL_FORMATO_H
#define SHELL_FORMATO_H
#include "comum.h"
enum {SHELL_FMT_OK,SHELL_FMT_MODELO,SHELL_FMT_VALOR,SHELL_FMT_LIMITE};
unsigned shell_formatar(const char *modelo,unsigned n,char *const *args,char *saida,unsigned cap);
#endif
