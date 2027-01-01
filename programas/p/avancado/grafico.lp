blood test grafico_isolado {
    afirmar(grafico_abrir() == -13,"Blood nao abre janela");
    afirmar(grafico_clique() == -13,"Blood nao recebe mouse");
    afirmar(cor_rgb(255,0,255) == 16711935,"RGB puro");
    afirmar(cor_rgb(256,0,0) == -22,"RGB invalido");
}

inicio() {
    se(grafico_abrir() != 0) { retorne 1; }
    inteiro fundo = cor_rgb(12,25,38);
    inteiro destaque = cor_rgb(71,207,186);
    inteiro branco = cor_rgb(238,245,249);
    se(grafico_limpar(fundo) != 0) { retorne 2; }
    se(grafico_retangulo(12,12,296,38,cor_rgb(29,57,76)) != 0) { retorne 3; }
    grafico_texto(20,22,branco,"FURYA P | APLICATIVO ELF");
    grafico_texto(24,65,branco,"Clique na superficie privada.");
    grafico_circulo(160,126,30,destaque);
    grafico_linha(70,126,250,126,destaque);
    se(grafico_circulo(320,0,0,branco) != -22) { retorne 4; }
    grafico_apresentar();
    exibir("P ELF GRAFICO: pronto.");
    inteiro evento = 0;
    enquanto(evento == 0) {
        evento = grafico_clique();
        esperar(30);
    }
    se(evento < 0) { retorne 5; }
    inteiro x = (evento - 1) % 65536;
    inteiro y = (evento - 1) / 65536;
    se(x < 0 || x >= 320 || y < 0 || y >= 200) { retorne 6; }
    grafico_circulo(x,y,12,branco);
    grafico_apresentar();
    exibir("P ELF GRAFICO: clique confirmado.");
    inteiro tecla = 0;
    enquanto(tecla != 113 && tecla >= 0) {
        tecla = grafico_tecla();
        esperar(30);
    }
    se(grafico_fechar() != 0 || grafico_clique() != -13) { retorne 7; }
    exibir("P ELF GRAFICO: encerrado.");
    retorne 0;
}
