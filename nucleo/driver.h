#ifndef DRIVER_H
#define DRIVER_H
#include "comum.h"
#include "pci.h"
// Interface interna do núcleo, não é ABI para aplicativos anel 3.
typedef struct {
    const char *nome;
    bool (*iniciar)(void);
    void (*atualizar)(void);
    void (*diagnostico)(void);
} driver_descritor;
#define REGISTRAR_DRIVER(id,rotulo,init,poll,diag) \
    static const driver_descritor driver_##id={rotulo,init,poll,diag}; \
    static const driver_descritor *const registro_##id __attribute__((used,section(".registro_drivers"),aligned(4)))=&driver_##id
void drivers_iniciar(void);
void drivers_atualizar(void);
void drivers_listar(void);
void driver_diagnosticar(const char *nome);
// Mapear uma página MMIO supervisor durante a inicialização; 32 bits alinhados.
volatile uint32_t *driver_mmio_mapear(uint32_t base);
static inline uint32_t driver_mmio_ler(volatile uint32_t *base,unsigned off){return base[off/4];}
static inline void driver_mmio_escrever(volatile uint32_t *base,unsigned off,uint32_t v){base[off/4]=v;}
#endif
