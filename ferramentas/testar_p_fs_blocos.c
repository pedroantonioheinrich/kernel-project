#include "p_interno.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
size_t comprimento(const char *s){return strlen(s);}
void copiar_texto(char *d,const char *s,size_t cap){if(!cap)return;size_t n=strlen(s);if(n>=cap)n=cap-1;memcpy(d,s,n);d[n]=0;}
bool iguais_sem_caixa(const char *a,const char *b){return strcmp(a,b)==0;}
void brsh_escrever(const char *s){fputs(s,stdout);}
void brsh_linha(const char *s){puts(s);}
void brsh_numero(uint32_t n){printf("%u",n);}
void inteiro_texto(int32_t n,char *s){snprintf(s,12,"%d",n);}
static p_processo p;
int main(void){
    char s[512];const char *u="A\xc3\xa7" "B";
    assert(p_fs_texto_trecho(u,4,0,2,s,sizeof s)==1&&!strcmp(s,"A"));
    assert(p_fs_texto_trecho(u,4,1,2,s,sizeof s)==2&&!strcmp(s,"\xc3\xa7"));
    assert(p_fs_texto_trecho(u,4,2,2,s,sizeof s)==-22);
    assert(p_fs_texto_trecho(u,4,1,1,s,sizeof s)==-22);
    assert(p_fs_texto_trecho(u,4,3,511,s,sizeof s)==1&&!strcmp(s,"B"));
    assert(p_fs_texto_trecho(u,4,4,10,s,sizeof s)==0&&!s[0]);
    assert(p_fs_texto_trecho(u,4,1,0,s,sizeof s)==0&&!s[0]);
    assert(p_fs_texto_trecho(u,4,5,1,s,sizeof s)==-22);
    assert(p_fs_texto_trecho(u,4,0,512,s,sizeof s)==-22);
    assert(p_fs_texto_trecho("A\0B",3,0,1,s,sizeof s)==-22);
    assert(p_fs_texto_trecho("\xed\xa0\x80",3,0,3,s,sizeof s)==-22);
    assert(p_fs_texto_trecho("\xf0\x9f\x98\x80",4,0,4,s,sizeof s)==4);
    assert(p_compilar(&p.codigo,"blood test bloco{prover fs=\"abcdef\";afirmar(tamanho_arquivo(\"x\")==6);afirmar(ler_trecho_arquivo(\"x\",2,3)==\"cde\");}blood test sem{afirmar(tamanho_arquivo(\"x\")==-2);}inicio(){retorne 42;}"));
    p.pc=p.codigo.entrada;p.info.estado=PROG_EXECUTANDO;
    while(p.info.estado==PROG_EXECUTANDO)p_passo(&p);
    assert(p.info.estado==PROG_FINALIZADO&&p.info.retorno==42);
    p_diagnostico d;assert(!p_compilar_detalhado(&p.codigo,"funcao inteiro f() efeitos nenhum{retorne tamanho_arquivo(\"x\");}inicio(){}",&d,false)&&strstr(d.mensagem,"EFX001"));
    puts("OK P FS blocos: fronteiras UTF-8, limites de bytes, mocks e efeito fs.");
}
