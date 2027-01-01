modelo catraca {
    estado trancada;
    estado liberada;
    estado erro;
    inicio trancada;
    transicao trancada -> liberada quando estado == trancada e verdadeiro;
    transicao liberada -> trancada;
    transicao liberada -> erro quando falso;
    invariante nao (estado == erro);
    invariante estado == trancada ou estado == liberada;
}
verificar catraca;
inicio() {
    exibir("P MODELO VALIDADO");
    retorne 0;
}
