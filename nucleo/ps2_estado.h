#ifndef PS2_ESTADO_H
#define PS2_ESTADO_H
#include <stdint.h>
#include <stdbool.h>
#define PS2_INTERVALO_MAX 20u /* PIT100Hz: 200ms entre bytes de um pacote */
typedef struct {uint8_t bytes[4],usados,tamanho;uint32_t ultimo;} ps2_mouse;
typedef struct {int dx,dy,roda;bool esquerdo;} ps2_movimento;
static inline void ps2_mouse_reset(ps2_mouse *m){m->usados=0;}
static inline bool ps2_mouse_byte(ps2_mouse *m,uint8_t c,uint32_t agora,ps2_movimento *out){
    if(!m||!out||(m->tamanho!=3&&m->tamanho!=4))return false;
    if(m->usados>=m->tamanho||(m->usados&&(uint32_t)(agora-m->ultimo)>PS2_INTERVALO_MAX))m->usados=0;
    if(!m->usados&&!(c&8u))return false;
    m->bytes[m->usados++]=c;m->ultimo=agora;
    if(m->usados<m->tamanho)return false;
    m->usados=0;
    uint8_t estado=m->bytes[0];int dz=0;
    if(m->tamanho==4){dz=m->bytes[3]&15;if(dz&8)dz-=16;}
    *out=(ps2_movimento){
        (estado&0x40)?0:(int)m->bytes[1]-((estado&0x10)?256:0),
        (estado&0x80)?0:-((int)m->bytes[2]-((estado&0x20)?256:0)),
        dz,(estado&1)!=0};
    return true;
}
/* Prefixos set1 traduzidos pelo 8042. Pause E1 1D 45 E1 9D C5
 * não envia eventos de Ctrl; sequência incompleta expira e byte divergente
 * é reprocessado normalmente. */
typedef struct {uint8_t estendido,pausa;uint32_t ultimo;} ps2_prefixo;
static inline void ps2_prefixo_reset(ps2_prefixo *p){p->estendido=p->pausa=0;}
static inline int ps2_prefixo_byte(ps2_prefixo *p,uint8_t c,uint32_t agora){
    static const uint8_t pausa[]={0x1d,0x45,0xe1,0x9d,0xc5};
    if((p->estendido||p->pausa)&&(uint32_t)(agora-p->ultimo)>PS2_INTERVALO_MAX)ps2_prefixo_reset(p);
    p->ultimo=agora;
    if(p->pausa){
        if(p->pausa<=sizeof pausa&&c==pausa[p->pausa-1]){
            if(++p->pausa>sizeof pausa)p->pausa=0;
            return 0;
        }
        ps2_prefixo_reset(p);
    }
    if(c==0xe1){p->estendido=0;p->pausa=1;return 0;}
    if(c==0xe0){p->estendido=1;return 0;}
    if(p->estendido){p->estendido=0;return 2;}
    return 1;
}
typedef struct {bool ativo,pressionado;} ps2_caps;
static inline void ps2_caps_byte(ps2_caps *s,bool soltou){
    if(soltou)s->pressionado=false;
    else if(!s->pressionado){s->pressionado=true;s->ativo=!s->ativo;}
}
#endif
