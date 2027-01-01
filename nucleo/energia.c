#include "energia.h"
#include "comum.h"
#include "pci.h"
#include "arquivos.h"
#include "disco.h"

static bool qemu_tcg(void){
    uint32_t antes,depois,a,b,c,d;
    __asm__ volatile("pushfl; popl %0":"=r"(antes));
    uint32_t teste=antes^(1u<<21);
    __asm__ volatile("pushl %0; popfl"::"r"(teste):"cc","memory");
    __asm__ volatile("pushfl; popl %0":"=r"(depois));
    __asm__ volatile("pushl %0; popfl"::"r"(antes):"cc","memory");
    if(!((antes^depois)&(1u<<21)))return false;
    __asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"0"(0),"2"(0));
    if(a<1)return false;
    __asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"0"(1),"2"(0));
    if(!(c&(1u<<31)))return false;
    __asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"0"(0x40000000u),"2"(0));
    return a>=0x40000000u&&b==0x54474354u&&c==0x43544743u&&d==0x47435447u;
}
const char *energia_desligar(void){
    /* O protocolo S5 abaixo é específico do PC PIIX4 do QEMU/TCG.
       Não escreve portas de energia em máquina física ou chipset desconhecido. */
    pci_dispositivo pm;
    if(!qemu_tcg()||!pci_buscar(0x8086,0x7113,&pm)){
        serial_linha("ENERGIA: plataforma não suportada");
        return "Desligamento indisponível fora do QEMU/TCG.";
    }
    uint32_t config=pci_ler32(&pm,0x40),controle=pci_ler32(&pm,0x80);
    if(config==0xffffffffu||controle==0xffffffffu||!(config&1u)||
       (config&0xffff0000u)||!(controle&1u)){
        serial_linha("ENERGIA: ACPI indisponível");
        return "ACPI indisponível. Use Ctrl+Alt+F no QEMU.";
    }
    uint16_t pm1=(uint16_t)((config&0xffc0u)+4u);
    if(pm1<0x404u||pm1>0xffc4u)return "Porta ACPI inválida.";
    if(arquivos_persistentes()){
        if(!disco_sincronizar()){
            serial_linha("ENERGIA: sincronização do disco falhou");
            return "Não foi possível sincronizar o disco. Tente novamente.";
        }
        serial_linha("ENERGIA: disco virtual sincronizado");
    }
    serial_linha("ENERGIA: solicitando desligamento seguro do QEMU");
    /* PM1_CNT do PIIX4 QEMU: SLP_TYP=0 (S5), SLP_EN=1. */
    uint16_t acpi;
    __asm__ volatile("inw %1,%0":"=a"(acpi):"Nd"(pm1):"memory");
    acpi=(uint16_t)((acpi&~0x3c00u)|0x2000u);
    __asm__ volatile("outw %0,%1"::"a"(acpi),"Nd"(pm1):"memory");
    serial_linha("ENERGIA: pedido enviado; se a VM continuar, use Ctrl+Alt+F");
    return "Pedido enviado. Se necessário, use Ctrl+Alt+F.";
}
