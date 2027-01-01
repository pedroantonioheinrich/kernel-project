funcao inteiro ferramenta(inteiro x,inteiro y,inteiro atual) efeitos io {
    se(y>=17&&x>=247){
        grafico_retangulo(0,42,320,158,cor_rgb(237,245,246));
        grafico_apresentar();exibir("DESENHO: tela limpa.");
        retorne atual;
    }
    se(y<22||y>=37){retorne atual;}
    se(x>=8&&x<39){retorne cor_rgb(142,67,211);}
    se(x>=44&&x<75){retorne cor_rgb(14,143,163);}
    se(x>=80&&x<111){retorne cor_rgb(221,83,103);}
    se(x>=116&&x<147){retorne cor_rgb(81,102,121);}
    retorne atual;
}

blood test ponteiro_privado {
    afirmar(grafico_ponteiro()==-13,"Blood nao recebe ponteiro");
}

inicio() {
    se(grafico_ponteiro()!=-13){retorne 1;}
    se(grafico_abrir()!=0){retorne 2;}
    inteiro fundo=cor_rgb(237,245,246);
    inteiro escuro=cor_rgb(16,30,42);
    inteiro violeta=cor_rgb(142,67,211);
    inteiro oceano=cor_rgb(14,143,163);
    inteiro coral=cor_rgb(221,83,103);
    inteiro cor=violeta;
    grafico_limpar(fundo);
    grafico_retangulo(0,0,320,42,escuro);
    grafico_texto(8,3,cor_rgb(239,247,248),"FURYA DRAW | P");
    grafico_retangulo(8,22,31,15,violeta);
    grafico_retangulo(44,22,31,15,oceano);
    grafico_retangulo(80,22,31,15,coral);
    grafico_retangulo(116,22,31,15,cor_rgb(81,102,121));
    grafico_texto(155,22,cor_rgb(156,183,192),"Q sai");
    grafico_retangulo(247,17,67,21,cor_rgb(43,65,78));
    grafico_texto(253,19,cor_rgb(239,247,248),"Limpar");
    grafico_apresentar();
    exibir("DESENHO: pronto.");
    inteiro anterior=0;
    inteiro px=0;inteiro py=0;
    inteiro tracos=0;
    logico pintando=falso;
    logico ativo=verdadeiro;
    enquanto(ativo) {
        inteiro tecla=grafico_tecla();
        se(tecla==113||tecla==81||tecla==265){ativo=falso;}
        inteiro ev=grafico_ponteiro();
        se(ev<0){ativo=falso;}
        se(!ativo){pintando=falso;}
        se(ev==0){anterior=0;pintando=falso;}
        se(ev>0&&ativo){
            inteiro geracao=ev/16777216;
            inteiro pos=ev%16777216-1;
            inteiro x=pos%65536;inteiro y=pos/65536;
            se(geracao!=anterior){
                anterior=geracao;pintando=y>=42;
                se(pintando){
                    tracos+=1;grafico_retangulo(x,y,2,2,cor);
                    grafico_apresentar();exibir("DESENHO: traco iniciado.");
                }
                senao{cor=ferramenta(x,y,cor);}
                px=x;py=y;
            }
            senao{
                logico mudou=x!=px||y!=py;
                se(pintando&&y>=42&&mudou){
                    grafico_linha(px,py,x,y,cor);
                    grafico_apresentar();px=x;py=y;
                }
                se(y<42){pintando=falso;}
            }
        }
        esperar(2);
    }
    grafico_fechar();
    se(tracos==1){exibir("DESENHO: um traco.");}
    senao{exibir("DESENHO: outros tracos.");}
    retorne 0;
}
