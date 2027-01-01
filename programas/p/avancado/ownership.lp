inicio() {
    cadeia origem = "Furya";
    {
        cadeia leitura = emprestar origem;
        exibir("P EMPRESTIMO: ");
        exibir(leitura);
        cadeia origem = "sombra";
        exibir(" | ");
        exibir(origem);
    }
    cadeia destino = mover origem;
    juntar(destino," OS");
    exibir(" | P MOVIDO: ");
    exibir(destino);
    retorne 0;
}
