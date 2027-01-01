#include "abi.h"
#define COLS 20
#define ROWS 9
#define CELL 14
#define OX 20
#define OY 45
#define MAX 80
#define FUNDO 0x10212d
#define PAINEL 0x183a47
#define PELE 0x49d6a4
#define CABECA 0xa3f0be
#define FRUTA 0xff8460
#define LETRA 0xe9f4f0
#define SUAVE 0x91b7c3
typedef struct {
    uint8_t xs[MAX],ys[MAX];unsigned n,pontos,recorde;int dx,dy,fx,fy;uint32_t rng;int estado,persistente;
} jogo;
static int ocupado(const jogo *j,int x,int y){
    for(unsigned i=0;i<j->n;i++)if(j->xs[i]==x&&j->ys[i]==y)return 1;
    return 0;
}
static void fruta(jogo *j){
    j->rng=j->rng*1664525u+1013904223u;unsigned ini=(j->rng>>16)%(COLS*ROWS);
    for(unsigned i=0;i<COLS*ROWS;i++){unsigned p=(ini+i)%(COLS*ROWS);int x=p%COLS,y=p/COLS;
        if(!ocupado(j,x,y)){j->fx=x;j->fy=y;return;}}
}
static void reiniciar(jogo *j){
    j->n=3;j->pontos=0;j->dx=1;j->dy=0;j->estado=4;
    j->xs[0]=10;j->xs[1]=9;j->xs[2]=8;j->ys[0]=j->ys[1]=j->ys[2]=4;
    // Uma fruta inicial à frente permite aprender e testar o primeiro ponto.
    j->fx=12;j->fy=4;
}
static unsigned numero(char *s,unsigned n){
    unsigned k=0;do{s[k++]=(char)('0'+n%10);n/=10;}while(n);
    for(unsigned i=0;i<k/2;i++){char c=s[i];s[i]=s[k-i-1];s[k-i-1]=c;}s[k]=0;return k;
}
static void ler_recorde(jogo *j){
    char b[8];int32_t n=sistema_ler_arquivo("recorde.txt",b,sizeof b);
    j->persistente=n>=0||n==-2;j->recorde=0;
    if(n>0&&n<=2){unsigned v=0;for(int i=0;i<n;i++){if(b[i]<'0'||b[i]>'9')return;v=v*10+(unsigned)(b[i]-'0');}if(v<=MAX-3)j->recorde=v;}
}
static void salvar_recorde(jogo *j){
    if(j->pontos<=j->recorde)return;
    j->recorde=j->pontos;
    if(j->persistente){char b[12];unsigned n=numero(b,j->recorde);if(sistema_gravar_arquivo("recorde.txt",b,n)!=(int32_t)n)j->persistente=0;}
}
static void desenhar(const jogo *j){
    grafico_retangulo(0,0,320,200,FUNDO);
    grafico_retangulo(0,0,320,35,0x254b55);
    grafico_texto_literal(14,8,LETRA,"COBRINHA");
    grafico_texto_literal(110,8,SUAVE,"Rec:");char rec[12];unsigned nr=numero(rec,j->recorde);grafico_texto(145,8,LETRA,rec,nr);
    grafico_texto_literal(192,8,SUAVE,"Pontos:");
    char b[12];unsigned k=numero(b,j->pontos);grafico_texto(257,8,LETRA,b,k);
    grafico_retangulo(OX-2,OY-2,COLS*CELL+4,ROWS*CELL+4,0x37606a);
    grafico_retangulo(OX,OY,COLS*CELL,ROWS*CELL,PAINEL);
    for(int x=1;x<COLS;x++)grafico_retangulo(OX+x*CELL,OY,1,ROWS*CELL,0x224854);
    for(int y=1;y<ROWS;y++)grafico_retangulo(OX,OY+y*CELL,COLS*CELL,1,0x224854);
    grafico_retangulo(OX+j->fx*CELL+3,OY+j->fy*CELL+3,CELL-6,CELL-6,FRUTA);
    for(unsigned i=0;i<j->n;i++)grafico_retangulo(OX+j->xs[i]*CELL+1,OY+j->ys[i]*CELL+1,CELL-2,CELL-2,i?PELE:CABECA);
    if(j->estado){
        grafico_retangulo(48,87,224,43,0x10212d);
        if(j->estado==4)grafico_texto_literal(57,91,LETRA,"P / SETAS PARA JOGAR");
        else if(j->estado==1)grafico_texto_literal(93,91,LETRA,"PAUSA");
        else if(j->estado==3)grafico_texto_literal(82,91,LETRA,"VOCE VENCEU!");
        else grafico_texto_literal(82,91,LETRA,"FIM DE JOGO");
        grafico_texto_literal(57,109,SUAVE,"P continua | R reinicia");
    }
    grafico_texto_literal(12,180,SUAVE,"Setas/WASD P pausa R reinicia Q sai");
    grafico_apresentar();
}
static void avancar(jogo *j){
    int x=j->xs[0]+j->dx,y=j->ys[0]+j->dy;int comeu=x==j->fx&&y==j->fy;
    if(x<0||x>=COLS||y<0||y>=ROWS){j->estado=2;return;}
    unsigned limite=j->n-(comeu?0:1);for(unsigned i=0;i<limite;i++)if(j->xs[i]==x&&j->ys[i]==y){j->estado=2;return;}
    if(comeu&&j->n<MAX){j->n++;j->pontos++;salvar_recorde(j);const char m[]="COBRA: ponto!\n";sistema_escrever(m,sizeof m-1);if(j->n==MAX){j->estado=3;}}
    for(unsigned i=j->n-1;i>0;i--){j->xs[i]=j->xs[i-1];j->ys[i]=j->ys[i-1];}
    j->xs[0]=(uint8_t)x;j->ys[0]=(uint8_t)y;if(comeu)fruta(j);
}
__attribute__((section(".inicio"),noreturn)) void _start(void){
    jogo j;j.rng=sistema_tempo()+sistema_pid();ler_recorde(&j);reiniciar(&j);
    if(grafico_abrir()<0)sistema_sair(1);
    desenhar(&j);
    for(;;){
        sistema_dormir(j.estado?8:12);
        int32_t t;int dx=j.dx,dy=j.dy;int reiniciou=0;
        while((t=grafico_tecla())>0){
            if(t=='q'||t=='Q'||t==GRAF_ESC)sistema_sair(0);
            if(t=='r'||t=='R'){reiniciar(&j);reiniciou=1;dx=j.dx;dy=j.dy;}
            else if(t=='p'||t=='P'){if(j.estado==4)j.estado=0;else if(j.estado<2)j.estado=!j.estado;}
            else if(t==GRAF_CIMA||t=='w'||t=='W'){if(j.estado==4)j.estado=0;if(j.dy!=1){dx=0;dy=-1;}}
            else if(t==GRAF_BAIXO||t=='s'||t=='S'){if(j.estado==4)j.estado=0;if(j.dy!=-1){dx=0;dy=1;}}
            else if(t==GRAF_ESQ||t=='a'||t=='A'){if(j.estado==4)j.estado=0;if(j.dx!=1){dx=-1;dy=0;}}
            else if(t==GRAF_DIR||t=='d'||t=='D'){if(j.estado==4)j.estado=0;if(j.dx!=-1){dx=1;dy=0;}}
        }
        j.dx=dx;j.dy=dy;if(!j.estado&&!reiniciou)avancar(&j);
        desenhar(&j);
    }
}
