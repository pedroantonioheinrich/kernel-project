#include "ata_estado.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    for(unsigned s=0;s<256;s++)for(unsigned d=0;d<2;d++){
        ata_resultado r=ata_estado((uint8_t)s,d);
        if(s==0||s==255)assert(r==ATA_AUSENTE);
        else if(s>=128)assert(r==ATA_PENDENTE);
        else if((s%2)||(s&32))assert(r==ATA_ERRO);
        else if((s&8)&&d)assert(r==ATA_PRONTO);
        else if(!(s&8)&&!d)assert(r==ATA_PRONTO);
        else assert(r==ATA_PENDENTE);
    }
    assert(ata_estado(0x48,false)==ATA_PENDENTE);
    assert(ata_estado(0x48,true)==ATA_PRONTO);
    assert(ata_estado(0x81,false)==ATA_PENDENTE);
    assert(ata_estado(0x41,true)==ATA_ERRO);
    assert(ata_estado(0x40,false)==ATA_PRONTO);
    for(uint32_t i=0;i<100000;i++){
        uint32_t t=UINT32_MAX-i;
        assert(!ata_prazo(t+999u,t,1000));
        assert(ata_prazo(t+1000u,t,1000));
    }
    puts("OK ATA PIO: 512 combinações status/fase, DRQ limpo e 100 mil prazos com wrap.");
}
