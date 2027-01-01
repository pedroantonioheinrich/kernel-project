#include "programas.h"
typedef struct {const char *nome,*caminho,*fonte;} exemplo;
static const exemplo exemplos[]={
    {"funcoes","/exemplo-funcoes.lp",
     "// Recursao: fatorial de 6\n"
     "funcao inteiro fatorial(inteiro n) {\n"
     "    se (n <= 1) {\n"
     "        retorne 1;\n"
     "    }\n"
     "    retorne n * fatorial(n - 1);\n"
     "}\n\n"
     "inicio() {\n"
     "    exibir(\"Fatorial de 6: \");\n"
     "    exibir(fatorial(6));\n"
     "    retorne 0;\n"
     "}\n"},
    {"vetores","/exemplo-vetores.lp",
     "// Vetores e repeticao\n"
     "inicio() {\n"
     "    inteiro valores[5];\n"
     "    inteiro soma = 0;\n"
     "    inteiro i = 0;\n"
     "    enquanto (i < 5) {\n"
     "        valores[i] = i + 1;\n"
     "        soma = soma + valores[i];\n"
     "        i = i + 1;\n"
     "    }\n"
     "    exibir(\"Soma do vetor: \");\n"
     "    exibir(soma);\n"
     "    retorne 0;\n"
     "}\n"},
    {"textos","/exemplo-textos.lp",
     "// Texto, comparacao e condicao\n"
     "inicio() {\n"
     "    texto mensagem = \"Bem-vindo ao P!\";\n"
     "    texto copia = mensagem;\n"
     "    se (copia == mensagem && verdadeiro) {\n"
     "        exibir(copia);\n"
     "    } senao {\n"
     "        exibir(\"Texto diferente\");\n"
     "    }\n"
     "    retorne 0;\n"
     "}\n"}
};
const char *programa_exemplo(const char *nome,const char **caminho){
    for(unsigned i=0;i<sizeof exemplos/sizeof exemplos[0];i++)if(iguais_sem_caixa(nome,exemplos[i].nome)){
        *caminho=exemplos[i].caminho;return exemplos[i].fonte;
    }
    return 0;
}
