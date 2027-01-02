#include "rtl8139_fila.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    uint32_t s[4];
    for(unsigned mascara=0;mascara<16;mascara++)for(unsigned ini=0;ini<4;ini++){
        for(unsigned i=0;i<4;i++)s[i]=(mascara&(1u<<i)?(1u<<13):0)|0x8000u|i;
        int r=rtl_slot_tx(s,ini),esperado=-1;
        for(unsigned j=0;j<4;j++){unsigned i=(ini+j)%4;if(mascara&(1u<<i)){esperado=(int)i;break;}}
        assert(r==esperado);
    }
    assert(rtl_slot_tx(s,4)==-1&&rtl_slot_tx(NULL,0)==-1);
    puts("OK RTL8139: 64 combinações fila TX, OWN, wrap e indisponibilidade.");
}
