#ifndef MIDIA_FAT_H
#define MIDIA_FAT_H
#include "comum.h"
void midia_fat_status(void);
void midia_fat_listar(const char *caminho);
void midia_fat_ver(const char *caminho);
bool midia_fat_texto(const char *caminho,char *saida,unsigned capacidade);
bool midia_fat_copiar(const char *origem,const char *destino);
bool midia_fat_instalar(const char *origem,const char *nome);
const char *midia_fat_erro(void);
#endif
