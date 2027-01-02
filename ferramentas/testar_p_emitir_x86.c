#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "p_emitir_x86.h"
size_t comprimento(const char *s){return strlen(s);}
void copiar_texto(char*d,const char*s,size_t cap){if(!cap)return;size_t n=strlen(s);if(n>=cap)n=cap-1;memcpy(d,s,n);d[n]=0;}
void brsh_escrever(const char *s){fputs(s,stdout);}
void brsh_linha(const char *s){puts(s);}
void brsh_numero(uint32_t n){printf("%u",n);}
static p_codigo p;
static uint8_t b[32768];
static p_erro_nativo e;
static unsigned n;
static void compilar(const char *fonte){
    assert(p_compilar_detalhado(&p,fonte,0,true));
}
static void falhar(void){
    unsigned antes=n=777;
    memset(b,0xa5,sizeof b);
    assert(!p_emitir_x86(&p,b,sizeof b,&n,&e)&&e.mensagem&&n==antes);
    for(unsigned i=0;i<sizeof b;i++)assert(b[i]==0xa5);
}
int main(void){
    compilar("inicio(){inteiro x=20;inteiro y=22;exibir(\"Resultado: \");exibir(x+y);retorne 0;}");
    if(!p_emitir_x86(&p,b,sizeof b,&n,&e)){fprintf(stderr,"%s linha %u\n",e.mensagem,e.linha);return 1;}
    assert(n>0&&n<=32768&&b[0]==0xfc);
    compilar("inicio(){inteiro i=0;inteiro soma=0;enquanto(i<7){soma+=i;i+=1;}se(soma==21){exibir(soma);}retorne 0;}");
    assert(p_emitir_x86(&p,b,sizeof b,&n,&e));
    printf("OK geração de código nativo P de %u bytes, com salto e variáveis.\n",n);
    const char *fun="funcao inteiro soma(inteiro a,inteiro b){retorne a+b;} inicio(){exibir(soma(20,22));retorne 0;}";
    compilar(fun);assert(p_emitir_x86(&p,b,sizeof b,&n,&e));
    compilar(fun);p.instrucoes[0].op=P_SALTO;p.instrucoes[0].arg=(int32_t)p.entrada;falhar();
    compilar(fun);p.funcoes[0].argumentos_celulas=99;falhar();
    compilar(fun);p.funcoes[0].retorno=255;falhar();
    compilar(fun);p.instrucoes[p.entrada].op=P_CHAMAR;p.instrucoes[p.entrada].arg=99;falhar();
    compilar("funcao inteiro fat(inteiro n){se(n<=1){retorne 1;}retorne n*fat(n-1);} inicio(){exibir(fat(6));retorne 0;}");
    assert(p_emitir_x86(&p,b,sizeof b,&n,&e));
    puts("OK funções escalares, recursão, parâmetros e domínios inválidos.");
    const char *rg="registro item{inteiro n;real x;} funcao inteiro altera(item a){a.n=7;retorne a.n;} inicio(){item a;a.n=42;a.x=1.25;item b=a;exibir(altera(b));exibir(a.n);exibir(b.x);retorne 0;}";
    compilar(rg);assert(p_emitir_x86(&p,b,sizeof b,&n,&e));
    compilar(rg);int reg_ok=0;for(unsigned i=0;i<p.tamanho;i++)if(p.instrucoes[i].op==P_EMPILHAR_REGISTRO){p.instrucoes[i].arg=65;reg_ok=1;break;}assert(reg_ok);falhar();
    puts("OK registro local e parâmetro por valor; quantidade inválida rejeitada.");
    const char *ret="registro item{inteiro n;real x;} funcao item criar(inteiro n){item r;r.n=n;r.x=1.25;retorne r;} inicio(){item a=criar(42);exibir(a.n);exibir(a.x);retorne 0;}";
    compilar(ret);assert(p_emitir_x86(&p,b,sizeof b,&n,&e));
    compilar(ret);for(unsigned i=0;i<p.tamanho;i++)if(p.instrucoes[i].op==P_RETORNAR_REGISTRO){p.instrucoes[i].arg=65;break;}falhar();
    compilar("registro par{inteiro a;inteiro b;} funcao par cria(){par p;p.a=40;p.b=2;retorne p;} funcao par rec(inteiro n){se(n==0){retorne cria();}par p=rec(n-1);p.a+=1;retorne p;} inicio(){par q=rec(3);exibir(q.a);exibir(q.b);retorne 0;}");
    assert(p_emitir_x86(&p,b,sizeof b,&n,&e));
    compilar("registro par{inteiro a;inteiro b;} funcao par cria(inteiro n){se(n==1){par p;retorne p;}} inicio(){par q=cria(0);retorne 0;}");
    assert(p_emitir_x86(&p,b,sizeof b,&n,&e));
    puts("OK retorno de registro nativo e largura inválida rejeitada.");
    const char *r="inicio(){inteiro a=40;inteiro *p=&a;inteiro **q=&p;**q=42;exibir(*p);exibir(a);retorne 0;}";
    compilar(r);assert(p_emitir_x86(&p,b,sizeof b,&n,&e));
    compilar(r);for(unsigned i=0;i<p.tamanho;i++)if(p.instrucoes[i].op==P_LER_REF){p.instrucoes[i].arg=0x4001;break;}falhar();
    compilar(r);for(unsigned i=0;i<p.tamanho;i++)if(p.instrucoes[i].op==P_GUARDAR_REF){p.instrucoes[i].arg=0x0103;break;}falhar();
    puts("OK referências locais de um/dois níveis, descritores inválidos rejeitados.");
    const char *glob="inteiro base=40;constante inteiro delta=2;inteiro v[3];inteiro m[2][2];funcao inteiro soma(){v[1]=base;m[1][0]=delta;retorne v[1]+m[1][0];} inicio(){exibir(soma());retorne 0;}";
    compilar(glob);assert(p_emitir_x86(&p,b,sizeof b,&n,&e));
    compilar(glob);p.globais[2].n=0;falhar();
    compilar(glob);for(unsigned i=0;i<p.tamanho;i++)if(p.instrucoes[i].op==P_LER_GLOBAL){p.instrucoes[i].arg=32;break;}falhar();
    compilar(glob);p.total_globais=P_GLOBAIS_MAX;
    for(unsigned i=0;i<P_GLOBAIS_MAX;i++){p.globais[i].base=(uint8_t)i;p.globais[i].n=P_CELULAS;p.globais[i].flags=P_DEP_VETOR;p.global_colunas[i]=0;}
    falhar(); // 2048 células excedem página de dados privada
    compilar("registro item{inteiro n;real x;} item g;funcao item obter(){retorne g;} inicio(){item a;a.n=42;a.x=1.25;g=a;item b=obter();exibir(b.n);retorne 0;}");
    assert(p_emitir_x86(&p,b,sizeof b,&n,&e));
    puts("OK globais escalares/vetores/matrizes/registros, descritores, IDs e capacidade.");
    const char *rf="inteiro{0..100} g=42;funcao inteiro{1..12} mes(inteiro{1..12} n){retorne n;} funcao real{0.0..10.0} nota(real{0.0..10.0} n){retorne n;} inicio(){exibir(mes(7));exibir(nota(8.5));exibir(g);retorne 0;}";
    compilar(rf);assert(p_emitir_x86(&p,b,sizeof b,&n,&e));
    compilar(rf);p.refinamentos[0].min=100;p.refinamentos[0].max=0;falhar();
    compilar(rf);p.funcoes[0].refinamento_retorno=99;falhar();
    compilar(rf);for(unsigned i=0;i<p.tamanho;i++)if(p.instrucoes[i].op==P_GUARDA_REFINAMENTO){p.instrucoes[i].arg=99;break;}falhar();
    puts("OK refinamentos nativos escalares, argumentos, retorno e metadados inválidos.");
    const char *tx="funcao cadeia nome(cadeia a){retorne a;} inicio(){cadeia s=nome(\"Furya OS\");exibir(tamanho_texto(s));exibir(contem_texto(s,\"OS\"));exibir(s==\"Furya OS\");exibir(s!=\"outro\");retorne 0;}";
    compilar(tx);assert(p_emitir_x86(&p,b,sizeof b,&n,&e));
    compilar(tx);for(unsigned i=0;i<p.tamanho;i++)if(p.instrucoes[i].op==P_TEXTO_CONTEM){p.instrucoes[i].arg=1;break;}falhar();
    puts("OK literais P por valor e operações de texto sem alocação.");
    const char *din="funcao cadeia monta(inteiro n){retorne juntar(\"id \",inteiro_para_cadeia(n));} inicio(){cadeia a=monta(-42);cadeia b=juntar(a,\" ok\");exibir(b);exibir(tamanho_texto(b));retorne 0;}";
    compilar(din);assert(p_emitir_x86(&p,b,sizeof b,&n,&e));
    puts("OK arena P nativa e modelos de concatenação/conversão inteira.");
    const char *conv="inicio(){cadeia a=real_para_cadeia(-12.5);exibir(a);real x=cadeia_para_real(a);inteiro n=cadeia_para_inteiro(\" -2147483648 \");exibir(x);exibir(n);retorne 0;}";
    compilar(conv);assert(p_emitir_x86(&p,b,sizeof b,&n,&e));
    puts("OK conversões nativas cadeia/inteiro/real e modelo numérico compartilhado.");
    const char *uni="inicio(){cadeia a=aparar_texto(\"  ação café  \");exibir(maiusculo(a));exibir(tamanho_caracteres(a));exibir(comeca_com(a,\"ação\"));exibir(termina_com(a,\"café\"));exibir(trecho_texto(a,0,4));exibir(repetir_texto(\"ç\",3));retorne 0;}";
    compilar(uni);assert(p_emitir_x86(&p,b,sizeof b,&n,&e));
    puts("OK modelo Unicode seletivo, validação e operações PT-BR.");
    const char *part="inicio(){cadeia a=substituir_texto(\"a|a|c\",\"a\",\"ação\");exibir(a);exibir(contar_partes(a,\"|\"));exibir(parte_texto(a,\"|\",1));retorne 0;}";
    compilar(part);assert(p_emitir_x86(&p,b,sizeof b,&n,&e));
    puts("OK substituição, partes e separadores via modelo Assembly.");
    const char *tempo="inicio(){inteiro a=agora();esperar(30);inteiro b=agora();inteiro r=aleatorio();cadeia d=data_hora();exibir(b-a);exibir(r);exibir(d);retorne 0;}";
    compilar(tempo);assert(p_emitir_x86(&p,b,sizeof b,&n,&e));
    puts("OK serviços P nativos: PIT, espera cooperativa, aleatório e RTC.");
    const char *fs="inicio(){escrever_arquivo(\"teste.txt\",\"a\");exibir(arquivo_existe(\"teste.txt\"));exibir(ler_arquivo(\"teste.txt\"));exibir(anexar_arquivo(\"teste.txt\",\"b\"));exibir(tamanho_arquivo(\"teste.txt\"));exibir(ler_trecho_arquivo(\"teste.txt\",1,1));exibir(renomear_arquivo(\"teste.txt\",\"outro.txt\"));exibir(listar_arquivos());exibir(remover_arquivo(\"outro.txt\"));retorne 0;}";
    compilar(fs);assert(p_emitir_x86(&p,b,sizeof b,&n,&e));
    puts("OK serviços de arquivos privados no backend BRX2.");
    const char *ag="inicio(){inteiro v[3];inteiro m[2][2];v[1]=40;m[1][0]=2;exibir(v[1]+m[1][0]);retorne 0;}";
    compilar(ag);assert(p_emitir_x86(&p,b,sizeof b,&n,&e));
    compilar(ag);int achou=0;for(unsigned i=0;i<p.tamanho;i++)if(p.instrucoes[i].op==P_LER_VETOR){p.instrucoes[i].arg=0x4001;achou=1;break;}assert(achou);falhar();
    compilar(ag);achou=0;for(unsigned i=0;i<p.tamanho;i++)if(p.instrucoes[i].op==P_LER_MATRIZ){p.instrucoes[i].arg=0x00ff02;achou=1;break;}assert(achou);falhar();
    puts("OK vetor/matriz nativos, descritor e limites rejeitados.");
    compilar("inicio(){real x=1.25;exibir(x);retorne 0;}");
    assert(p_emitir_x86(&p,b,sizeof b,&n,&e));
    compilar("funcao real dobro(real x){retorne x*2;} inicio(){real x=dobro(1.25);exibir(x);exibir(raiz(4));retorne 0;}");
    assert(p_emitir_x86(&p,b,sizeof b,&n,&e));
    compilar("inicio(){exibir(quantidade_argumentos());exibir(argumento(0));exibir(ambiente(\"x\"));retorne 0;}");n=0;assert(p_emitir_x86(&p,b,sizeof b,&n,&e)&&n>0);
    puts("OK argumentos e ambiente privado no backend BRX2.");
    const p_unidade mods[]={{"/base.lp","funcao inteiro dobro(inteiro n){retorne n*2;}"},{"/main.lp","usar \"base.lp\";inicio(){exibir(dobro(21));retorne 0;}"}};
    assert(p_compilar_unidades(&p,mods,2,0,true,true));
    n=0;assert(p_emitir_x86(&p,b,sizeof b,&n,&e)&&n>0);
    p.instrucoes[p.entrada].unidade=255;falhar();
    puts("OK módulos P nativos, unidade de origem validada.");
    compilar("inteiro g=5;blood test puro{g=7;afirmar(g==7);}blood test restaura{afirmar(g==5);}inicio(){retorne 0;}");
    n=0;assert(p_emitir_x86(&p,b,sizeof b,&n,&e)&&n>0);
    p.testes[0].fim=p.testes[1].fim;falhar();
    puts("OK Blood test puro, metadados e fronteira de execução.");
    compilar("funcao inteiro t() efeitos relogio{retorne agora();}blood test mock{prover relogio=42;afirmar(t()==42);}inicio(){retorne 0;}");
    n=0;assert(p_emitir_x86(&p,b,sizeof b,&n,&e)&&n>0);
    for(unsigned i=0;i<p.tamanho;i++)if(p.instrucoes[i].op==P_PROVER){p.instrucoes[i].arg=3;falhar();break;}
    compilar("funcao inteiro t() efeitos io{inteiro n;ler(n);retorne n;}blood test mock{afirmar(t()==19);}inicio(){retorne 0;}");
    falhar();
    puts("OK provedores Blood e verificação transitiva; efeito sem mock recusado.");
    compilar("blood test externo{inteiro n;ler(n);}inicio(){retorne 0;}");
    falhar();
    compilar("inicio(){retorne 0;}");
    p.instrucoes[0].op=P_SALTO;p.instrucoes[0].arg=999999;falhar();
    p.instrucoes[0].op=P_DESCARTAR;p.instrucoes[0].arg=0;falhar();
    compilar("inicio(){retorne 0;}");
    memset(b,0xa5,sizeof b);n=777;assert(!p_emitir_x86(&p,b,2,&n,&e)&&n==777&&b[0]==0xa5);
    puts("OK backend nativo recusa cadeia dinâmica, salto/stack inválidos e limite de imagem sem publicar saída parcial.");
}
