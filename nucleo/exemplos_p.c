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
     "}\n"},
    {"fluxo","/exemplo-fluxo.lp",
     "# Sintaxe da LinguagemP original\n"
     "inicio() {\n"
     "    constante inteiro limite = 5;\n"
     "    cadeia msg = \"P FLUXO: \";\n"
     "    inteiro i=0; inteiro soma=0;\n"
     "    para (i de 1 ate limite) {\n"
     "        se (i == 3) { continue; }\n"
     "        soma += i;\n"
     "    }\n"
     "    para (inteiro j=0; j<4; j++) { soma += j; }\n"
     "    sempre { soma++; se(soma>=20) { pare; } }\n"
     "    /* Condicao e constante */\n"
     "    logico ok = (soma==20) E nao falso;\n"
     "    se(ok OU falso) { exibir(msg); exibir(soma); }\n"
     "    retorno 0;\n"
     "}\n"},
    {"cadeias","/exemplo-cadeias.lp",
     "# Funcoes tipadas e biblioteca de cadeia\n"
     "funcao cadeia saudacao(cadeia nome) {\n"
     "    retorno juntar(\"Ola \",nome);\n"
     "}\n"
     "funcao vazio mostrar(cadeia mensagem) {\n"
     "    exibir(mensagem);\n"
     "}\n"
     "inicio() {\n"
     "    cadeia msg=saudacao(\"Pedro\");\n"
     "    cadeia temporario;\n"
     "    para(inteiro i=0;i<200;i++){\n"
     "        temporario=\"Valor: \"+inteiro_para_cadeia(i);\n"
     "    }\n"
     "    se(iguais(msg,\"Ola Pedro\")){\n"
     "        mostrar(\"P CADEIAS: \"+msg+\" | \"+temporario);\n"
     "    }\n"
     "    retorno 0;\n"
     "}\n"},
    {"matrizes","/exemplo-matrizes.lp",
     "# Matrizes e vetores, bounds verificados pela VM\n"
     "inicio() {\n"
     "    inteiro m[2][3];\n"
     "    cadeia nomes[2][2];\n"
     "    logico ativo[2];\n"
     "    m[0][1]=19; m[1][2]=23;\n"
     "    nomes[0][0]=\"Furya\"; nomes[1][1]=\" OS\";\n"
     "    ativo[1]=7;\n"
     "    exibir(\"P MATRIZ: \"+nomes[0][0]+nomes[1][1]);\n"
     "    exibir(\" | soma=\"); exibir(m[0][1]+m[1][2]);\n"
     "    exibir(\" | ativo=\"); exibir(ativo[1]);\n"
     "    retorne 0;\n"
     "}\n"},
    {"registros","/exemplo-registros.lp",
     "registro Pessoa {\n"
     "    cadeia nome; inteiro idade; logico ativo;\n"
     "}\n"
     "inicio() {\n"
     "    Pessoa p; Pessoa outra;\n"
     "    p.nome=\"Pedro\"; p.idade=37; p.idade++; p.ativo=verdadeiro;\n"
     "    outra.nome=\"Furya\"; outra.idade=1;\n"
     "    exibir(\"P REGISTRO: \"+p.nome);\n"
     "    exibir(\" | idade=\"); exibir(p.idade);\n"
     "    exibir(\" | ativo=\"); exibir(p.ativo);\n"
     "    exibir(\" | outra=\"+outra.nome);\n"
     "    retorne 0;\n"
     "}\n"},
    {"reais","/exemplo-reais.lp",
     "# Reais da VM: quatro casas decimais, sem FPU do nucleo\n"
     "funcao real total(real preco, inteiro qtd) {\n"
     "    retorne preco*qtd;\n"
     "}\n"
     "inicio() {\n"
     "    real preco=7.25; real resultado=total(preco,6);\n"
     "    exibir(\"P REAL: total=\"); exibir(resultado);\n"
     "    exibir(\" | raiz=\"); exibir(raiz(2.25));\n"
     "    exibir(\" | arredondado=\"); exibir(arredondar(resultado));\n"
     "    retorne 0;\n"
     "}\n"},
    {"escolha","/exemplo-escolha.lp",
     "inicio() {\n"
     "    inteiro opcao=2; inteiro resultado=0;\n"
     "    escolha(opcao) {\n"
     "        caso 1: resultado=15;\n"
     "        caso 2: resultado=42;\n"
     "        padrao: resultado=0;\n"
     "    }\n"
     "    exibir(\"P ESCOLHA: \"); exibir(resultado);\n"
     "    retorne 0;\n"
     "}\n"},
    {"referencias","/exemplo-referencias.lp",
     "inicio(){\n"
     "    inteiro valor=10;\n"
     "    inteiro* p=&valor;\n"
     "    inteiro** pp=&p;\n"
     "    *p=20;\n"
     "    **pp=*p+22;\n"
     "    exibir(\"P REF: \"); exibir(valor);\n"
     "    retorne 0;\n"
     "}\n"},
    {"ref-funcao","/exemplo-ref-funcao.lp",
     "funcao inteiro{1..12} mes(inteiro{1..12} n) { retorne n; }\n"
     "funcao real{0.0..10.0} nota(real{0.0..10.0} n) { retorne n; }\n"
     "inicio() {\n"
     "    exibir(\"P CONTRATO: mes=\"); exibir(mes(7));\n"
     "    exibir(\" | nota=\"); exibir(nota(8.5)); retorne 0;\n"
     "}\n"},
    {"refinamento","/exemplo-refinamento.lp",
     "funcao inteiro obter() { retorne 7; }\n"
     "inicio() {\n"
     "    inteiro{1..12} mes=obter();\n"
     "    real{0.0..10.0} nota=8.5;\n"
     "    exibir(\"P REFINAMENTO: mes=\"); exibir(mes);\n"
     "    exibir(\" | nota=\"); exibir(nota);\n"
     "    retorne 0;\n"
     "}\n"},
    {"testes","/exemplo-testes.lp",
     "blood test soma {\n"
     "    afirmar(20+22==42,\"soma correta\");\n"
     "}\n"
     "blood test provedor {\n"
     "    prover fs=\"ficticio\";\n"
     "    afirmar(ler_arquivo(\"nota.txt\")==\"ficticio\");\n"
     "}\n"
     "inicio() { exibir(\"P APOS TESTES\"); retorne 0; }\n"},
    {"posse","/exemplo-posse.lp",
     "inicio() {\n"
     "    cadeia origem=\"Furya\";\n"
     "    {\n"
     "        cadeia leitura=emprestar origem;\n"
     "        exibir(\"Leitura: \"); exibir(leitura);\n"
     "    }\n"
     "    cadeia destino=mover origem;\n"
     "    juntar(destino,\" OS\");\n"
     "    exibir(\" | P POSSE: \"); exibir(destino);\n"
     "    retorne 0;\n"
     "}\n"},
    {"modelo","/exemplo-modelo.lp",
     "modelo catraca {\n"
     "    estado trancada; estado liberada; estado erro;\n"
     "    inicio trancada;\n"
     "    transicao trancada -> liberada;\n"
     "    transicao liberada -> trancada;\n"
     "    transicao liberada -> erro quando falso;\n"
     "    invariante estado != erro;\n"
     "}\n"
     "verificar catraca;\n"
     "inicio(){ exibir(\"P MODELO VALIDADO\"); retorne 0; }\n"},
    {"argumentos","/exemplo-argumentos.lp",
     "inicio(){ inteiro i=1; exibir(\"Programa: \"); exibir(argumento(0));\n"
     "  exibir(\"\\nArgumentos: \"); exibir(quantidade_argumentos());\n"
     "  enquanto(i<=quantidade_argumentos()) { exibir(\"\\n> \"); exibir(argumento(i)); i=i+1; } retorne 0; }\n"},
    {"textos2","/exemplo-textos2.lp",
     "inicio() {\n"
     "    cadeia palavra=\"ação\";\n"
     "    exibir(\"P TEXTO: \"); exibir(tamanho_caracteres(palavra));\n"
     "    exibir(\" | \"); exibir(trecho_texto(palavra,1,2));\n"
     "    exibir(\" | \"); exibir(cadeia_para_inteiro(\"42\"));\n"
     "    exibir(\" | \"); exibir(substituir_texto(\"FURYA OS\",\"OS\",\"P\"));\n"
     "    retorne 0;\n"
     "}\n"},
    {"funcoes-registro","/exemplo-funcoes-registro.lp",
     "registro Dado { cadeia nome; inteiro valor; }\n"
     "funcao Dado criar(inteiro valor) {\n"
     "    Dado d; d.nome=\"Furya\"; d.valor=valor;\n"
     "    retorne d;\n"
     "}\n"
     "funcao inteiro alterar(Dado d) {\n"
     "    d.valor=7; retorne d.valor;\n"
     "}\n"
     "inicio() {\n"
     "    Dado original=criar(42);\n"
     "    inteiro outro=alterar(original);\n"
     "    exibir(\"P FUNCOES REGISTRO: \"); exibir(original.valor);\n"
     "    exibir(\" | \"); exibir(outro); retorne 0;\n"
     "}\n"},
    {"copia","/exemplo-copia.lp",
     "registro Dado { cadeia nome; inteiro valor; }\n"
     "inicio() {\n"
     "    Dado grupo[2];\n"
     "    grupo[0].nome=\"Furya\"; grupo[0].valor=42;\n"
     "    grupo[1]=grupo[0];\n"
     "    grupo[0].valor=7;\n"
     "    Dado copia=grupo[1];\n"
     "    exibir(\"P COPIA: \"); exibir(copia.nome);\n"
     "    exibir(\" | \"); exibir(copia.valor);\n"
     "    retorne 0;\n"
     "}\n"},
    {"estruturas","/exemplo-estruturas.lp",
     "registro Endereco { cadeia cidade; inteiro numero; }\n"
     "registro Pessoa { Endereco casa; logico ativa; }\n"
     "inicio() {\n"
     "    Pessoa equipe[2][2];\n"
     "    equipe[1][0].casa.cidade=\"Furya\";\n"
     "    equipe[1][0].casa.numero=42;\n"
     "    equipe[1][0].ativa=verdadeiro;\n"
     "    exibir(\"P ESTRUTURAS: \");\n"
     "    exibir(equipe[1][0].casa.cidade);\n"
     "    exibir(\" | \"); exibir(equipe[1][0].casa.numero);\n"
     "    retorne 0;\n"
     "}\n"},
    {"regvetor","/exemplo-regvetor.lp",
     "registro Pessoa { cadeia nome; inteiro idade; }\n"
     "inicio() {\n"
     "    Pessoa grupo[2];\n"
     "    grupo[0].nome=\"Furya\"; grupo[0].idade=19;\n"
     "    grupo[1].nome=\"OS\"; grupo[1].idade=23;\n"
     "    exibir(\"P GRUPO: \"+grupo[0].nome+\" \"+grupo[1].nome);\n"
     "    exibir(\" | soma=\"); exibir(grupo[0].idade+grupo[1].idade);\n"
     "    retorne 0;\n"
     "}\n"}
};
const char *programa_exemplo(const char *nome,const char **caminho){
    for(unsigned i=0;i<sizeof exemplos/sizeof exemplos[0];i++)if(iguais_sem_caixa(nome,exemplos[i].nome)){
        *caminho=exemplos[i].caminho;return exemplos[i].fonte;
    }
    return 0;
}
