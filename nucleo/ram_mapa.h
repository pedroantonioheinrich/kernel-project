#ifndef RAM_MAPA_H
#define RAM_MAPA_H
#include "comum.h"
#define RAM_PAGINA 4096u
#define RAM_PISO 0x02000000u
#define RAM_TETO 0x10000000u
#define RAM_QUADROS (RAM_TETO/RAM_PAGINA)
enum {RAM_RESERVADO=0,RAM_LIVRE=1,RAM_USADO=2};
/* Interpretado antes de ativar a paginação. Apenas páginas totalmente
   contidas em memória disponível e sem sobreposição a regiões reservadas. */
bool ram_mapa_ler(const void *mapa,uint32_t tamanho,uint8_t estados[RAM_QUADROS]);
void ram_mapa_reservar(uint8_t estados[RAM_QUADROS],uint64_t inicio,uint64_t tamanho);
#endif
