#ifndef FURYA_RTC_H
#define FURYA_RTC_H
#include "comum.h"
typedef struct {unsigned ano,mes,dia,hora,minuto,segundo;} data_rtc;
/* CMOS: amostra estável, conversão BCD/binário e 12 h/24 h. */
bool rtc_decodificar(const uint8_t amostra[8],data_rtc *data);
bool rtc_agora(data_rtc *data);
void rtc_formatar(const data_rtc *data,char s[20]);
#endif
