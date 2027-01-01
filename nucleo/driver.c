#include "driver.h"
#include "brsh.h"
#include "paginacao.h"
#define MAX_DRIVERS 32u
extern const driver_descritor *const inicio_drivers[],*const fim_drivers[];
static const driver_descritor *lista[MAX_DRIVERS];
static bool ativos[MAX_DRIVERS];
static unsigned quantidade;
static bool iniciado;
volatile uint32_t *driver_mmio_mapear(uint32_t base){return paginacao_mmio(base)?(volatile uint32_t*)(uintptr_t)base:0;}
void drivers_iniciar(void){
    if(iniciado)return;
    iniciado=true;
    for(const driver_descritor *const *it=inicio_drivers;it<fim_drivers&&quantidade<MAX_DRIVERS;it++){
        const driver_descritor *d=*it;if(!d||!d->nome||!d->iniciar)continue;
        bool duplicado=false;for(unsigned i=0;i<quantidade;i++)if(iguais_sem_caixa(lista[i]->nome,d->nome))duplicado=true;
        if(duplicado)continue;
        lista[quantidade]=d;ativos[quantidade]=d->iniciar();quantidade++;
    }
}
void drivers_atualizar(void){
    for(unsigned i=0;i<quantidade;i++)if(ativos[i]&&lista[i]->atualizar)lista[i]->atualizar();
}
void drivers_listar(void){
    brsh_linha("Drivers compilados no núcleo:");
    for(unsigned i=0;i<quantidade;i++){brsh_escrever(lista[i]->nome);brsh_linha(ativos[i]?" | ativo":" | indisponível");}
}
void driver_diagnosticar(const char *nome){
    for(unsigned i=0;i<quantidade;i++)if(iguais_sem_caixa(lista[i]->nome,nome)){
        if(!ativos[i])brsh_linha("Driver indisponível neste hardware virtual.");
        else if(lista[i]->diagnostico)lista[i]->diagnostico();else brsh_linha("Driver ativo, sem diagnóstico.");
        return;
    }
    brsh_linha("Driver não encontrado. Use DRIVERS.");
}
