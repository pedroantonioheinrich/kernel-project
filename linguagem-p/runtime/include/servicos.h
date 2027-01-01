#ifndef FURYA_P_SERVICOS_H
#define FURYA_P_SERVICOS_H
#include_next "servicos.h"
/* Nomes públicos do frontend original, adaptados ao runtime ELF. */
#define ler_arquivo lp_ler_arquivo
#define escrever_arquivo lp_escrever_arquivo
#define requisitar lp_requisitar
#define agora lp_agora
#define aleatorio lp_aleatorio
#endif
