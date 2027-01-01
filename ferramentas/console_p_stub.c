/* Testes host da VM que não usam entrada: nenhum teclado real é consultado. */
#include "console_usuario.h"
int32_t console_usuario_abrir(unsigned tipo,uint32_t dono){(void)tipo;(void)dono;return -16;}
int32_t console_usuario_ler(unsigned tipo,uint32_t dono,char *buf,unsigned cap){(void)tipo;(void)dono;(void)buf;(void)cap;return -11;}
bool console_usuario_liberar(unsigned tipo,uint32_t dono){(void)tipo;(void)dono;return false;}
