#include "rtl8139_fila.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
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
    rtl_rx_plano p;uint8_t anel[RTL_ANEL_BYTES],saida[RTL_FILA_QUADRO_MAX+2];
    for(unsigned i=0;i<sizeof anel;i++)anel[i]=(uint8_t)((i^i/256u)*17u);
    const uint16_t ns[]={18,63,64,65,511,512,1517,1518};
    for(unsigned off=0;off<RTL_ANEL_BYTES;off+=4)for(unsigned j=0;j<sizeof ns/sizeof ns[0];j++){
        unsigned n=ns[j],fim=(off+4+n+3)&~3u;
        int r=rtl_rx_planejar(off,1,n,&p);
        assert(r==(n<64?RTL_RX_DESCARTAR:RTL_RX_OK));
        assert(p.inicio==(off+4)%RTL_ANEL_BYTES&&p.tamanho==n-4&&p.proximo==fim%RTL_ANEL_BYTES&&p.volta==(fim>=RTL_ANEL_BYTES));
        if(r==RTL_RX_OK){
            memset(saida,0x55,sizeof saida);
            assert(!rtl_rx_copiar(anel,saida+1,p.tamanho-1,&p));
            for(unsigned i=0;i<sizeof saida;i++)assert(saida[i]==0x55);
            assert(rtl_rx_copiar(anel,saida+1,sizeof saida-2,&p));
            assert(saida[0]==0x55&&saida[1+p.tamanho]==0x55);
            for(unsigned i=0;i<p.tamanho;i++)assert(saida[1+i]==anel[(off+4+i)%RTL_ANEL_BYTES]);
        }
    }
    for(unsigned status=0;status<65536;status++)
        assert(rtl_rx_planejar(8188,(uint16_t)status,64,&p)==((status&63)==1?RTL_RX_OK:RTL_RX_DESCARTAR));
    p=(rtl_rx_plano){1,2,3,4};
    assert(rtl_rx_planejar(0,1,0xfff0,&p)==RTL_RX_AGUARDAR&&p.inicio==1&&p.proximo==3);
    assert(rtl_rx_planejar(1,1,64,&p)==RTL_RX_REINICIAR&&p.inicio==1);
    assert(rtl_rx_planejar(8192,1,64,&p)==RTL_RX_REINICIAR);
    assert(rtl_rx_planejar(0,1,17,&p)==RTL_RX_REINICIAR&&rtl_rx_planejar(0,1,1519,&p)==RTL_RX_REINICIAR);
    puts("OK RTL8139 RX: 16384 intervalos, 65536 status, espera/erro, wrap, CRC omitido e capacidade transacional.");
}
