#include "ram_mapa.h"
static uint32_t ler32(const uint8_t *p){uint32_t v;memcpy(&v,p,4);return v;}
static uint64_t ler64(const uint8_t *p){uint64_t v;memcpy(&v,p,8);return v;}
static void marcar(uint8_t *estados,uint64_t inicio,uint64_t tamanho,bool livre){
    if(!tamanho||inicio>=RAM_TETO)return;
    uint64_t fim=tamanho>UINT64_MAX-inicio?UINT64_MAX:inicio+tamanho;
    if(fim<=RAM_PISO)return;
    if(inicio<RAM_PISO)inicio=RAM_PISO;
    if(fim>RAM_TETO)fim=RAM_TETO;
    // Um intervalo bloqueado reserva toda página que toca; um livre exige página inteira.
    uint32_t a=(uint32_t)inicio,b=(uint32_t)fim;
    if(livre){a=(a+RAM_PAGINA-1)/RAM_PAGINA;b/=RAM_PAGINA;}
    else{a/=RAM_PAGINA;b=(b+RAM_PAGINA-1)/RAM_PAGINA;}
    for(uint32_t i=a;i<b;i++)estados[i]=livre?RAM_LIVRE:RAM_RESERVADO;
}
void ram_mapa_reservar(uint8_t estados[RAM_QUADROS],uint64_t inicio,uint64_t tamanho){marcar(estados,inicio,tamanho,false);}
bool ram_mapa_ler(const void *mapa,uint32_t tamanho,uint8_t estados[RAM_QUADROS]){
    if(!estados)return false;
    memset(estados+RAM_PISO/RAM_PAGINA,RAM_RESERVADO,RAM_QUADROS-RAM_PISO/RAM_PAGINA);
    if(!mapa||tamanho<24||tamanho>65536)return false;
    const uint8_t *p=mapa;
    // Primeiro valida todos os registros variáveis antes de conceder qualquer quadro.
    uint32_t pos=0;
    while(pos<tamanho){
        if(tamanho-pos<4)return false;
        uint32_t n=ler32(p+pos);if(n<20||n>tamanho-pos-4)return false;
        if(ler64(p+pos+12)>UINT64_MAX-ler64(p+pos+4))return false;
        pos+=4+n;
    }
    for(unsigned passada=0;passada<2;passada++){
        for(pos=0;pos<tamanho;pos+=4+ler32(p+pos)){
            bool livre=ler32(p+pos+20)==1;
            if(livre==(passada==0))marcar(estados,ler64(p+pos+4),ler64(p+pos+12),livre);
        }
    }
    return true;
}
