#include "console_usuario.h"
#include "brsh.h"
#include "area_trabalho.h"
#include "entrada.h"

enum {CONSOLE_LIVRE,CONSOLE_EDITANDO,CONSOLE_PRONTO,CONSOLE_CANCELADO};
static struct {unsigned estado,tipo,n;uint32_t dono;char texto[CONSOLE_MAX+1];} console;
static void limpar(void){memset(&console,0,sizeof console);area_sujar();}
static bool proprio(unsigned tipo,uint32_t dono){return console.estado!=CONSOLE_LIVRE&&console.tipo==tipo&&console.dono==dono;}
int32_t console_usuario_abrir(unsigned tipo,uint32_t dono){
    if(tipo!=CONSOLE_DONO_NATIVO&&tipo!=CONSOLE_DONO_P)return -22;
    if(console.estado!=CONSOLE_LIVRE||!brsh_console_disponivel())return -16;
    limpar();console.estado=CONSOLE_EDITANDO;console.tipo=tipo;console.dono=dono;return 0;
}
int32_t console_usuario_status(unsigned tipo,uint32_t dono){
    if(!proprio(tipo,dono))return -13;
    if(console.estado==CONSOLE_EDITANDO)return -11;
    if(console.estado==CONSOLE_CANCELADO)return -125;
    return (int32_t)console.n;
}
int32_t console_usuario_ler(unsigned tipo,uint32_t dono,char *buf,unsigned cap){
    int32_t n=console_usuario_status(tipo,dono);
    if(n==-125){limpar();return n;}
    if(n<0)return n;
    if(!buf||cap<(unsigned)n+1||cap>CONSOLE_MAX+1)return -34;
    memcpy(buf,console.texto,(unsigned)n+1);limpar();return n;
}
bool console_usuario_liberar(unsigned tipo,uint32_t dono){
    if(!proprio(tipo,dono))return false;
    limpar();return true;
}
const char *console_usuario_edicao(void){return console.estado==CONSOLE_EDITANDO?console.texto:0;}
void console_usuario_cancelar(void){
    if(console.estado==CONSOLE_EDITANDO){
        memset(console.texto,0,sizeof console.texto);console.n=0;console.estado=CONSOLE_CANCELADO;
        brsh_linha("[Entrada cancelada]");area_sujar();
    }
}
bool console_usuario_tecla(uint16_t t){
    if(console.estado!=CONSOLE_EDITANDO)return false;
    if(t==TECLA_ESC||t==TECLA_CTRL_C)console_usuario_cancelar();
    else if(t==10||t==13){console.estado=CONSOLE_PRONTO;brsh_linha("[Entrada entregue ao aplicativo]");}
    else if(t==8&&console.n)console.texto[--console.n]=0;
    else if(t==TECLA_CTRL_U){console.n=0;console.texto[0]=0;}
    else if(t>=32&&t<256&&console.n<CONSOLE_MAX){console.texto[console.n++]=(char)t;console.texto[console.n]=0;}
    area_sujar();return true;
}
