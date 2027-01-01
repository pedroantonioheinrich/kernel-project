#ifndef FURYA_P_JSON_H
#define FURYA_P_JSON_H
#ifdef FURYA_P_ELF
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#else
#include "comum.h"
#endif
enum {P_JSON_OK=0,P_JSON_INVALIDO=-1,P_JSON_AUSENTE=-2,P_JSON_TIPO=-3,P_JSON_DUPLICADO=-4,P_JSON_TEXTO=-5};
bool p_json_valido(const char *s);
int p_json_tamanho(const char *s);
int p_json_campo(const char *s,const char *chave,char *saida,unsigned cap);
int p_json_indice(const char *s,unsigned i,char *saida,unsigned cap);
#endif
