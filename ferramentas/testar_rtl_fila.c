#include "rtl8139_fila.h"
#include "rede_ipv4.h"
#include "rede_udp.h"
#include "rede_dhcp.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
/* Oráculo de complemento de um por byte, independente do parser. */
static void ip_checksum(uint8_t *h,unsigned n){
    h[10]=h[11]=0;unsigned sum=0;
    for(unsigned i=0;i<n;i++)sum+=(unsigned)h[i]<<(i%2?0:8);
    sum=(sum>>16)+(sum&65535u);sum=(sum>>16)+(sum&65535u);
    sum=(~sum)&65535u;h[10]=(uint8_t)(sum>>8);h[11]=(uint8_t)sum;
}
static void testar_ipv4(void){
    uint8_t h[64]={0};rede_ipv4_plano r;
    h[0]=0x45;h[3]=20;h[8]=64;h[9]=17;
    for(unsigned frag=0;frag<65536;frag++){
        h[6]=(uint8_t)(frag>>8);h[7]=(uint8_t)frag;ip_checksum(h,20);r=(rede_ipv4_plano){123,456};
        int ok=rede_ipv4_validar(h,20,&r);
        assert(ok==(frag==0||frag==0x4000));
        assert(r.cabecalho==(ok?20:123)&&r.total==(ok?20:456));
    }
    h[6]=h[7]=0;
    for(unsigned ver=0;ver<16;ver++)for(unsigned ihl=0;ihl<16;ihl++){
        unsigned cab=ihl*4;h[0]=(uint8_t)(ver*16+ihl);h[3]=64;
        if(cab>=20)ip_checksum(h,cab);
        for(unsigned n=0;n<=64;n++){
            r=(rede_ipv4_plano){123,456};int ok=rede_ipv4_validar(h,n,&r);
            assert(ok==(ver==4&&ihl>=5&&n==64));
            assert(r.cabecalho==(ok?cab:123)&&r.total==(ok?64:456));
        }
    }
    h[0]=0x45;h[3]=20;h[8]=0;ip_checksum(h,20);assert(!rede_ipv4_validar(h,20,&r));
    h[8]=64;ip_checksum(h,20);assert(rede_ipv4_validar(h,64,&r)&&r.total==20);
    for(unsigned i=0;i<20;i++)for(unsigned bit=0;bit<8;bit++){
        h[i]^=(uint8_t)(1u<<bit);r=(rede_ipv4_plano){123,456};
        assert(!rede_ipv4_validar(h,20,&r)&&r.cabecalho==123&&r.total==456);
        h[i]^=(uint8_t)(1u<<bit);
    }
    assert(!rede_ipv4_validar(NULL,20,&r)&&!rede_ipv4_validar(h,20,NULL));
    puts("OK IPv4 RX: 65536 flags, 16640 versão/IHL/extensão, 160 corrupções, TTL e padding; saída transacional.");
}
/* Pseudoheader byte a byte, dobra uma vez a cada adição, independente. */
static uint16_t udp_ref(const uint8_t *a,const uint8_t *b,const uint8_t *u,unsigned n){
    uint8_t pseudo[12]={a[0],a[1],a[2],a[3],b[0],b[1],b[2],b[3],0,17,(uint8_t)(n>>8),(uint8_t)n};
    unsigned s=0;
    for(unsigned i=0;i<12+n;i++){
        unsigned x=i<12?pseudo[i]:u[i-12];
        s+=x<<(i%2?0:8);s=(s&65535u)+(s>>16);
    }
    return (uint16_t)~s;
}
static void testar_udp(void){
    uint8_t a[4]={10,0,2,2},b[4]={10,0,2,15},u[1480]={0};
    rede_udp_plano r;
    u[0]=0x12;u[1]=0x34;u[2]=0xab;u[3]=0xcd;
    for(unsigned n=8;n<=1480;n++){
        u[4]=(uint8_t)(n>>8);u[5]=(uint8_t)n;u[6]=u[7]=0;
        if(n>8)u[n-1]=(uint8_t)(n*17);
        uint16_t c=udp_ref(a,b,u,n);assert(rede_udp_checksum(a,b,u,n)==c);
        assert(rede_udp_validar(a,b,u,n,&r)&&r.origem==0x1234&&r.destino==0xabcd&&r.dados==n-8);
        if(!c)c=0xffff;
        u[6]=(uint8_t)(c>>8);u[7]=(uint8_t)c;
        assert(rede_udp_validar(a,b,u,n,&r)&&!rede_udp_checksum(a,b,u,n));
        r=(rede_udp_plano){1,2,3};assert(!rede_udp_validar(a,b,u,n-1,&r)&&r.origem==1&&r.destino==2&&r.dados==3);
        u[0]^=1;assert(!rede_udp_validar(a,b,u,n,&r)&&r.dados==3);u[0]^=1;
        a[3]^=1;assert(!rede_udp_validar(a,b,u,n,&r)&&r.dados==3);a[3]^=1;
        if(n>8){u[n-1]^=1;assert(!rede_udp_validar(a,b,u,n,&r)&&r.dados==3);u[n-1]^=1;}
    }
    for(unsigned n=0;n<8;n++)assert(!rede_udp_validar(a,b,u,n,&r));
    assert(!rede_udp_validar(a,b,u,1481,&r)&&!rede_udp_validar(NULL,b,u,8,&r)&&!rede_udp_validar(a,NULL,u,8,&r)&&!rede_udp_validar(a,b,NULL,8,&r)&&!rede_udp_validar(a,b,u,8,NULL));
    /* Comprimento10 com palavra de dados escolhida para checksum calculado zero. */
    u[4]=0;u[5]=10;u[6]=u[7]=u[8]=u[9]=0;
    uint16_t c=udp_ref(a,b,u,10);u[8]=(uint8_t)(c>>8);u[9]=(uint8_t)c;
    assert(!rede_udp_checksum(a,b,u,10));u[6]=u[7]=255;
    assert(rede_udp_validar(a,b,u,10,&r)&&r.dados==2);
    puts("OK UDP RX: 1473 extensões pares/ímpares, pseudoheader, checksum ausente/zero/ffff, corrupção e plano transacional.");
}
static void testar_dhcp(void){
    const uint8_t base[]={0,53,1,5,54,4,10,0,2,2,1,4,255,255,255,0,3,4,10,0,2,2,51,4,0,0,0,60,58,4,0,0,0,30,255};
    const uint32_t gw=0x0a000202u;
    const rede_dhcp_plano sent={99,98,97,96,95,94};
    rede_dhcp_plano r=sent;uint8_t b[1233];
    for(unsigned n=0;n<sizeof base;n++){
        assert(!rede_dhcp_opcoes(base,n,gw,&r)&&!memcmp(&r,&sent,sizeof r));
    }
    assert(rede_dhcp_opcoes(base,sizeof base,gw,&r)&&r.tipo==5&&r.mascara&&r.lease&&r.t1_visto&&r.segundos==60&&r.t1==30);
    const unsigned offsets[]={1,4,10,16,22,28};
    for(unsigned k=0;k<sizeof offsets/sizeof *offsets;k++){
        unsigned i=offsets[k],tam=base[i+1];
        for(unsigned len=0;len<256;len++){
            memcpy(b,base,sizeof base);b[i+1]=(uint8_t)len;r=sent;
            if(len==tam)assert(rede_dhcp_opcoes(b,sizeof base,gw,&r));
            /* router aceita comprimento múltiplo de4, mas o pacote truncado
               ou a absorção de uma opção obrigatória não é sempre inválida. */
            else if(k!=3)assert(!rede_dhcp_opcoes(b,sizeof base,gw,&r)&&!memcmp(&r,&sent,sizeof r));
        }
        memcpy(b,base,sizeof base-1);memcpy(b+sizeof base-1,base+i,tam+2);
        b[sizeof base-1+tam+2]=255;r=sent;
        assert(!rede_dhcp_opcoes(b,sizeof base+tam+2,gw,&r)&&!memcmp(&r,&sent,sizeof r));
    }
    for(unsigned t=0;t<256;t++){
        memcpy(b,base,sizeof base);b[3]=(uint8_t)t;r=sent;
        int ok=rede_dhcp_opcoes(b,sizeof base,gw,&r);assert(ok==(t==2||t==5||t==6));
        assert(ok?r.tipo==t:!memcmp(&r,&sent,sizeof r));
    }
    memcpy(b,base,sizeof base-1);b[sizeof base-1]=52;b[sizeof base]=1;b[sizeof base+1]=3;b[sizeof base+2]=255;r=sent;
    assert(!rede_dhcp_opcoes(b,sizeof base+3,gw,&r)&&!memcmp(&r,&sent,sizeof r));
    for(unsigned n=0;n<256;n++){
        memcpy(b,base,sizeof base-1);b[sizeof base-1]=200;b[sizeof base]=(uint8_t)n;
        memset(b+sizeof base+1,0xff,n);b[sizeof base+1+n]=255;
        assert(rede_dhcp_opcoes(b,sizeof base+2+n,gw,&r)&&r.tipo==5);
        r=sent;assert(!rede_dhcp_opcoes(b,sizeof base+1+n,gw,&r)&&!memcmp(&r,&sent,sizeof r));
    }
    memset(b,0,sizeof b);memcpy(b,base,sizeof base);assert(rede_dhcp_opcoes(b,1232,gw,&r));
    r=sent;assert(!rede_dhcp_opcoes(b,1233,gw,&r)&&!memcmp(&r,&sent,sizeof r));
    assert(!rede_dhcp_opcoes(b,sizeof base,gw+1,&r)&&!memcmp(&r,&sent,sizeof r));
    assert(!rede_dhcp_opcoes(NULL,1,gw,&r)&&!rede_dhcp_opcoes(b,1,gw,NULL));
    puts("OK DHCP TLV: truncamentos, 1536 extensões, 256 tipos, duplicatas, PAD/END, desconhecidas, overload e saída transacional.");
}
int main(void){
    testar_ipv4();testar_udp();testar_dhcp();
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
