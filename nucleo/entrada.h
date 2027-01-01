#ifndef ENTRADA_H
#define ENTRADA_H
#include "comum.h"
enum {TECLA_CIMA=256,TECLA_BAIXO,TECLA_ESQUERDA,TECLA_DIREITA,TECLA_DELETE,TECLA_PGUP,TECLA_PGDN,TECLA_HOME,TECLA_END,TECLA_ESC,TECLA_F1=300,TECLA_F2,TECLA_F3,TECLA_F4,TECLA_F5,TECLA_F6,TECLA_F7,TECLA_F8,TECLA_F9,TECLA_F10,TECLA_F11,TECLA_F12,TECLA_CTRL_A=330,TECLA_CTRL_E,TECLA_CTRL_U,TECLA_CTRL_C,TECLA_CTRL_S,TECLA_CTRL_F,TECLA_CTRL_Z,TECLA_CTRL_Y,TECLA_CTRL_B,TECLA_CTRL_W,TECLA_CTRL_TAB,TECLA_CTRL_J,TECLA_CTRL_ESPACO,TECLA_CTRL_T,TECLA_CTRL_L,TECLA_CTRL_R};
typedef struct{int x,y;bool esquerdo;bool disponivel;uint32_t versao;} estado_mouse;
void entrada_iniciar(int largura,int altura);
void entrada_tratar_byte(void);
uint16_t teclado_ler(void);
void teclado_layout(bool brasileiro);
bool teclado_abnt(void);
estado_mouse mouse_estado(void);
bool mouse_ativo(void);
#endif
