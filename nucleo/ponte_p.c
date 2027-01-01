#include "brsh.h"
#include <stdarg.h>
// Adaptador mínimo de E/S para o programa pré-compilado em LinguagemP.
// Não é uma implementação completa da biblioteca padrão nem uma ABI de usuário.
int printf(const char *f,...){
    va_list a;va_start(a,f);int total=0;
    while(*f){
        if(*f!='%'){char b[2]={*f++,0};brsh_escrever(b);total++;continue;}f++;
        if(*f=='d'){char b[13];inteiro_texto(va_arg(a,int),b);brsh_escrever(b);total+=(int)comprimento(b);}
        else if(*f=='s'){const char *s=va_arg(a,const char*);if(!s)s="(nulo)";brsh_escrever(s);total+=(int)comprimento(s);}
        else if(*f=='%'){brsh_escrever("%");total++;}
        else{va_end(a);return -1;}f++;
    }va_end(a);return total;
}
