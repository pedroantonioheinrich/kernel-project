#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "shell_pt.h"
static const char *var(const char *n,void *ctx){(void)ctx;return !strcmp(n,"NOME")?"Ana Silva":!strcmp(n,"?")?"7":!strcmp(n,"HOME")?"/":"";}
int main(void){
    shell_sequencia s;shell_palavras p;
    assert(shell_separar("IMPRIMIR 'a; b'; X && Y || Z",&s)&&s.total==4);
    assert(s.itens[1].condicao==SHELL_SEMPRE&&s.itens[2].condicao==SHELL_SUCESSO&&s.itens[3].condicao==SHELL_FALHA);
    assert(!shell_separar("X &&",&s)&&!shell_separar("X & Y",&s)&&!shell_separar("X 'aberto",&s));
    assert(shell_separar("X \\; Y;",&s)&&s.total==1);
    assert(shell_lexer("IMPRIMIR \"$NOME\" '$?' $?", &p,var,0)&&p.argc==4);
    assert(!strcmp(p.argv[1],"Ana Silva")&&!strcmp(p.argv[2],"$?")&&!strcmp(p.argv[3],"7"));
    assert(shell_lexer("IMPRIMIR \"\" a\\ b ${NOME} ~/notas",&p,var,0)&&p.argc==5);
    assert(!strcmp(p.argv[1],"")&&!strcmp(p.argv[2],"a b")&&!strcmp(p.argv[3],"Ana Silva")&&!strcmp(p.argv[4],"//notas"));
    assert(!shell_lexer("IMPRIMIR ${NOME",&p,var,0));
    assert(shell_separar("X | Y && Z 2>&1 | W",&s)&&s.total==4&&s.itens[1].condicao==SHELL_PIPE&&s.itens[2].condicao==SHELL_SUCESSO&&s.itens[3].condicao==SHELL_PIPE);
    assert(shell_lexer("IMPRIMIR '>' texto>arq 2>>erro 2>&1",&p,var,0)&&p.argc==8);
    assert(p.tipo[1]==SHELL_PALAVRA&&!strcmp(p.argv[1],">")&&p.tipo[3]==SHELL_RED_OUT&&p.tipo[5]==SHELL_RED_ERR_APPEND&&p.tipo[7]==SHELL_RED_MERGE);
    assert(shell_separar("IMPRIMIR x # ignorar ; Y",&s)&&s.total==1&&s.itens[0].fim==10);
    assert(shell_separar("# comentário",&s)&&!s.total);
    assert(shell_lexer("IMPRIMIR *.txt '*'.txt \\?.txt a?b",&p,var,0)&&p.argc==5);
    assert(p.meta[p.argv[1]-p.texto]&&!p.meta[p.argv[2]-p.texto]&&!p.meta[p.argv[3]-p.texto]);
    assert(shell_glob_combina(p.argv[1],p.meta+(p.argv[1]-p.texto),"notas.txt"));
    assert(!shell_glob_combina(p.argv[1],p.meta+(p.argv[1]-p.texto),"notas.lp"));
    assert(shell_glob_combina(p.argv[2],p.meta+(p.argv[2]-p.texto),"*.txt"));
    assert(!shell_glob_combina(p.argv[2],p.meta+(p.argv[2]-p.texto),"notas.txt"));
    assert(shell_glob_combina(p.argv[4],p.meta+(p.argv[4]-p.texto),"axb"));
    assert(!shell_glob_combina(p.argv[4],p.meta+(p.argv[4]-p.texto),"axxb"));
    puts("OK shell PT: sinais condicionais, aspas, escapes, expansão, argumentos vazios e erros sintáticos.");
}
