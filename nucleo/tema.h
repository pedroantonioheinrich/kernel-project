#ifndef TEMA_FURYA_H
#define TEMA_FURYA_H
#include "video.h"
/* Paletas de interface; imagens e superfícies de apps não são modificadas. */
typedef enum {COR_FUNDO,COR_SUPERFICIE,COR_SUPERFICIE2,COR_TEXTO,COR_SUAVE,COR_ACENTO,COR_AZUL,COR_BORDA,COR_DESTAQUE,COR_ERRO} tema_indice;
uint32_t tema_cor(tema_indice i);
uint32_t tema_variar(uint32_t cor);
void tema_carregar(void);
const char *tema_nome(void);
int tema_definir(const char *nome);
unsigned papel_indice(void);
const char *papel_nome(void);
int papel_definir(const char *nome);
#define TEMA_FUNDO tema_cor(COR_FUNDO)
#define TEMA_SUPERFICIE tema_cor(COR_SUPERFICIE)
#define TEMA_SUPERFICIE2 tema_cor(COR_SUPERFICIE2)
#define TEMA_TEXTO tema_cor(COR_TEXTO)
#define TEMA_SUAVE tema_cor(COR_SUAVE)
#define TEMA_ACENTO tema_cor(COR_ACENTO)
#define TEMA_AZUL tema_cor(COR_AZUL)
#define TEMA_BORDA tema_cor(COR_BORDA)
#define TEMA_DESTAQUE tema_cor(COR_DESTAQUE)
#define TEMA_ERRO tema_cor(COR_ERRO)
#endif
