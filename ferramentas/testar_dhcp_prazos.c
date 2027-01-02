#include "dhcp_prazos.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    uint32_t r=0x20270102u;
    for(unsigned i=0;i<100000;i++){
        r=r*1664525u+1013904223u;uint32_t agora=r;
        r=r*1664525u+1013904223u;uint32_t segundos=1u+r%200000u;
        r=r*1664525u+1013904223u;uint32_t t1=r%200000u;
        uint32_t janela=segundos>86400u?86400u:segundos;
        dhcp_prazos p=dhcp_agendar(agora,segundos,t1);
        assert(p.expira-agora==janela*100u&&p.renova-agora==(t1&&t1<janela?t1*100u:janela*50u));
        assert(!dhcp_vencido(agora,p.expira)&&dhcp_vencido(p.expira,p.expira)&&!dhcp_vencido(p.expira-1,p.expira));
        assert(dhcp_proceder(p.renova-1,p.expira,p.renova,0,0)==DHCP_AGUARDA);
        assert(dhcp_proceder(p.renova,p.expira,p.renova,0,0)==DHCP_RENOVAR);
        assert(dhcp_proceder(p.renova,p.expira,p.renova,p.renova+1,1)==DHCP_AGUARDA);
        assert(dhcp_proceder(p.renova,p.expira,p.renova,p.renova,1)==DHCP_TIMEOUT);
        assert(dhcp_proceder(p.expira,p.expira,p.renova,p.expira+1,1)==DHCP_EXPIRAR);
        assert(dhcp_repetir(p.expira-10,p.expira)==p.expira);
        assert(dhcp_repetir(p.expira-1500,p.expira)==p.expira-500);
    }
    puts("OK DHCP: 100 mil prazos T1/lease, wrap, repetição limitada e prioridade da expiração.");
}
