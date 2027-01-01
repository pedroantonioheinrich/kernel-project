#include "rtc.h"
#include "arquitetura.h"
static uint8_t cmos(uint8_t r){porta_escrever(0x70,r);return porta_ler(0x71);}
/* Não escreve no relógio; apenas seleciona registros CMOS. */
static bool amostrar(uint8_t a[8]){
    static const uint8_t regs[]={0,2,4,7,8,9,0x32,0x0b};
    if(cmos(0x0a)&0x80)return false;
    for(unsigned i=0;i<8;i++)a[i]=cmos(regs[i]);
    return !(cmos(0x0a)&0x80)&&cmos(0)==a[0];
}
static bool ler(data_rtc *data){
    uint32_t f=suspender_interrupcoes();bool ok=false;
    for(unsigned t=0;t<128;t++){
        uint8_t a[8],b[8];if(!amostrar(a)||!amostrar(b))continue;
        bool igual=true;for(unsigned i=0;i<8;i++)if(a[i]!=b[i]){igual=false;break;}
        if(igual){ok=rtc_decodificar(a,data);break;}
    }
    restaurar_interrupcoes(f);return ok;
}
bool rtc_agora(data_rtc *data){
    static uint32_t segundo=UINT32_MAX;static bool valido;static data_rtc cache;
    if(!data)return false;
    uint32_t atual=relogio_segundos();
    if(atual!=segundo){segundo=atual;valido=ler(&cache);}
    if(valido)*data=cache;
    return valido;
}
