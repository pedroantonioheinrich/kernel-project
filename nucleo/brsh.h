#ifndef BRSH_NATIVO_H
#define BRSH_NATIVO_H
#include "comum.h"
void brsh_iniciar(void);
void brsh_atualizar(void);
void brsh_tecla(uint16_t tecla);
void brsh_desenhar(int x,int y,int largura,int altura,bool ativo);
void brsh_escrever(const char *s);
void brsh_linha(const char *s);
void brsh_numero(uint32_t n);
void brsh_limpar(void);
bool brsh_pasta_em_uso(const char *caminho);
bool brsh_console_disponivel(void);
#endif
