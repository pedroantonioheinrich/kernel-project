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
    /* Todos os 4^4 snapshots OWN/TOK e 16 máscaras de pendência. */
    for(unsigned mascara=0;mascara<16;mascara++)for(unsigned caso=0;caso<256;caso++){
        unsigned pend=mascara,ok=0,falhas=0;
        for(unsigned i=0;i<4;i++){
            unsigned v=(caso>>(2*i))&3;
            s[i]=(v&1?1u<<13:0)|(v&2?1u<<15:0)|i;
            if((mascara&(1u<<i))&&(v&1)){pend&=~(1u<<i);if(v&2)ok++;else falhas++;}
        }
        rtl_tx_resultado r=rtl_tx_recolher(s,mascara);
        assert(r.pendentes==pend&&r.ok==ok&&r.falhas==falhas);
        assert(rtl_tx_quantidade(r.pendentes)+r.ok+r.falhas==rtl_tx_quantidade(mascara));
        rtl_tx_resultado repetir=rtl_tx_recolher(s,r.pendentes);
        assert(repetir.pendentes==pend&&!repetir.ok&&!repetir.falhas);
    }
    assert(rtl_tx_recolher(NULL,15).pendentes==15&&rtl_tx_quantidade(0xff)==4);
    puts("OK RTL8139: 4096 combinações de pendência/OWN/TOK, recolhimento único e conservação de slots.");
    uint8_t mac[6]={0};
    assert(!rtl_mac_valido(NULL)&&!rtl_mac_valido(mac));
    for(unsigned i=0;i<256;i++){mac[0]=(uint8_t)i;mac[5]=1;assert(rtl_mac_valido(mac)==!(i&1));}
    memset(mac,0xff,sizeof mac);assert(!rtl_mac_valido(mac));
    uint8_t frame[14]={0};const uint8_t local[6]={0x52,0x54,0,0x12,0x34,0x56};
    memcpy(frame,local,6);frame[6]=0x52;frame[11]=1;
    assert(rtl_ethernet_local(frame,14,local));
    for(unsigned n=0;n<14;n++)assert(!rtl_ethernet_local(frame,n,local));
    assert(!rtl_ethernet_local(frame,1515,local)&&!rtl_ethernet_local(NULL,14,local)&&!rtl_ethernet_local(frame,14,NULL));
    for(unsigned tipo=0;tipo<3;tipo++){
        if(tipo==0)memcpy(frame,local,6);
        if(tipo==1)memset(frame,0xff,6);
        if(tipo==2){memcpy(frame,local,6);frame[5]^=1;}
        for(unsigned i=0;i<256;i++){
            frame[6]=(uint8_t)i;
            assert(rtl_ethernet_local(frame,14,local)==(tipo!=2&&!(i&1)));
        }
        memset(frame+6,0,6);assert(!rtl_ethernet_local(frame,14,local));
        frame[11]=1;
    }
    puts("OK Ethernet RX: 768 combinações de origem/destino, truncamento e MAC zero/grupo recusados.");
    uint32_t esperado[5]={0x110000,0x120000,0x120600,0x120c00,0x121200},lido[5];
    memcpy(lido,esperado,sizeof lido);assert(rtl_dma_confere(esperado,lido));
    for(unsigned i=0;i<5;i++){lido[i]^=0x100;assert(!rtl_dma_confere(esperado,lido));lido[i]^=0x100;}
    esperado[2]=lido[2]=0;assert(!rtl_dma_confere(esperado,lido));
    esperado[2]=lido[2]=0x120001;assert(!rtl_dma_confere(esperado,lido));
    assert(!rtl_dma_confere(NULL,lido));
    puts("OK RTL8139: MAC local e readback dos cinco endereços DMA, zero/desalinhado/divergente recusados.");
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
