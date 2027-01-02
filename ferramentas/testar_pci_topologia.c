#include "pci_topologia.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    for(unsigned atu=0;atu<256;atu++)for(unsigned sec=0;sec<256;sec++){
        unsigned sub=sec;
        uint32_t cfg=atu|(sec<<8)|(sub<<16);
        assert(pci_bus_secundario(cfg,atu)==(sec&&sec!=atu?(int)sec:-1));
        assert(pci_bus_secundario(cfg,(atu+1)&255)==-1);
        if(sec)assert(pci_bus_secundario(atu|(sec<<8)|((sec-1)<<16),atu)==-1);
    }
    puts("OK PCI: 65536 combinações de ponte, primário/secundário/subordinado.");
}
