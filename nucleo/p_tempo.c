#include "p_interno.h"
#include "arquitetura.h"
#include "rtc.h"
uint32_t p_tempo_pulsos(void){return relogio_pulsos();}

bool p_data_hora(char saida[20]){data_rtc d;if(!rtc_agora(&d))return false;rtc_formatar(&d,saida);return true;}
