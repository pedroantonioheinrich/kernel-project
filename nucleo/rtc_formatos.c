#include "rtc.h"
static bool numero(uint8_t v,bool bcd,unsigned *n){
    if(bcd){if((v>>4)>9||(v&15)>9)return false;*n=(v>>4)*10u+(v&15);}
    else *n=v;
    return true;
}
static bool bissexto(unsigned a){return a%4u==0&&(a%100u!=0||a%400u==0);}
bool rtc_decodificar(const uint8_t a[8],data_rtc *d){
    if(!a||!d)return false;
    bool bcd=!(a[7]&4),h24=(a[7]&2)!=0,pm=(a[2]&128)!=0;
    unsigned s,m,h, dia,mes,ano,seculo=0;
    if(!numero(a[0],bcd,&s)||!numero(a[1],bcd,&m)||!numero(a[2]&(h24?255u:127u),bcd,&h)||
       !numero(a[3],bcd,&dia)||!numero(a[4],bcd,&mes)||!numero(a[5],bcd,&ano))return false;
    if(!h24){if(h<1||h>12)return false;h=h%12+(pm?12u:0u);}
    if(!numero(a[6],bcd,&seculo)||seculo<19||seculo>99)seculo=20;
    if(ano>99||s>59||m>59||h>23||mes<1||mes>12||dia<1)return false;
    ano+=seculo*100;
    static const unsigned dias[]={31,28,31,30,31,30,31,31,30,31,30,31};
    if(dia>dias[mes-1]+(mes==2&&bissexto(ano)?1u:0u))return false;
    *d=(data_rtc){ano,mes,dia,h,m,s};return true;
}
static void dois(char *s,unsigned n){s[0]=(char)('0'+n/10%10);s[1]=(char)('0'+n%10);}
void rtc_formatar(const data_rtc *d,char s[20]){
    dois(s,d->ano/100);dois(s+2,d->ano%100);s[4]='-';dois(s+5,d->mes);s[7]='-';dois(s+8,d->dia);
    s[10]=' ';dois(s+11,d->hora);s[13]=':';dois(s+14,d->minuto);s[16]=':';dois(s+17,d->segundo);s[19]=0;
}
