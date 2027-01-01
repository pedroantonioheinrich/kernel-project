#ifndef CONSOLE_USUARIO_H
#define CONSOLE_USUARIO_H
#include "comum.h"
#define CONSOLE_MAX 255u
enum {CONSOLE_DONO_NATIVO=1,CONSOLE_DONO_P=2};
/* Uma sessão de entrada de linha; dono nativo é o slot, dono P é o PID. */
int32_t console_usuario_abrir(unsigned tipo,uint32_t dono);
int32_t console_usuario_status(unsigned tipo,uint32_t dono);
int32_t console_usuario_ler(unsigned tipo,uint32_t dono,char *buf,unsigned cap);
bool console_usuario_liberar(unsigned tipo,uint32_t dono);
const char *console_usuario_edicao(void);
void console_usuario_cancelar(void);
bool console_usuario_tecla(uint16_t tecla);
#endif
