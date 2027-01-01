modelo catraca {
    estado trancada;
    estado liberada;
    estado erro;
    estado desvio;
    inicio trancada;
    transicao trancada -> desvio;
    transicao desvio -> liberada;
    transicao trancada -> liberada;
    transicao liberada -> erro;
    invariante estado != erro;
}
verificar catraca;
