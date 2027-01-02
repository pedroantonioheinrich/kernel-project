#ifndef RTL8139_FILA_H
#define RTL8139_FILA_H
#include <stdint.h>
/* Seleção circular limitada: OWN bit13 significa disponível ao driver.
 * TSD é snapshot; a rotina de envio é serializada no núcleo monoprocessado. */
static inline int rtl_slot_tx(const uint32_t estado[4],unsigned inicio){
    if(!estado||inicio>=4)return -1;
    for(unsigned i=0;i<4;i++){unsigned j=(inicio+i)&3u;if(estado[j]&(1u<<13))return (int)j;}
    return -1;
}
/* TSD devolve OWN ao host após transmissão. TOK indica sucesso local
 * de hardware, não entrega ao peer. Só slots previamente submetidos
 * são recolhidos; estados antigos/livres não geram contagem duplicada. */
typedef struct {unsigned pendentes,ok,falhas;} rtl_tx_resultado;
static inline rtl_tx_resultado rtl_tx_recolher(const uint32_t estado[4],unsigned pendentes){
    rtl_tx_resultado r={pendentes&15u,0,0};
    if(!estado)return r;
    for(unsigned i=0;i<4;i++)if((r.pendentes&(1u<<i))&&(estado[i]&(1u<<13))){
        r.pendentes&=~(1u<<i);
        if(estado[i]&(1u<<15))r.ok++;else r.falhas++;
    }
    return r;
}
static inline unsigned rtl_tx_quantidade(unsigned mascara){
    unsigned n=0;
    for(unsigned i=0;i<4;i++)if(mascara&(1u<<i))n++;
    return n;
}
/* MAC de NIC unicast: zero, broadcast e multicast não são válidos
 * para endereço local. Readback DMA deve corresponder aos cinco buffers. */
static inline int rtl_mac_valido(const uint8_t mac[6]){
    if(!mac||(mac[0]&1u))return 0;
    unsigned algum=0;
    for(unsigned i=0;i<6;i++)algum|=mac[i];
    return algum!=0;
}
/* Perfil Ethernet local IPv4/ARP: nenhuma entrega promíscua ou multicast.
 * Rejeita origem zero/grupo antes de o quadro chegar ao protocolo. */
static inline int rtl_ethernet_local(const uint8_t *quadro,unsigned n,const uint8_t mac[6]){
    if(!quadro||n<14u||n>1514u||!rtl_mac_valido(mac)||!rtl_mac_valido(quadro+6))return 0;
    unsigned dif=0,bc=0;
    for(unsigned i=0;i<6;i++){dif|=quadro[i]^mac[i];bc|=quadro[i]^255u;}
    return dif==0||bc==0;
}
static inline int rtl_dma_confere(const uint32_t esperado[5],const uint32_t lido[5]){
    if(!esperado||!lido)return 0;
    for(unsigned i=0;i<5;i++)if(esperado[i]!=lido[i]||!esperado[i]||(esperado[i]&255u))return 0;
    return 1;
}
/* RX: anel padrão 8KiB. O comprimento informado inclui CRC de 4 bytes. */
#define RTL_ANEL_BYTES 8192u
#define RTL_FILA_QUADRO_MAX 1514u
typedef struct {unsigned inicio,tamanho,proximo;int volta;} rtl_rx_plano;
enum {RTL_RX_AGUARDAR=0,RTL_RX_OK=1,RTL_RX_DESCARTAR=2,RTL_RX_REINICIAR=-1};
static inline int rtl_rx_planejar(unsigned off,uint16_t status,uint16_t n,rtl_rx_plano *p){
    if(!p||off>=RTL_ANEL_BYTES||(off&3u))return RTL_RX_REINICIAR;
    if(n==0xfff0)return RTL_RX_AGUARDAR;
    if(n<18u||n>RTL_FILA_QUADRO_MAX+4u)return RTL_RX_REINICIAR;
    unsigned fim=(off+4u+n+3u)&~3u;
    *p=(rtl_rx_plano){(off+4u)&(RTL_ANEL_BYTES-1u),n-4u,fim&(RTL_ANEL_BYTES-1u),fim>=RTL_ANEL_BYTES};
    /* ROK deve ser exclusivo entre bits de estado RX 0..5. CRC, FAE,
       LONG, RUNT, ISE ou tamanho abaixo de 64 bytes não são entregues. */
    return (status&0x3fu)==1u&&n>=64u?RTL_RX_OK:RTL_RX_DESCARTAR;
}
static inline int rtl_rx_copiar(const volatile uint8_t *anel,uint8_t *q,unsigned cap,const rtl_rx_plano *p){
    if(!anel||!q||!p||p->inicio>=RTL_ANEL_BYTES||p->tamanho<60u||
       p->tamanho>RTL_FILA_QUADRO_MAX||p->tamanho>cap)return 0;
    for(unsigned i=0;i<p->tamanho;i++)q[i]=anel[(p->inicio+i)&(RTL_ANEL_BYTES-1u)];
    return 1;
}
#endif
