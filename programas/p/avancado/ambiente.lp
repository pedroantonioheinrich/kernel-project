inicio() {
    cadeia modo = ambiente("APP_MODE");
    cadeia privado = ambiente("NAO_EXPORTADA");
    exibir("P AMBIENTE: ");
    exibir(modo);
    exibir(" | privado=");
    exibir(tamanho_texto(privado));
    retorne 0;
}
