#ifndef RTL8139_H
#define RTL8139_H
#include "comum.h"
#define RTL_QUADRO_MAX 1514u
bool rtl_iniciar(void);
bool rtl_ativo(void);
const uint8_t *rtl_mac(void);
bool rtl_enviar(const uint8_t *quadro,unsigned n);
unsigned rtl_receber(uint8_t *quadro,unsigned capacidade);
uint32_t rtl_tx(void);
uint32_t rtl_rx(void);
uint32_t rtl_erros(void);
uint32_t rtl_rx_voltas(void);
#endif
