#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "p_interno.h"
size_t comprimento(const char *s){return strlen(s);}
void copiar_texto(char *d,const char *s,size_t cap){if(!cap)return;size_t n=strlen(s);if(n>=cap)n=cap-1;memcpy(d,s,n);d[n]=0;}
bool iguais_sem_caixa(const char *a,const char *b){return strcmp(a,b)==0;}
void brsh_escrever(const char *s){fputs(s,stdout);}
void brsh_linha(const char *s){puts(s);}
void brsh_numero(uint32_t n){printf("%u",n);}
void inteiro_texto(int32_t n,char *s){snprintf(s,12,"%d",n);}
#include "ipc.h"
static p_processo a,b;
static void iniciar(p_processo *p,const char *fonte,unsigned slot,uint32_t pid){
    memset(p,0,sizeof *p);assert(p_compilar(&p->codigo,fonte));p->pc=p->codigo.entrada;
    p->info.pid=pid;p->info.estado=PROG_EXECUTANDO;p_ipc_preparar(p,slot);
}
static void rodar(p_processo *p,int retorno){while(p->info.estado==PROG_EXECUTANDO)p_passo(p);assert(p->info.estado==PROG_FINALIZADO&&p->info.retorno==retorno);}
int main(void){
    iniciar(&a,"inicio(){se(ipc_publicar(\"p_teste\")!=0){retorne 1;}inteiro id=ipc_localizar(\"p_teste\");se(id<=0){retorne 2;}para(inteiro i=0;i<8;i++){se(ipc_enviar(id,\"x\")!=1){retorne 3;}}se(ipc_enviar(id,\"x\")!=-11){retorne 4;}para(inteiro i=0;i<8;i++){se(ipc_receber()!=\"x\"){retorne 5;}}se(ipc_receber()!=\"\"||ipc_status()!=-11){retorne 6;}ipc_enviar_hex(id,\"4f4b002a\");se(ipc_receber_hex()!=\"4f4b002a\"||ipc_status()!=4||ipc_origem()!=id){retorne 7;}ipc_enviar_hex(id,\"00\");se(ipc_receber()!=\"\"||ipc_status()!=-22){retorne 8;}se(ipc_enviar_hex(id,\"z1\")!=-22){retorne 9;}retorne 42;}",0,1);
    rodar(&a,42);assert(ipc_localizar("p_teste",7)==-2);
    iniciar(&a,"inicio(){ipc_publicar(\"p_rec\");cadeia s=ipc_receber();enquanto(ipc_status()==-11){esperar(10);s=ipc_receber();}se(s==\"ola\"){ipc_enviar(ipc_origem(),\"ok\");retorne 42;}retorne 1;}",0,2);
    iniciar(&b,"inicio(){ipc_publicar(\"p_env\");inteiro id=ipc_localizar(\"p_rec\");enquanto(id<0){esperar(10);id=ipc_localizar(\"p_rec\");}ipc_enviar(id,\"ola\");cadeia s=ipc_receber();enquanto(ipc_status()==-11){esperar(10);s=ipc_receber();}se(s==\"ok\"){retorne 42;}retorne 2;}",1,3);
    unsigned passos=0;while((a.info.estado==PROG_EXECUTANDO||b.info.estado==PROG_EXECUTANDO)&&passos++<20000){
        if(a.info.estado==PROG_EXECUTANDO)p_passo(&a);
        if(b.info.estado==PROG_EXECUTANDO)p_passo(&b);
    }
    assert(a.info.estado==PROG_FINALIZADO&&b.info.estado==PROG_FINALIZADO&&a.info.retorno==42&&b.info.retorno==42);
    assert(ipc_localizar("p_rec",5)==-2&&ipc_localizar("p_env",5)==-2);
    assert(ipc_publicar(0,100,"nativo",6)==0);
    iniciar(&a,"inicio(){ipc_publicar(\"p_misto\");inteiro id=ipc_localizar(\"nativo\");ipc_enviar(id,\"OI\");cadeia s=ipc_receber_hex();enquanto(ipc_status()==-11){esperar(10);s=ipc_receber_hex();}se(s==\"4f4b002a\"&&ipc_origem()==id){retorne 42;}retorne 1;}",0,4);
    while(ipc_pendentes(0)==0&&a.info.estado==PROG_EXECUTANDO)p_passo(&a);
    uint8_t dados[128];uint32_t origem;assert(ipc_receber(0,dados,sizeof dados,&origem)==2&&dados[0]=='O'&&dados[1]=='I'&&origem==(IPC_PID_P_BASE|4));
    uint8_t raw[]={0x4f,0x4b,0,0x2a};assert(ipc_enviar(0,origem,raw,sizeof raw)==4);
    rodar(&a,42);assert(ipc_localizar("p_misto",7)==-2);assert(ipc_fechar(0)==0);
    iniciar(&a,"blood test isolado{afirmar(ipc_publicar(\"nao\")==-13);afirmar(ipc_localizar(\"nativo\")==-13);afirmar(ipc_receber()==\"\"&&ipc_status()==-13);}inicio(){retorne 42;}",0,5);rodar(&a,42);assert(ipc_localizar("nao",3)==-2);
    p_diagnostico d;assert(!p_compilar_detalhado(&a.codigo,"funcao inteiro f() efeitos nenhum{retorne ipc_publicar(\"x\");}inicio(){}",&d,false)&&strstr(d.mensagem,"EFX001")&&strstr(d.mensagem,"ipc"));
    puts("OK P IPC: FIFO, limite, texto/hex binário, P↔P, P↔nativo, efeito, isolamento e limpeza.");
}
