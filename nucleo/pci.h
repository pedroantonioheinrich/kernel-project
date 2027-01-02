#ifndef PCI_H
#define PCI_H
#include "comum.h"
typedef struct {uint8_t barramento,dispositivo,funcao;uint16_t fabricante,produto;} pci_dispositivo;
uint32_t pci_ler32(const pci_dispositivo *p,unsigned reg);
bool pci_buscar(uint16_t fabricante,uint16_t produto,pci_dispositivo *destino);
bool pci_ativar(const pci_dispositivo *p,uint16_t flags);
bool pci_desativar(const pci_dispositivo *p,uint16_t flags);
void pci_listar(void);
#endif
