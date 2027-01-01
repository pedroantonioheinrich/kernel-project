#include <assert.h>
#include <stdio.h>
#include "ram_mapa.h"
static uint8_t estados[RAM_QUADROS],mapa[512];
static void reg(unsigned *pos,uint64_t base,uint64_t len,uint32_t tipo,uint32_t tam){
    uint32_t n=tam-4;memcpy(mapa+*pos,&n,4);memcpy(mapa+*pos+4,&base,8);memcpy(mapa+*pos+12,&len,8);memcpy(mapa+*pos+20,&tipo,4);*pos+=tam;
}
int main(void){
    unsigned pos=0,p=RAM_PISO/RAM_PAGINA;
    reg(&pos,RAM_PISO+1,6*RAM_PAGINA,1,24);
    reg(&pos,RAM_PISO+2*RAM_PAGINA+1,1,2,28);
    reg(&pos,RAM_TETO-2*RAM_PAGINA,4*RAM_PAGINA,1,24);
    reg(&pos,0x100000000ull,0x100000000ull,1,24);
    assert(ram_mapa_ler(mapa,pos,estados));
    assert(estados[p]==RAM_RESERVADO&&estados[p+1]==RAM_LIVRE&&estados[p+2]==RAM_RESERVADO);
    assert(estados[p+3]==RAM_LIVRE&&estados[p+5]==RAM_LIVRE&&estados[p+6]==RAM_RESERVADO);
    assert(estados[RAM_QUADROS-1]==RAM_LIVRE&&estados[RAM_QUADROS-2]==RAM_LIVRE);
    ram_mapa_reservar(estados,RAM_PISO+3*RAM_PAGINA+1,RAM_PAGINA);
    assert(estados[p+3]==RAM_RESERVADO&&estados[p+4]==RAM_RESERVADO);
    assert(!ram_mapa_ler(mapa,pos-1,estados)&&estados[p+1]==RAM_RESERVADO);
    assert(!ram_mapa_ler(mapa,0,estados));
    unsigned invalido=0;reg(&invalido,RAM_PISO,10*RAM_PAGINA,1,24);mapa[0]=1;
    assert(!ram_mapa_ler(mapa,invalido,estados));
    invalido=0;reg(&invalido,RAM_PISO,UINT64_MAX,1,24);assert(!ram_mapa_ler(mapa,invalido,estados));
    puts("OK mapa Multiboot: intervalos, arredondamento, regiões reservadas, limite e registros truncados.");
    return 0;
}
