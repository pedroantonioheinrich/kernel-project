#include "driver.h"
#include "rtl8139.h"
#include "brsh.h"
static void diagnostico(void){
    brsh_escrever("RTL8139: TX ");brsh_numero(rtl_tx());brsh_escrever(" | RX ");brsh_numero(rtl_rx());brsh_escrever(" | erros ");brsh_numero(rtl_erros());brsh_linha("");
}
REGISTRAR_DRIVER(rtl8139,"rtl8139",rtl_iniciar,0,diagnostico);
