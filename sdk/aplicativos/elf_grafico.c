#include "abi.h"
#define DIZER(s) sistema_escrever(s,sizeof(s)-1)
#define EXIGIR(x) do{if(!(x))sistema_sair(__LINE__);}while(0)
__attribute__((section(".inicio"),noreturn)) void _start(void){
    EXIGIR(grafico_clique()==-13&&grafico_fechar()==-13);
    EXIGIR(grafico_abrir()==0);
    EXIGIR(grafico_retangulo(0,0,320,200,0x10212c)==0);
    EXIGIR(grafico_linha(0,0,319,199,0x357492)==0);
    EXIGIR(grafico_circulo(160,100,34,0x62d7c5)==0);
    EXIGIR(grafico_linha(320,0,0,0,0)==-22);
    EXIGIR(sistema_chamada3(79,0xffffffff,0,0)==-22);
    EXIGIR(sistema_chamada3(80,0,321,0)==-22);
    EXIGIR(grafico_texto_literal(12,16,0xffffff,"SDK NATIVO | clique no painel")==0);
    EXIGIR(grafico_apresentar()==0&&grafico_clique()==0);
    DIZER("SDK GRAFICO: pronto.\n");
    int32_t clique=0;
    for(unsigned i=0;i<1200&&!clique;i++){clique=grafico_clique();sistema_dormir(5);}
    EXIGIR(clique>0);
    unsigned x=(unsigned)(clique-1)&65535,y=(unsigned)(clique-1)>>16;
    EXIGIR(x<320&&y<200);
    EXIGIR(grafico_fechar()==0&&grafico_clique()==-13);
    EXIGIR(grafico_abrir()==0&&grafico_clique()==0);
    EXIGIR(grafico_fechar()==0);
    DIZER("SDK GRAFICO: clique privado, fechamento e reabertura OK.\n");
    sistema_sair(0);
}
