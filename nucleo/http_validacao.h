#ifndef HTTP_VALIDACAO_H
#define HTTP_VALIDACAO_H
#include "comum.h"

/* Limitar a busca de CRLF à região de protocolo, não ao corpo.
 * limite é o índice exclusivo máximo (inclusive os dois bytes CRLF). */
static inline int http_crlf(const char *d,unsigned p,unsigned n,unsigned limite){
    if(n>limite)n=limite;
    for(unsigned i=p;i+1<n;i++)if(d[i]=='\r'&&d[i+1]=='\n')return (int)i;
    return -1;
}
/* RFC 9110: HTAB, SP, VCHAR e obs-text; recusar CTL, inclusive DEL.
 * Cada campo específico ainda impõe sua própria gramática. */
static inline bool http_campo_valido(const char *d,unsigned a,unsigned b){
    for(unsigned i=a;i<b;i++){
        uint8_t c=(uint8_t)d[i];
        if((c<32&&c!='\t')||c==127)return false;
    }
    return true;
}
#endif
