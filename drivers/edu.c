#include "driver.h"
#include "arquitetura.h"
#include "brsh.h"
// QEMU EDU (1234:11e8): BAR0 MMIO; fatoriais, sem DMA ou IRQ externa.
static volatile uint32_t *regs;
static bool calculando;
static uint32_t prazo;
static bool iniciar(void){
    pci_dispositivo dev;if(!pci_buscar(0x1234,0x11e8,&dev))return false;
    uint32_t bar=pci_ler32(&dev,0x10);
    if((bar&7u)||!(bar&~15u))return false;
    regs=driver_mmio_mapear(bar&~15u);if(!regs||!pci_ativar(&dev,2))return false;
    if((driver_mmio_ler(regs,0)&0xffffu)!=0x00edu)return false;
    driver_mmio_escrever(regs,4,0x42524544u);
    if(driver_mmio_ler(regs,4)!=~0x42524544u)return false;
    serial_linha("EDU: PCI/MMIO e inversão verificados.");
    return true;
}
static void diagnostico(void){
    if(calculando){brsh_linha("EDU: aguarde o dispositivo.");return;}
    driver_mmio_escrever(regs,0x20,0); // não habilitar interrupções.
    driver_mmio_escrever(regs,8,5);calculando=true;prazo=relogio_pulsos()+200;
    brsh_linha("EDU: calculando fatorial de 5 no hardware emulado...");
}
static void atualizar(void){
    if(!calculando)return;
    if(!(driver_mmio_ler(regs,0x20)&1u)){
        calculando=false;brsh_escrever("EDU: fatorial de 5 = ");brsh_numero(driver_mmio_ler(regs,8));brsh_linha("");return;
    }
    if((int32_t)(relogio_pulsos()-prazo)>=0){calculando=false;brsh_linha("EDU: tempo limite.");}
}
REGISTRAR_DRIVER(edu,"edu",iniciar,atualizar,diagnostico);
