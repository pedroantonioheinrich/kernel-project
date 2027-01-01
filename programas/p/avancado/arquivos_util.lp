blood test arquivos_isolados {
    prover fs = "AçB";
    afirmar(arquivo_existe("teste.txt"),"FS ficticio");
    afirmar(tamanho_arquivo("teste.txt") == 4,"Bytes do mock");
    afirmar(iguais(ler_trecho_arquivo("teste.txt",1,2),"ç"),"Recorte do mock");
    afirmar(anexar_arquivo("teste.txt","x") == -13,"Sem append real");
    afirmar(remover_arquivo("teste.txt") == -13,"Sem exclusao real");
    afirmar(renomear_arquivo("teste.txt","outro.txt") == -13,"Sem rename real");
    afirmar(iguais(listar_arquivos(),""),"Sem listar disco real");
}
inicio() {
    se(arquivo_existe("nota.txt")) { retorne 1; }
    se(anexar_arquivo("nota.txt","AçB") != 4) { retorne 2; }
    se(tamanho_arquivo("nota.txt") != 4) { retorne 3; }
    se(!iguais(ler_trecho_arquivo("nota.txt",1,2),"ç")) { retorne 4; }
    cadeia bloco = repetir_texto("x",500);
    inteiro i;
    para(i de 1 ate 4) {
        inteiro total = anexar_arquivo("nota.txt",bloco);
        exibir("APPEND: "); exibir(total); exibir(" esperado "); exibir(4+i*500); exibir("\n");
        se(total != 4+i*500) { retorne 5; }
    }
    se(tamanho_arquivo("nota.txt") != 2004) { retorne 6; }
    se(!iguais(ler_trecho_arquivo("nota.txt",2000,10),"xxxx")) { retorne 7; }
    se(anexar_arquivo("outro.txt","ok") != 2) { retorne 8; }
    se(renomear_arquivo("nota.txt","outro.txt") != -17) { retorne 9; }
    se(renomear_arquivo("nota.txt","final.txt") != 0) { retorne 10; }
    se(!arquivo_existe("final.txt") || arquivo_existe("nota.txt")) { retorne 11; }
    se(remover_arquivo("../acesso.txt") != -22) { retorne 12; }
    se(anexar_arquivo("programa.lp","x") != -22) { retorne 13; }
    se(remover_arquivo("outro.txt") != 0) { retorne 14; }
    cadeia lista = listar_arquivos();
    se(!iguais(lista,"final.txt\n")) { retorne 15; }
    exibir("P ELF FS: dados privados 2004 bytes; lista final.txt");
    retorne 0;
}
