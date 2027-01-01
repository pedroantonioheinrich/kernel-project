usar "util.lp"

funcao vazio persistir(cadeia msg) efeitos fs {
    escrever_arquivo("nota.txt",msg);
}

inicio() {
    inteiro{1..12} mes = 7;
    cadeia mensagem = "Furya P";
    cadeia temporario;
    inteiro i;
    para(i de 1 ate 300) {
        temporario = inteiro_para_cadeia(i);
        juntar(temporario,"!");
    }
    persistir(mensagem);
    cadeia recuperado = ler_arquivo("nota.txt");
    exibir(recuperado);
    exibir(" | dobro=");
    exibir(dobro(mes));
    exibir(" | ultimo=");
    exibir(temporario);
    retorne 0;
}
