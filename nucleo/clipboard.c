#include "clipboard.h"
static char dados[CLIPBOARD_MAX+1];
static unsigned quantidade;
bool clipboard_gravar(const char *texto,unsigned n){
    if(n>CLIPBOARD_MAX||(n&&!texto))return false;
    for(unsigned i=0;i<n;i++)if(!texto[i])return false;
    if(n)memcpy(dados,texto,n);
    dados[n]=0;quantidade=n;return true;
}
const char *clipboard_ler(unsigned *n){if(n)*n=quantidade;return dados;}

void clipboard_limpar(void){memset(dados,0,sizeof dados);quantidade=0;}
