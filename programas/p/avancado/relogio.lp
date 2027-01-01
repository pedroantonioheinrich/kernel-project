funcao cadeia hora() efeitos relogio {
    retorne data_hora();
}
blood test relogio_controlado {
    prover relogio = 90061000;
    afirmar(iguais(hora(),"1970-01-02 01:01:01"),"Data deterministica");
    esperar(1000);
    afirmar(agora() == 90061000,"Espera nao dorme em blood");
}
blood test relogio_limpo {
    afirmar(iguais(data_hora(),"1970-01-01 00:00:00"),"Mock reiniciado");
}
inicio() {
    cadeia s = hora();
    se(tamanho_texto(s) != 19) { retorne 1; }
    exibir("P ELF RTC: ");
    exibir(s);
    retorne 0;
}
