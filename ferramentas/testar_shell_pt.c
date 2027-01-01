#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "shell_pt.h"
static const char *var(const char *n,void *ctx){(void)ctx;return !strcmp(n,"NOME")?"Ana Silva":!strcmp(n,"?")?"7":!strcmp(n,"HOME")?"/":"";}
int main(void){
    shell_sequencia s;shell_palavras p;
    assert(shell_separar("IMPRIMIR 'a; b'; X && Y || Z",&s)&&s.total==4);
    assert(s.itens[1].condicao==SHELL_SEMPRE&&s.itens[2].condicao==SHELL_SUCESSO&&s.itens[3].condicao==SHELL_FALHA);
    assert(!shell_separar("X &&",&s)&&!shell_separar("X | Y",&s)&&!shell_separar("X 'aberto",&s));
    assert(shell_separar("X \\; Y;",&s)&&s.total==1);
    assert(shell_lexer("IMPRIMIR \"$NOME\" '$?' $?", &p,var,0)&&p.argc==4);
    assert(!strcmp(p.argv[1],"Ana Silva")&&!strcmp(p.argv[2],"$?")&&!strcmp(p.argv[3],"7"));
    assert(shell_lexer("IMPRIMIR \"\" a\\ b ${NOME} ~/notas",&p,var,0)&&p.argc==5);
    assert(!strcmp(p.argv[1],"")&&!strcmp(p.argv[2],"a b")&&!strcmp(p.argv[3],"Ana Silva")&&!strcmp(p.argv[4],"//notas"));
    assert(!shell_lexer("IMPRIMIR ${NOME",&p,var,0));
    puts("OK shell PT: sinais condicionais, aspas, escapes, expansão, argumentos vazios e erros sintáticos.");
}
