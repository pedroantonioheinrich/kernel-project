#include "rtl8139.h"
#include "pci.h"
#include "rtl8139_fila.h"
#include "ram_mapa.h"
// Driver educacional: PCI por pontes configuradas, E/S por portas, DMA na zona identitária supervisor abaixo de 32 MiB.
// Não usa interrupções da placa; o laço principal consulta poucos quadros por vez.
#define ANEL RTL_ANEL_BYTES
_Static_assert(RTL_QUADRO_MAX==RTL_FILA_QUADRO_MAX,"limite RX/TX");
// Margem física para cabeçalhos/CRC e final de quadro na fronteira DMA.
static volatile uint8_t recepcao[ANEL+16u+RTL_QUADRO_MAX+4u] __attribute__((aligned(256)));
static uint8_t transmissao[4][1536] __attribute__((aligned(256)));
static uint16_t base,deslocamento;
static unsigned descritor;
static uint8_t mac[6];
static bool ativo;
static pci_dispositivo controladora;
static uint32_t enviados,recebidos,erros,voltas_rx;
static uint32_t tx_ok,tx_falhas,tx_interrompidos;
static unsigned tx_pendentes;
static void tx_colher(const uint32_t estado[4]){
    rtl_tx_resultado r=rtl_tx_recolher(estado,tx_pendentes);
    tx_pendentes=r.pendentes;
    tx_ok+=r.ok;tx_falhas+=r.falhas;erros+=r.falhas;
}
static inline void out16(uint16_t p,uint16_t v){__asm__ volatile("outw %0,%1"::"a"(v),"Nd"(p):"memory");}
static inline void out32(uint16_t p,uint32_t v){__asm__ volatile("outl %0,%1"::"a"(v),"Nd"(p):"memory");}
static inline uint16_t in16(uint16_t p){uint16_t v;__asm__ volatile("inw %1,%0":"=a"(v):"Nd"(p):"memory");return v;}
static inline uint32_t in32(uint16_t p){uint32_t v;__asm__ volatile("inl %1,%0":"=a"(v):"Nd"(p):"memory");return v;}
static void tx_consultar(void){
    if(!ativo||!tx_pendentes)return;
    uint32_t estado[4]={0};
    for(unsigned i=0;i<4;i++)if(tx_pendentes&(1u<<i))estado[i]=in32(base+0x10+4*i);
    tx_colher(estado);
}
static bool falha_configurar(const char *motivo){
    // Parar RX/TX e IRQ antes de tentar retirar novamente bus mastering.
    porta_escrever(base+0x37,0);out16(base+0x3c,0);
    if(!pci_desativar(&controladora,4))erros++;
    erros++;
    serial_texto("RTL8139: ");serial_linha(motivo);
    return false;
}
static bool configurar(void){
    /* Reset interrompe slots sem retorno OWN conhecido. Não afirmar TOK
       nem reenviar quadros; protocolos superiores decidem retry. */
    tx_consultar();
    tx_interrompidos+=rtl_tx_quantidade(tx_pendentes);
    tx_pendentes=0;
    out16(base+0x3c,0);
    porta_escrever(base+0x37,0);
    // Nunca limpar ou programar buffers enquanto bus mastering estiver ativo.
    if(!pci_desativar(&controladora,4))return falha_configurar("bus mastering não pôde ser desativado");
    porta_escrever(base+0x52,0);
    porta_escrever(base+0x37,0x10);
    unsigned limite=100000;
    while((porta_ler(base+0x37)&0x10)&&--limite){}
    if(!limite)return falha_configurar("reset não concluído");
    out16(base+0x3c,0); // IMR: polling, nenhuma IRQ do dispositivo.
    out16(base+0x3e,0xffff);
    for(unsigned i=0;i<6;i++)mac[i]=porta_ler(base+i);
    if(!rtl_mac_valido(mac))return falha_configurar("MAC local inválido");
    // Reset confirmado, bus mastering desligado: preparar e conferir buffers.
    for(unsigned i=0;i<sizeof recepcao;i++)recepcao[i]=0;
    memset(transmissao,0,sizeof transmissao);
    deslocamento=0;descritor=0;
    uint32_t esperado[5],lido[5];
    esperado[0]=(uint32_t)(uintptr_t)recepcao;
    out32(base+0x30,esperado[0]);
    for(unsigned i=0;i<4;i++){
        esperado[i+1]=(uint32_t)(uintptr_t)transmissao[i];
        out32(base+0x20+4*i,esperado[i+1]);
    }
    lido[0]=in32(base+0x30);
    for(unsigned i=0;i<4;i++)lido[i+1]=in32(base+0x20+4*i);
    if(!rtl_dma_confere(esperado,lido))return falha_configurar("readback DMA divergente");
    out16(base+0x38,0xfff0);
    out32(base+0x44,(7u<<13)|(7u<<8)|0x0au); // 8 KiB, wrap normal; unicast próprio e broadcast.
    out32(base+0x40,(3u<<24)|(6u<<8)); // IFG padrão e DMA.
    __asm__ volatile("":::"memory");
    // Habilitar DMA somente após confirmação dos endereços. Ativar RX/TX por último.
    if(!pci_ativar(&controladora,5))return falha_configurar("habilitação PCI DMA não confirmada");
    porta_escrever(base+0x37,0x0c);
    if((porta_ler(base+0x37)&0x0c)!=0x0c)return falha_configurar("RX/TX não habilitados");
    serial_linha("RTL8139: DMA após reset e endereços confirmados.");
    return true;
}

