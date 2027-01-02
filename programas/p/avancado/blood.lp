funcao inteiro ler_relogio() efeitos relogio {
    retorne agora();
}

blood test servicos_controlados {
    prover fs = "conteudo falso";
    prover rede = "pagina falsa";
    prover relogio = 1234;
    prover aleatorio = 7;
    cadeia conteudo = ler_arquivo("nao_existe.txt");
    afirmar(iguais(conteudo,"conteudo falso"),"FS simulado");
    afirmar(iguais(requisitar("https://example.com"),"pagina falsa"),"rede simulada");
    afirmar(ler_relogio() == 1234,"relogio controlado");
    afirmar(aleatorio() == 7,"aleatorio controlado");
    escrever_arquivo("nao_gravar.txt","somente teste");
}
blood test provedores_limpos {
    afirmar(tamanho_texto(ler_arquivo("nao_existe.txt")) == 0,"FS sem provedor");
    afirmar(agora() == 0,"relogio sem provedor");
    afirmar(aleatorio() == 0,"aleatorio sem provedor");
}
inicio() {
    exibir("P APOS TESTES");
    retorne 0;
}
