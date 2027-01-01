#ifndef FAT_H
#define FAT_H
#include "comum.h"

typedef struct {
    char nome[13];
    uint32_t tamanho;
    uint32_t grupo;
    bool pasta;
} entrada_fat;

typedef bool (*fat_visitar)(const entrada_fat *, void *);
bool fat_montar(void);
bool fat_abrir(const char *caminho, entrada_fat *entrada);
bool fat_listar(const entrada_fat *pasta, fat_visitar visita, void *ctx);
bool fat_ler(const entrada_fat *arquivo, void *buffer, uint32_t limite);
uint32_t fat_setores(void);
unsigned fat_tipo(void);
uint32_t fat_inicio(void);
const char *fat_erro(void);
#endif
