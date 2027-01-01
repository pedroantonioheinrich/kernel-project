funcao cadeia consultar() efeitos rede {
    retorne requisitar("https://api.github.com/repos/python/cpython/languages");
}
funcao inteiro kib(cadeia json,cadeia nome) {
    se(!json_existe(json,nome)){retorne 0;}
    cadeia numero=json_obter(json,nome);
    inteiro n=tamanho_texto(numero);
    se(n<1||n>9){retorne -1;}
    inteiro i=0;
    enquanto(i<n){
        se(!contem_texto("0123456789",trecho_texto(numero,i,1))){retorne -1;}
        i+=1;
    }
    inteiro bytes=cadeia_para_inteiro(numero);
    se(bytes<0){retorne -1;}
    retorne bytes/1024;
}
funcao inteiro barra(cadeia nome,inteiro y,inteiro valor,inteiro max,inteiro cor) efeitos io {
    inteiro largura=0;
    se(max>0){largura=(valor*160)/max;}
    se(valor>0&&largura==0){largura=1;}
    grafico_texto(14,y,cor_rgb(224,237,244),nome);
    grafico_retangulo(91,y+2,160,11,cor_rgb(39,57,70));
    se(largura>0){grafico_retangulo(91,y+2,largura,11,cor);}
    grafico_texto(260,y,cor_rgb(224,237,244),inteiro_para_cadeia(valor));
    retorne 0;
}
funcao inteiro cabecalho() efeitos io {
    grafico_limpar(cor_rgb(12,25,36));
    grafico_retangulo(0,0,320,44,cor_rgb(24,43,55));
    grafico_texto(12,4,cor_rgb(95,241,190),"FURYA DEV | CPYTHON");
    grafico_texto(12,23,cor_rgb(168,192,201),"R consulta | Q sai");
    grafico_retangulo(224,16,90,24,cor_rgb(37,83,86));
    grafico_texto(231,20,cor_rgb(95,241,190),"Consultar");
    grafico_texto(260,44,cor_rgb(168,192,201),"KiB");
    retorne 0;
}
funcao inteiro painel(cadeia dados) efeitos io {
    cabecalho();
    se(!json_valido(dados)||!json_existe(dados,"Python")||!json_existe(dados,"C")){
        grafico_texto(12,80,cor_rgb(248,125,136),"Internet/API indisponivel.");
        grafico_texto(12,103,cor_rgb(168,192,201),"Inicie com REDE=2 ou 3.");
        grafico_apresentar();exibir("FURYA DEV: consulta indisponivel.");
        retorne 0;
    }
    inteiro py=kib(dados,"Python");inteiro c=kib(dados,"C");
    inteiro cpp=kib(dados,"C++");inteiro sh=kib(dados,"Shell");
    inteiro max=py;
    se(c>max){max=c;}se(cpp>max){max=cpp;}se(sh>max){max=sh;}
    se(max==0||py<0||c<0||cpp<0||sh<0){
        grafico_texto(12,80,cor_rgb(248,125,136),"Dados da API invalidos.");
        grafico_texto(12,103,cor_rgb(168,192,201),"Sem valores inventados.");
        grafico_apresentar();exibir("FURYA DEV: dados invalidos.");
        retorne 0;
    }
    barra("Python",65,py,max,cor_rgb(95,241,190));
    barra("C",92,c,max,cor_rgb(112,191,220));
    barra("C++",119,cpp,max,cor_rgb(188,155,250));
    barra("Shell",146,sh,max,cor_rgb(255,204,99));
    grafico_texto(12,176,cor_rgb(168,192,201),"GitHub API | 4 linguagens");
    grafico_apresentar();exibir("FURYA DEV: resposta publica valida.");
    retorne 0;
}
blood test dados {
    afirmar(kib("{\"Python\":2048,\"C\":1024}","Python")==2,"Conversao de bytes");
    afirmar(kib("{\"C\":1024}","Python")==0,"Chave ausente");
    afirmar(cadeia_para_inteiro(" +42 ")==42,"Conversao estrita");
    afirmar(kib("{\"Python\":\"ruim\"}","Python")==-1,"Dado nao numerico");
}
inicio() {
    se(grafico_abrir()!=0){retorne 1;}
    cabecalho();
    grafico_texto(12,65,cor_rgb(224,237,244),"Veja linguagens de CPython.");
    grafico_texto(12,93,cor_rgb(168,192,201),"Pressione R para consultar.");
    grafico_texto(12,121,cor_rgb(168,192,201),"Usa HTTPS via gateway.");
    grafico_apresentar();exibir("FURYA DEV: pronto, sem GET.");
    logico ativo=verdadeiro;
    enquanto(ativo){
        inteiro tecla=grafico_tecla();
        se(tecla==113||tecla==81||tecla==265){ativo=falso;}
        logico pedido=tecla==114||tecla==82;
        inteiro clique=grafico_clique();
        se(clique>0){
            inteiro cx=(clique-1)%65536;inteiro cy=(clique-1)/65536;
            se(cx>=224&&cx<314&&cy>=16&&cy<40){pedido=verdadeiro;}
        }
        se(pedido&&ativo){
            cabecalho();
            grafico_texto(12,80,cor_rgb(95,241,190),"Consultando GitHub...");
            grafico_apresentar();
            exibir("FURYA DEV: consulta explicita.");
            cadeia dados=consultar();
            painel(dados);
        }
        esperar(20);
    }
    grafico_fechar();retorne 0;
}
