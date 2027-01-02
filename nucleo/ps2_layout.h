#ifndef PS2_LAYOUT_H
#define PS2_LAYOUT_H
#include <stdint.h>
#include <stdbool.h>
/* Terceiro/quarto nível ABNT2 que cabe no conjunto Latin-1 do Furya.
 * Teclas não representáveis devolvem zero; não substituem por ASCII. */
static inline uint8_t ps2_altgr_abnt(uint8_t c,bool shift){
    switch(c){
    case 2:return shift?161:185;case 3:return shift?189:178;
    case 4:return shift?190:179;case 5:return shift?188:163;
    case 6:return shift?0:162;case 7:return shift?168:172;
    case 13:return shift?0:167;
    case 16:return '/';case 17:return '?';case 18:return 176;case 19:return 174;
    case 26:return shift?'`':180;case 27:return shift?0:170;
    case 40:return shift?'^':'~';case 41:return 172;case 43:return 186;
    case 46:return 169;case 50:return 181;case 115:return shift?191:176;
    default:return 0;
    }
}
static inline uint8_t ps2_numpad(uint8_t c,bool abnt){
    switch(c){
    case 71:return '7';case 72:return '8';case 73:return '9';
    case 75:return '4';case 76:return '5';case 77:return '6';
    case 79:return '1';case 80:return '2';case 81:return '3';
    case 82:return '0';case 83:return abnt?',':'.';default:return 0;
    }
}
#endif
