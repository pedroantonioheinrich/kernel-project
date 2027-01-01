funcao cadeia consultar(cadeia url) efeitos rede {
    retorne requisitar(url);
}
inicio() {
    cadeia pagina = consultar("/");
    exibir("P LAB: ");
    exibir(pagina);
    cadeia longa = consultar("/longo");
    exibir("P LONGA: ");
    exibir(tamanho_texto(longa));
    cadeia redir = consultar("/redirecionar");
    exibir("P REDIR: ");
    exibir(tamanho_texto(redir));
    cadeia erro = consultar("/erro");
    exibir("P ERRO: ");
    exibir(tamanho_texto(erro));
    cadeia publico = consultar("https://example.com/?furya=abcdefghijklmnopqrstuvwxyz0123456789");
    exibir("P PUBLICO: ");
    exibir(tamanho_texto(publico));
    cadeia invalido = consultar("file:///etc/passwd");
    exibir("P INVALIDO: ");
    exibir(tamanho_texto(invalido));
    cadeia imagem = consultar("/furya.ppm");
    exibir("P IMAGEM: ");
    exibir(tamanho_texto(imagem));
    retorne 0;
}