bool rtl_iniciar(void){
    ativo=false;
    pci_dispositivo dev;if(!pci_buscar(0x10ec,0x8139,&dev))return false;
    uint32_t bar=pci_ler32(&dev,0x10);
    if(!(bar&1)||!(bar&0xfffcu)||(bar&~0xffffu)||(bar&0xfffcu)>0xff00u)return false;
    base=(uint16_t)(bar&0xfffcu);
    uintptr_t rx=(uintptr_t)recepcao,tx=(uintptr_t)transmissao;
    if((rx&255u)||(tx&255u)||rx>=RAM_PISO||tx>=RAM_PISO||
       sizeof recepcao>RAM_PISO-rx||sizeof transmissao>RAM_PISO-tx)return false;
    controladora=dev;
    if(!pci_desativar(&dev,4)||!pci_ativar(&dev,1)){
        if(!pci_desativar(&controladora,4))erros++;
        return false;
    }
    ativo=configurar();return ativo;
}
bool rtl_ativo(void){return ativo;}
const uint8_t *rtl_mac(void){return mac;}
uint32_t rtl_tx(void){tx_consultar();return enviados;}
uint32_t rtl_tx_ok(void){return tx_ok;}
uint32_t rtl_tx_falhas(void){return tx_falhas;}
uint32_t rtl_tx_interrompidos(void){return tx_interrompidos;}
unsigned rtl_tx_pendentes(void){return rtl_tx_quantidade(tx_pendentes);}
uint32_t rtl_rx(void){return recebidos;}
uint32_t rtl_erros(void){return erros;}
uint32_t rtl_rx_voltas(void){return voltas_rx;}
bool rtl_enviar(const uint8_t *q,unsigned n){
    if(!ativo||!q||n<14||n>RTL_QUADRO_MAX)return false;
    uint32_t estado[4];for(unsigned i=0;i<4;i++)estado[i]=in32(base+0x10+4*i);
    tx_colher(estado);
    int livre=rtl_slot_tx(estado,descritor);
    if(livre<0){erros++;return false;}
    unsigned slot=(unsigned)livre;
    memcpy(transmissao[slot],q,n);
    unsigned total=n<60?60:n;
    if(total>n)memset(transmissao[slot]+n,0,total-n);
    // O compilador não pode mover cópias para depois do disparo DMA.
    __asm__ volatile("":::"memory");
    tx_pendentes|=1u<<slot;
    out32(base+0x10+4*slot,total);descritor=(slot+1)&3u;enviados++;return true;
}
static uint16_t anel16(unsigned off){
    return (uint16_t)(recepcao[off&(ANEL-1)]|((uint16_t)recepcao[(off+1)&(ANEL-1)]<<8));
}
unsigned rtl_receber(uint8_t *q,unsigned cap){
    if(!ativo||!q||cap<RTL_QUADRO_MAX)return 0;
    tx_consultar();
    uint16_t irq=in16(base+0x3e);
    if(irq&0x50){erros++;ativo=configurar();return 0;} // overflow RX/FIFO: recuperar.
    if(porta_ler(base+0x37)&1)return 0;
    unsigned off=deslocamento;
    uint16_t status=anel16(off),n=anel16(off+2);
    rtl_rx_plano p;
    int r=rtl_rx_planejar(off,status,n,&p);
    if(r==RTL_RX_AGUARDAR)return 0;
    if(r==RTL_RX_REINICIAR){erros++;ativo=configurar();return 0;}
    bool entregue=r==RTL_RX_OK&&rtl_rx_copiar(recepcao,q,cap,&p);
    if(p.volta)voltas_rx++;
    deslocamento=(uint16_t)p.proximo;
    out16(base+0x38,(uint16_t)(deslocamento-16));
    out16(base+0x3e,0x0003);
    if(!entregue){erros++;return 0;}
    recebidos++;return p.tamanho;
}
