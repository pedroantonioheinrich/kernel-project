#ifndef FURYA_CLIPBOARD_H
#define FURYA_CLIPBOARD_H
#include "comum.h"
#define CLIPBOARD_MAX 8192u
/* Texto privado da sessão virtual, jamais sincronizado com o hospedeiro. */
bool clipboard_gravar(const char *texto,unsigned n);
const char *clipboard_ler(unsigned *n);
void clipboard_limpar(void);
#endif
