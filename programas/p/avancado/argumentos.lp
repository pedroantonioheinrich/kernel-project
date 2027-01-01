blood test argumentos_isolados {
    afirmar(quantidade_argumentos() == 0,"Blood sem argumentos");
    afirmar(iguais(argumento(0),""),"Blood sem nome real");
}
inicio() {
    se(quantidade_argumentos() == 0) {
        exibir("P ELF ARG: sem argumentos.");
        retorne 0;
    }
    se(quantidade_argumentos() != 3) { retorne 1; }
    se(!iguais(argumento(0),"pargs")) { retorne 2; }
    se(!iguais(argumento(1),"dois nomes")) { retorne 3; }
    se(!iguais(argumento(2),"")) { retorne 4; }
    se(!iguais(argumento(3),"fim")) { retorne 5; }
    exibir("P ELF ARG: ");
    exibir(argumento(0)); exibir(" | ");
    exibir(argumento(1)); exibir(" | vazio | ");
    exibir(argumento(3));
    retorne 0;
}
