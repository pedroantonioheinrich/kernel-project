#ifndef PCI_TOPOLOGIA_H
#define PCI_TOPOLOGIA_H
#include <stdint.h>
/* Registrador 0x18 de ponte PCI tipo1: primário, secundário, subordinado.
 * Só explora bus já configurado pelo firmware e diferente do atual. */
static inline int pci_bus_secundario(uint32_t reg,unsigned atual){
    unsigned prim=reg&255u,sec=(reg>>8)&255u,sub=(reg>>16)&255u;
    if(atual>255u||prim!=atual||!sec||sec==atual||sec>sub)return -1;
    return (int)sec;
}
#endif
