#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "shell_formato.h"
#define OK(m,esperado,...) do{char *args[]={__VA_ARGS__};assert(shell_formatar(m,sizeof args/sizeof *args,args,b,sizeof b)==SHELL_FMT_OK);if(strcmp(b,esperado)){fprintf(stderr,"esperado [%s], obtido [%s]\n",esperado,b);return 1;}}while(0)
int main(void){
    char b[512];
    OK("NOME: %S; IDADE: %D; NOTA: %.2F","NOME: Ana; IDADE: 27; NOTA: 9.50","Ana","27","9.5");
    OK("%-8S %+08D %U %#O %#X %%","a        -0000042 4294967295 010 0XFF %","a","-42","4294967295","8","255");
    OK("%.2F %.2F %.2F %.2F","10.00 0.01 0.00 -1.24","9.995","0.005","0.004","-1.235");
    OK("%.2E %.3G %.3G %.4G","1.00E+03 1.23E-05 123 12.35","999.5","0.000012345","123","12.345");
    OK("%.0F %.2F %#.3G","1 1.25 1.20","0.5","1,25","1.2");
    OK("%D %#.0O %.0X","-2147483648 0 ","-2147483648","0","0");
    char *ruim[]={"4294967296"};assert(shell_formatar("%U",1,ruim,b,sizeof b)==SHELL_FMT_VALOR&&!b[0]);
    assert(shell_formatar("%P",1,ruim,b,sizeof b)==SHELL_FMT_MODELO&&!b[0]);
    assert(shell_formatar("%512S",1,ruim,b,sizeof b)==SHELL_FMT_LIMITE&&!b[0]);
    assert(shell_formatar("%S %S",1,ruim,b,sizeof b)==SHELL_FMT_VALOR&&!b[0]);
    assert(shell_formatar("sem",1,ruim,b,sizeof b)==SHELL_FMT_VALOR&&!b[0]);
    puts("OK formato BRSH: inteiros, bases, sinais, largura, arredondamento decimal, notação científica, compacto e erros.");
}
