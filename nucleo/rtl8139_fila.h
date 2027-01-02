#ifndef RTL8139_FILA_H
#define RTL8139_FILA_H
#include <stdint.h>
/* Seleção circular limitada: OWN bit13 significa disponível ao driver.
 * TSD é snapshot; a rotina de envio é serializada no núcleo monoprocessado. */
static inline int rtl_slot_tx(const uint32_t estado[4],unsigned inicio){
    if(!estado||inicio>=4)return -1;
    for(unsigned i=0;i<4;i++){unsigned j=(inicio+i)&3u;if(estado[j]&(1u<<13))return (int)j;}
    return -1;
}
#endif
