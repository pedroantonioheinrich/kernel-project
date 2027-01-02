#include "ps2_estado.h"
#include "ps2_layout.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    ps2_mouse m={.tamanho=4};ps2_movimento o={99,99,99,true};
    assert(!ps2_mouse_byte(&m,0x01,1,&o)&&o.dx==99);
    assert(!ps2_mouse_byte(&m,0x09,UINT32_MAX-5,&o));
    assert(!ps2_mouse_byte(&m,0x12,UINT32_MAX-4,&o));
    assert(!ps2_mouse_byte(&m,0x01,30,&o)&&m.usados==0);
    uint32_t r=0x13579ace;
    for(unsigned i=0;i<100000;i++){
        r=r*1664525u+1013904223u;uint8_t s=(uint8_t)(r>>16)|8u;
        r=r*1664525u+1013904223u;uint8_t x=(uint8_t)(r>>24),y=(uint8_t)(r>>16),z=(uint8_t)(r>>8);
        m.tamanho=(i&1)?3:4;
        assert(!ps2_mouse_byte(&m,s,r,&o));assert(!ps2_mouse_byte(&m,x,r+1,&o));
        bool fim=ps2_mouse_byte(&m,y,r+2,&o);
        assert(fim==(m.tamanho==3));
        if(!fim)assert(ps2_mouse_byte(&m,z,r+3,&o));
        int dz=z&15;if(dz&8)dz-=16; if(m.tamanho==3)dz=0;
        assert(o.dx==((s&0x40)?0:(int)x-((s&0x10)?256:0)));
        assert(o.dy==((s&0x80)?0:-((int)y-((s&0x20)?256:0))));
        assert(o.roda==dz&&o.esquerdo==(bool)(s&1));
    }
    m.tamanho=3;assert(!ps2_mouse_byte(&m,8,0,&o));ps2_mouse_reset(&m);
    assert(!ps2_mouse_byte(&m,7,1,&o)&&!m.usados);
    ps2_prefixo p={0};const uint8_t pausa[]={0xe1,0x1d,0x45,0xe1,0x9d,0xc5};
    for(unsigned i=0;i<6;i++)assert(!ps2_prefixo_byte(&p,pausa[i],i));
    assert(ps2_prefixo_byte(&p,0x1e,6)==1);
    assert(!ps2_prefixo_byte(&p,0xe0,7)&&ps2_prefixo_byte(&p,0x4d,8)==2);
    assert(!ps2_prefixo_byte(&p,0xe1,9)&&ps2_prefixo_byte(&p,0x1e,10)==1);
    assert(!ps2_prefixo_byte(&p,0xe0,UINT32_MAX-3)&&ps2_prefixo_byte(&p,0x1e,30)==1);
    assert(!ps2_prefixo_byte(&p,0xe0,31));ps2_prefixo_reset(&p);assert(ps2_prefixo_byte(&p,0x1e,32)==1);
    ps2_caps c={0};ps2_caps_byte(&c,false);assert(c.ativo);
    for(unsigned i=0;i<100;i++){ps2_caps_byte(&c,false);assert(c.ativo);}
    ps2_caps_byte(&c,true);ps2_caps_byte(&c,false);assert(!c.ativo);ps2_caps_byte(&c,true);
    assert(ps2_altgr_abnt(16,false)=='/'&&ps2_altgr_abnt(17,true)=='?'&&ps2_altgr_abnt(3,false)==178&&ps2_altgr_abnt(6,true)==0);
    assert(ps2_altgr_abnt(7,true)==168&&ps2_altgr_abnt(40,true)=='^'&&ps2_altgr_abnt(115,true)==191);
    assert(ps2_numpad(71,false)=='7'&&ps2_numpad(82,true)=='0'&&ps2_numpad(83,true)==','&&ps2_numpad(83,false)=='.');
    assert(!ps2_numpad(74,true)&&!ps2_altgr_abnt(0,false));
    puts("OK PS/2: 100 mil pacotes 3/4 bytes, sinal/overflow/roda, timeout wrap, Pause, prefixos e CapsLock, AltGr/numérico.");
}
