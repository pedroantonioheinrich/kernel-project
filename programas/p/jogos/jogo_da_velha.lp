// Jogo nativo criado inteiramente em Linguagem P para o Furya OS.
inteiro tabuleiro[3][3];
inteiro vez=1;
inteiro jogadas=0;
inteiro ganhador=0;

funcao vazio reiniciar() efeitos estado {
    para(inteiro i=0;i<3;i++){
        para(inteiro j=0;j<3;j++){tabuleiro[i][j]=0;}
    }
    vez=1; jogadas=0; ganhador=0;
}
funcao inteiro vencedor() efeitos estado {
    para(inteiro i=0;i<3;i++){
        se(tabuleiro[i][0]!=0&&tabuleiro[i][0]==tabuleiro[i][1]&&tabuleiro[i][1]==tabuleiro[i][2]){retorne tabuleiro[i][0];}
        se(tabuleiro[0][i]!=0&&tabuleiro[0][i]==tabuleiro[1][i]&&tabuleiro[1][i]==tabuleiro[2][i]){retorne tabuleiro[0][i];}
    }
    se(tabuleiro[0][0]!=0&&tabuleiro[0][0]==tabuleiro[1][1]&&tabuleiro[1][1]==tabuleiro[2][2]){retorne tabuleiro[0][0];}
    se(tabuleiro[0][2]!=0&&tabuleiro[0][2]==tabuleiro[1][1]&&tabuleiro[1][1]==tabuleiro[2][0]){retorne tabuleiro[0][2];}
    retorne 0;
}
funcao vazio desenhar() efeitos io,estado {
    inteiro fundo=cor_rgb(11,20,30);
    inteiro cartao=cor_rgb(24,39,49);
    inteiro menta=cor_rgb(95,241,190);
    inteiro ambar=cor_rgb(255,204,99);
    inteiro tinta=cor_rgb(238,247,248);
    grafico_limpar(fundo);
    grafico_texto(14,10,menta,"FURYA P / JOGO DA VELHA");
    para(inteiro i=0;i<3;i++){
        para(inteiro j=0;j<3;j++){
            inteiro x=20+j*50;inteiro y=40+i*50;
            grafico_retangulo(x+2,y+2,46,46,cartao);
            se(tabuleiro[i][j]==1){
                grafico_linha(x+12,y+12,x+38,y+38,menta);
                grafico_linha(x+12,y+38,x+38,y+12,menta);
            }senao{
                se(tabuleiro[i][j]==2){grafico_circulo(x+25,y+25,15,ambar);}
            }
        }
    }
    grafico_texto(190,46,tinta,"ESTADO");
    se(ganhador==1){grafico_texto(190,68,menta,"X venceu!");}
    senao{se(ganhador==2){grafico_texto(190,68,ambar,"O venceu!");}
    senao{se(jogadas==9){grafico_texto(190,68,tinta,"Empate!");}
    senao{se(vez==1){grafico_texto(190,68,menta,"Vez de X");}
    senao{grafico_texto(190,68,ambar,"Vez de O");}}}}
    grafico_texto(190,105,tinta,"Jogadas: "+inteiro_para_cadeia(jogadas));
    grafico_retangulo(190,144,116,34,cor_rgb(30,63,62));
    grafico_texto(199,153,menta,"REINICIAR");
    grafico_texto(190,182,tinta,"Q: sair");
    grafico_apresentar();
}
inicio(){
    se(grafico_abrir()!=0){retorne 1;}
    desenhar();
    sempre{
        inteiro tecla=grafico_tecla();
        se(tecla==113||tecla==81||tecla==265){pare;}
        inteiro ev=grafico_clique();
        se(ev>0){
            inteiro x=(ev-1)%65536;inteiro y=(ev-1)/65536;
            se(x>=190&&x<306&&y>=144&&y<178){
                reiniciar();exibir("JOGO: reiniciado");desenhar();
            }senao{
                se(ganhador==0&&jogadas<9&&x>=20&&x<170&&y>=40&&y<190){
                    inteiro i=(y-40)/50;inteiro j=(x-20)/50;
                    se(tabuleiro[i][j]==0){
                        tabuleiro[i][j]=vez;jogadas+=1;ganhador=vencedor();
                        exibir("JOGO: jogada "+inteiro_para_cadeia(jogadas)+"; ");
                        se(ganhador==1){exibir("JOGO: X venceu");}
                        se(ganhador==2){exibir("JOGO: O venceu");}
                        se(ganhador==0&&jogadas==9){exibir("JOGO: empate");}
                        se(vez==1){vez=2;}senao{vez=1;}
                        desenhar();
                    }
                }
            }
        }
        esperar(10);
    }
    grafico_fechar();exibir("JOGO: encerrado");retorne 0;
}
