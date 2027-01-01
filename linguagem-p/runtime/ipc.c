#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "abi.h"
#include "lp_gc.h"
extern int furya_lp_em_teste(void);
static int status;
static uint32_t origem;
static int salvar(int r){status=r;return r;}
static int hex(char c){
    if(c>='0'&&c<='9')return c-'0';
    if(c>='a'&&c<='f')return c-'a'+10;
    if(c>='A'&&c<='F')return c-'A'+10;
    return -1;
}
static bool texto_seguro(const uint8_t *s,unsigned n){
    for(unsigned i=0;i<n;){
        unsigned c=s[i++];if(c<128){if(c<32&&c!='\n'&&c!='\r'&&c!='\t')return false;if(c==127)return false;continue;}
        unsigned k=c>=0xc2&&c<=0xdf?1:c>=0xe0&&c<=0xef?2:c>=0xf0&&c<=0xf4?3:0;
        if(!k||k>n-i)return false;
        unsigned b=s[i];if((c==0xe0&&b<0xa0)||(c==0xed&&b>=0xa0)||(c==0xf0&&b<0x90)||(c==0xf4&&b>=0x90))return false;
        while(k--)if((s[i++]&0xc0)!=0x80)return false;
    }
    return true;
}
int lp_ipc_publicar(const char *nome){
    if(furya_lp_em_teste())return salvar(-13);
    if(!nome)return salvar(-22);
    return salvar(ipc_publicar(nome,(uint32_t)strlen(nome)));
}
int lp_ipc_localizar(const char *nome){
    if(furya_lp_em_teste())return salvar(-13);
    if(!nome)return salvar(-22);
    return salvar(ipc_localizar(nome,(uint32_t)strlen(nome)));
}
int lp_ipc_enviar(int pid,const char *texto){
    if(furya_lp_em_teste())return salvar(-13);
    if(pid<=0||!texto)return salvar(-22);
    unsigned n=(unsigned)strlen(texto);
    if(!n||n>SISTEMA_IPC_MENSAGEM_MAX||!texto_seguro((const uint8_t*)texto,n))return salvar(-22);
    return salvar(ipc_enviar((uint32_t)pid,texto,n));
}
int lp_ipc_enviar_hex(int pid,const char *texto){
    if(furya_lp_em_teste())return salvar(-13);
    if(pid<=0||!texto)return salvar(-22);
    unsigned n=(unsigned)strlen(texto);
    if(!n||(n&1)||n>SISTEMA_IPC_MENSAGEM_MAX*2)return salvar(-22);
    uint8_t b[SISTEMA_IPC_MENSAGEM_MAX];
    for(unsigned i=0;i<n/2;i++){int x=hex(texto[2*i]),y=hex(texto[2*i+1]);if(x<0||y<0)return salvar(-22);b[i]=(uint8_t)(x*16+y);}
    return salvar(ipc_enviar((uint32_t)pid,b,n/2));
}
static char *receber(bool em_hex){
    uint8_t b[SISTEMA_IPC_MENSAGEM_MAX];uint32_t pid=0;char s[2*SISTEMA_IPC_MENSAGEM_MAX+1]="";
    int32_t n=furya_lp_em_teste()?-13:ipc_receber(b,sizeof b,&pid);origem=0;status=n;
    if(n>0){
        if((unsigned)n>sizeof b)status=-22;
        else if(em_hex){
            static const char dig[]="0123456789abcdef";
            for(unsigned i=0;i<(unsigned)n;i++){s[2*i]=dig[b[i]>>4];s[2*i+1]=dig[b[i]&15];}
            s[2*(unsigned)n]=0;origem=pid;
        }else if(texto_seguro(b,(unsigned)n)){memcpy(s,b,(unsigned)n);s[n]=0;origem=pid;}
        else status=-22;
    }
    char *r=lp_gc_duplicar_texto(s);if(!r){printf("P IPC: memoria insuficiente.\n");sistema_sair(1);}return r;
}
char *lp_ipc_receber(void){return receber(false);}
char *lp_ipc_receber_hex(void){return receber(true);}
int lp_ipc_status(void){return status;}
int lp_ipc_origem(void){return (int)origem;}
int lp_ipc_fechar(void){return salvar(furya_lp_em_teste()?-13:ipc_fechar());}
void furya_lp_ipc_resetar(void){status=0;origem=0;}
