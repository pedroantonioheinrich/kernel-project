blood test texto_brasileiro {
    afirmar(tamanho_caracteres("ação") == 4,"Unicode por ponto de codigo");
    afirmar(tamanho_texto("ação") == 6,"Bytes");
    afirmar(iguais(trecho_texto("ação",1,2),"çã"),"Trecho UTF-8");
    afirmar(iguais(maiusculo("ação café"),"AÇÃO CAFÉ"),"Maiuscula brasileira");
    afirmar(iguais(minusculo("ÓRGÃO"),"órgão"),"Minuscula brasileira");
    afirmar(iguais(substituir_texto("açãobação","ação","X"),"XbX"),"Substituicao");
    afirmar(iguais(aparar_texto("  café  "),"café"),"Aparar");
    afirmar(contem_texto("ação","çã"),"Contem");
    afirmar(comeca_com("ação","aç"),"Prefixo");
    afirmar(termina_com("ação","ão"),"Sufixo");
    afirmar(iguais(repetir_texto("ç",3),"ççç"),"Repetir");
    afirmar(iguais(repetir_texto("",2147483647),""),"Vazio");
    afirmar(contar_partes("um::dois:",":") == 4,"Partes inclusive vazias");
    afirmar(iguais(parte_texto("um::dois:",":",1),""),"Parte vazia");
    afirmar(iguais(parte_texto("um::dois:",":",2),"dois"),"Parte");
    afirmar(iguais(parte_texto("um::dois:",":",3),""),"Parte final");
}
inicio() {
    cadeia s = maiusculo(aparar_texto(" ação café "));
    exibir(s);
    exibir(" / ");
    exibir(parte_texto("um::dois:",":",2));
    exibir(" / ");
    exibir(repetir_texto("ç",3));
    retorne 0;
}
