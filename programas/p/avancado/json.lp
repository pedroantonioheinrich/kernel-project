blood test json_puro {
    cadeia documento = "{\"nome\":\"ação\",\"itens\":[1,true,null]}";
    afirmar(json_valido(documento),"JSON valido");
    afirmar(!json_valido("{\"a\":01}"),"Numero invalido");
    afirmar(json_tamanho(documento) == 2,"Objeto");
    afirmar(json_existe(documento,"nome"),"Chave");
    afirmar(!json_existe(documento,"ausente"),"Ausente");
    afirmar(iguais(json_obter(documento,"nome"),"ação"),"UTF-8");
    cadeia itens = json_obter(documento,"itens");
    afirmar(json_tamanho(itens) == 3,"Vetor");
    afirmar(iguais(json_indice(itens,1),"true"),"Logico");
    afirmar(iguais(json_indice(itens,2),"null"),"Nulo");
    afirmar(iguais(json_obter("{\"x\":\"\\u00e7\"}","x"),"ç"),"Escape Unicode");
}
inicio() {
    exibir("P ELF JSON: ");
    exibir(json_obter("{\"nome\":\"Furya OS\"}","nome"));
    exibir(" | ");
    exibir(json_indice("[10,42]",1));
    exibir(" | 100% %s %n");
    retorne 0;
}
