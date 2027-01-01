registro Pessoa {
    cadeia nome;
    inteiro idade;
}

funcao real media(real a, real b) {
    retorno (a+b)/2.0;
}

inicio() {
    Pessoa pessoa;
    pessoa.nome = "Pedro";
    pessoa.idade = 38;
    real nota = media(8.5,9.5);
    inteiro matriz[2][2];
    matriz[0][0] = 3;
    matriz[1][1] = 4;
    cadeia msg = pessoa.nome;
    juntar(msg," / Furya OS");
    exibir(msg);
    exibir(" | media=");
    exibir(nota);
    exibir(" | matriz=");
    exibir(matriz[0][0]+matriz[1][1]);
    retorne 0;
}
