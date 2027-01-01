#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "rtc.h"
int main(void){
    data_rtc d;char s[20];
    uint8_t a[]={0x56,0x34,0x12,1,1,0x27,0x20,2};
    assert(rtc_decodificar(a,&d));rtc_formatar(&d,s);assert(!strcmp(s,"2027-01-01 12:34:56"));
    a[7]=0;a[2]=0x92;assert(rtc_decodificar(a,&d)&&d.hora==12);
    a[2]=0x12;assert(rtc_decodificar(a,&d)&&d.hora==0);
    a[2]=0x81;assert(rtc_decodificar(a,&d)&&d.hora==13);
    uint8_t b[]={59,59,23,29,2,24,20,6};
    assert(rtc_decodificar(b,&d)&&d.ano==2024&&d.dia==29);
    b[5]=23;assert(!rtc_decodificar(b,&d));
    b[3]=28;b[6]=0;assert(rtc_decodificar(b,&d)&&d.ano==2023);
    b[0]=60;assert(!rtc_decodificar(b,&d));
    a[0]=0x6a;assert(!rtc_decodificar(a,&d));
    puts("OK RTC: BCD/binário, 12/24 h, século, bissexto, formato e rejeição.");
}
