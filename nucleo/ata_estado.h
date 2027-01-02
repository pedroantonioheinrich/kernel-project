#ifndef ATA_ESTADO_H
#define ATA_ESTADO_H
#include <stdint.h>
#include <stdbool.h>
typedef enum {ATA_PENDENTE,ATA_PRONTO,ATA_ERRO,ATA_AUSENTE} ata_resultado;
/* BSY invalida os outros bits. DRQ precisa estar limpo antes de novo comando. */
static inline ata_resultado ata_estado(uint8_t status,bool dados){
    if(!status||status==0xff)return ATA_AUSENTE;
    if(status&0x80)return ATA_PENDENTE;
    if(status&0x21)return ATA_ERRO;
    return ((status&8)!=0)==dados?ATA_PRONTO:ATA_PENDENTE;
}
static inline bool ata_prazo(uint32_t agora,uint32_t inicio,uint32_t duracao){
    return agora-inicio>=duracao;
}
#endif
