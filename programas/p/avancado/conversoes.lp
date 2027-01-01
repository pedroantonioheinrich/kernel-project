blood test conversoes {
    afirmar(cadeia_para_inteiro(" +42 ")==42,"Sinal e espacos");
    afirmar(cadeia_para_inteiro("2147483647")==2147483647,"Limite positivo");
    afirmar(cadeia_para_inteiro("-2147483648")<0,"Limite negativo");
    afirmar(cadeia_para_real(" 1,25 ")==1.25,"Virgula brasileira");
    afirmar(cadeia_para_real("-.125")==-0.125,"Fracao negativa");
    real limite=cadeia_para_real("214748.3647");
    afirmar(limite>214748.36,"Limite real aceito");
    real menor=limite/1000.0;
    afirmar(menor>214.7482&&menor<214.7485,"Magnitude real");
    afirmar(cadeia_para_real("-214748.3648")<0.0,"Limite negativo real");
}
inicio() {
    inteiro n=cadeia_para_inteiro("42");
    real v=cadeia_para_real("3,125");
    exibir("CONVERSOES: ");
    exibir(n);exibir(" | ");exibir(v);
    retorne 0;
}
