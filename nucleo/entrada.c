#include "entrada.h"
#include "arquitetura.h"
#include "arquivos.h"
#include "aplicativos.h"
static volatile uint16_t fila[128];static volatile uint8_t inicio,fim;
static bool shift_e,shift_d,ctrl_e,ctrl_d,alt_e,caps,extendido,abnt;
static uint8_t pacote[4],pos_pacote,acento;
static unsigned tamanho_pacote=3;
static volatile int roda;
static volatile int mouse_x,mouse_y;
static volatile bool mouse_botao,mouse_ok;
static volatile uint32_t versao;
#define MOUSE_EVENTOS MOUSE_BORDAS_MAX
typedef struct {int x,y;bool esquerdo;uint32_t versao,pulso;} evento_mouse_fila;
static evento_mouse_fila eventos_mouse[MOUSE_EVENTOS];
static volatile unsigned mouse_evento_ini,mouse_evento_fim;
static int max_x,max_y;
static const uint8_t normal[128]={
 [2]='1',[3]='2',[4]='3',[5]='4',[6]='5',[7]='6',[8]='7',[9]='8',[10]='9',[11]='0',[12]='-',[13]='=',[14]=8,[15]=9,
 [16]='q',[17]='w',[18]='e',[19]='r',[20]='t',[21]='y',[22]='u',[23]='i',[24]='o',[25]='p',[26]='[',[27]=']',[28]=10,
 [30]='a',[31]='s',[32]='d',[33]='f',[34]='g',[35]='h',[36]='j',[37]='k',[38]='l',[39]=';',[40]='\'',[41]='`',[43]='\\',
 [44]='z',[45]='x',[46]='c',[47]='v',[48]='b',[49]='n',[50]='m',[51]=',',[52]='.',[53]='/',[55]='*',[57]=' ',[74]='-',[78]='+'
};
static const uint8_t shifted[128]={[2]='!',[3]='@',[4]='#',[5]='$',[6]='%',[7]='^',[8]='&',[9]='*',[10]='(',[11]=')',[12]='_',[13]='+',[26]='{',[27]='}',[39]=':',[40]='"',[41]='~',[43]='|',[51]='<',[52]='>',[53]='?'};
static void enfileirar(uint16_t t){uint8_t n=(uint8_t)((fim+1)&127);if(n!=inicio){fila[fim]=t;fim=n;}}
static uint8_t compor(uint8_t a,uint8_t c){
    const char *vogais="aeiouAEIOU";const uint8_t agudo[]={225,233,237,243,250,193,201,205,211,218};
    const uint8_t grave[]={224,232,236,242,249,192,200,204,210,217};
    const uint8_t circ[]={226,234,238,244,251,194,202,206,212,219};
    const uint8_t til[]={227,0,0,245,0,195,0,0,213,0};
    for(unsigned i=0;vogais[i];i++)if((uint8_t)vogais[i]==c){if(a==1)return agudo[i];if(a==2)return grave[i];if(a==3)return circ[i];return til[i];}
    return 0;
}
static void tecla(uint8_t c){
    if(c==0xe0){extendido=true;return;}if(c==0xe1){extendido=false;return;}
    bool soltou=(c&0x80)!=0;c&=0x7f;
    if(extendido){extendido=false;if(c==29){ctrl_d=!soltou;return;}if(!soltou){if(c==0x5b||c==0x5c)enfileirar(TECLA_MENU);else if(c==0x48&&alt_e&&(ctrl_e||ctrl_d))enfileirar(TECLA_ENCAIXAR_MAX);else if(c==0x48)enfileirar((shift_e||shift_d)?TECLA_SHIFT_CIMA:TECLA_CIMA);else if(c==0x50&&alt_e&&(ctrl_e||ctrl_d))enfileirar(TECLA_ENCAIXAR_RESTAURAR);else if(c==0x50)enfileirar((shift_e||shift_d)?TECLA_SHIFT_BAIXO:TECLA_BAIXO);else if(c==0x4b&&alt_e&&(ctrl_e||ctrl_d))enfileirar(TECLA_ENCAIXAR_ESQ);else if(c==0x4b)enfileirar((shift_e||shift_d)?TECLA_SHIFT_ESQUERDA:TECLA_ESQUERDA);else if(c==0x4d&&alt_e&&(ctrl_e||ctrl_d))enfileirar(TECLA_ENCAIXAR_DIR);else if(c==0x4d)enfileirar((shift_e||shift_d)?TECLA_SHIFT_DIREITA:TECLA_DIREITA);else if(c==0x53)enfileirar(TECLA_DELETE);else if(c==0x49)enfileirar((ctrl_e||ctrl_d)?TECLA_CTRL_PGUP:TECLA_PGUP);else if(c==0x51)enfileirar((ctrl_e||ctrl_d)?TECLA_CTRL_PGDN:TECLA_PGDN);else if(c==0x47)enfileirar((shift_e||shift_d)?TECLA_SHIFT_HOME:TECLA_HOME);else if(c==0x4f)enfileirar((shift_e||shift_d)?TECLA_SHIFT_END:TECLA_END);else if(c==0x1c)enfileirar(10);}return;}
    if(c==56){alt_e=!soltou;return;}if(c==29){ctrl_e=!soltou;return;}if(c==42){shift_e=!soltou;return;}if(c==54){shift_d=!soltou;return;}if(soltou)return;
    if(alt_e&&!(ctrl_e||ctrl_d)){if(c==15){enfileirar(TECLA_ALT_TAB);return;}if(c==62){enfileirar(TECLA_ALT_F4);return;}}
    if(c==1){enfileirar((ctrl_e||ctrl_d)?TECLA_MENU:TECLA_ESC);return;}if(c==58){caps=!caps;return;}if(c>=59&&c<=68){enfileirar(TECLA_F1+c-59);return;}if(c==87||c==88){enfileirar(c==87?TECLA_F11:TECLA_F12);return;}
    bool shift=shift_e||shift_d;uint8_t k=normal[c];
    if(ctrl_e||ctrl_d){
        switch(k){case '/':enfileirar(TECLA_CTRL_BARRA);break;case '=':enfileirar(TECLA_CTRL_MAIS);break;case '-':enfileirar(TECLA_CTRL_MENOS);break;case '0':enfileirar(TECLA_CTRL_ZERO);break;case 'n':enfileirar(TECLA_CTRL_N);break;case 'a':enfileirar(TECLA_CTRL_A);break;case 'd':enfileirar(shift?TECLA_CTRL_SHIFT_D:TECLA_CTRL_D);break;case '`':enfileirar(TECLA_CTRL_GRAVE);break;case 'e':enfileirar(TECLA_CTRL_E);break;case 'u':enfileirar(TECLA_CTRL_U);break;case 'c':enfileirar(shift?TECLA_CTRL_SHIFT_C:TECLA_CTRL_C);break;case 's':enfileirar(TECLA_CTRL_S);break;case 'f':enfileirar(shift?TECLA_CTRL_SHIFT_F:TECLA_CTRL_F);break;case 'z':enfileirar(TECLA_CTRL_Z);break;case 'y':enfileirar(TECLA_CTRL_Y);break;case 'b':enfileirar(shift?TECLA_CTRL_SHIFT_B:TECLA_CTRL_B);break;case 'w':enfileirar(TECLA_CTRL_W);break;case 9:enfileirar(TECLA_CTRL_TAB);break;case 'j':enfileirar(TECLA_CTRL_J);break;case ' ':enfileirar(TECLA_CTRL_ESPACO);break;case 't':enfileirar(shift?TECLA_CTRL_SHIFT_T:TECLA_CTRL_T);break;case 'l':enfileirar(TECLA_CTRL_L);break;case 'k':enfileirar(TECLA_CTRL_K);break;case 'r':enfileirar(shift?TECLA_CTRL_SHIFT_R:TECLA_CTRL_R);break;case 'x':enfileirar(TECLA_CTRL_X);break;case 'v':enfileirar(shift?TECLA_CTRL_SHIFT_V:TECLA_CTRL_V);break;case 'g':enfileirar(shift?TECLA_CTRL_SHIFT_G:TECLA_CTRL_G);break;case 'i':enfileirar(shift?TECLA_CTRL_SHIFT_I:TECLA_CTRL_I);break;case 'h':enfileirar(TECLA_CTRL_H);break;case 'o':if(shift)enfileirar(TECLA_CTRL_SHIFT_O);break;case 'p':enfileirar(shift?TECLA_CTRL_SHIFT_P:TECLA_CTRL_P);break;case 10:enfileirar(TECLA_CTRL_ENTER);break;default:break;}return;
    }
    if(k>='a'&&k<='z'){if(shift^caps)k-=32;}
    else if(shift&&shifted[c])k=shifted[c];
    if(abnt){
        if(c==39)k=shift^caps?199:231;
        if(c==26){acento=shift?2:1;return;}if(c==40){acento=shift?3:4;return;}
        if(c==27)k=shift?'{':'[';
        if(c==43)k=shift?'}':']';
        if(c==41)k=shift?'"':'\'';
        if(c==86)k=shift?'|':'\\';
        if(c==115)k=shift?'?':'/';
        if(c==53)k=shift?':':';';
    }
    if(acento&&k>=32){uint8_t resultado=compor(acento,k);if(resultado)k=resultado;else enfileirar(acento==1?180:acento==2?'`':acento==3?'^':'~');acento=0;}
    if(k==9&&shift)enfileirar(TECLA_SHIFT_TAB);else if(k)enfileirar(k);
}
static bool aguardar_escrita(void){for(unsigned i=0;i<100000;i++)if(!(porta_ler(0x64)&2))return true;return false;}
static bool aguardar_leitura(void){for(unsigned i=0;i<100000;i++)if(porta_ler(0x64)&1)return true;return false;}
static bool comando(uint8_t c){if(!aguardar_escrita())return false;porta_escrever(0x64,c);return true;}
static bool dado(uint8_t c){if(!aguardar_escrita())return false;porta_escrever(0x60,c);return true;}
static bool mouse_comando(uint8_t c){if(!comando(0xd4)||!dado(c)||!aguardar_leitura())return false;return porta_ler(0x60)==0xfa;}
/* IntelliMouse: F3 200, F3 100, F3 80 e F2. Se a detecção
 * não for confirmada, reiniciar o mouse para voltar aos pacotes de 3 bytes. */
static bool mouse_detectar_roda(void){
    if(!mouse_comando(0xf3)||!mouse_comando(200)||!mouse_comando(0xf3)||!mouse_comando(100)||
       !mouse_comando(0xf3)||!mouse_comando(80)||!mouse_comando(0xf2)||!aguardar_leitura())return false;
    uint8_t id=porta_ler(0x60);
    if(id==3||id==4){tamanho_pacote=4;return true;}
    return false;
}
static bool mouse_padrao(void){
    if(!mouse_comando(0xff)||!aguardar_leitura()||porta_ler(0x60)!=0xaa||
       !aguardar_leitura()||porta_ler(0x60)!=0)return false;
    tamanho_pacote=3;return true;
}
void entrada_iniciar(int l,int a){
    max_x=l-1;max_y=a-1;mouse_x=l/2;mouse_y=a/2;abnt=false;
    for(unsigned i=0;i<64&&(porta_ler(0x64)&1);i++)porta_ler(0x60);
    if(!comando(0xa8)||!comando(0x20)||!aguardar_leitura())return;
    uint8_t config=porta_ler(0x60);config|=0x03;config&=(uint8_t)~0x30;
    if(!comando(0x60)||!dado(config))return;
    comando(0xae);
    mouse_ok=mouse_comando(0xf6);
    if(mouse_ok){
        if(mouse_detectar_roda())serial_linha("MOUSE: roda PS/2 ativa");
        else mouse_ok=mouse_padrao();
        if(mouse_ok)mouse_ok=mouse_comando(0xf4);
    }
}
static void mouse_byte(uint8_t c){
    if(!pos_pacote&&!(c&8))return;
    pacote[pos_pacote++]=c;if(pos_pacote<tamanho_pacote)return;pos_pacote=0;
    /* PS/2 delta de nove bits: sinais ficam no primeiro byte, não no
       bit 7 do deslocamento. Overflow invalida apenas o eixo afetado. */
    if(!(pacote[0]&0x40))mouse_x+=(int)pacote[1]-((pacote[0]&0x10)?256:0);
    if(!(pacote[0]&0x80))mouse_y-=(int)pacote[2]-((pacote[0]&0x20)?256:0);
    if(mouse_x<0)mouse_x=0;
    if(mouse_y<0)mouse_y=0;
    if(mouse_x>max_x)mouse_x=max_x;
    if(mouse_y>max_y)mouse_y=max_y;
    bool pressionado=(pacote[0]&1)!=0;
    if(pressionado!=mouse_botao){
        unsigned proximo=(mouse_evento_fim+1u)%MOUSE_EVENTOS;
        /* Saturação excepcional: conserva as 127 bordas mais recentes
           em vez de perder toda a fila. O estado vivo reconcilia o botão. */
        if(proximo==mouse_evento_ini)mouse_evento_ini=(mouse_evento_ini+1u)%MOUSE_EVENTOS;
        eventos_mouse[mouse_evento_fim]=(evento_mouse_fila){mouse_x,mouse_y,pressionado,versao+1u,relogio_pulsos()};
        mouse_evento_fim=proximo;
    }
    mouse_botao=pressionado;
    if(tamanho_pacote==4){
        int delta=(int)(pacote[3]&15u);if(delta&8)delta-=16;
        int novo=roda+delta;roda=novo>32?32:novo< -32?-32:novo;
    }
    versao++;
}
void entrada_tratar_byte(void){uint8_t status=porta_ler(0x64);if(!(status&1))return;uint8_t c=porta_ler(0x60);if(status&0x20)mouse_byte(c);else tecla(c);}
uint16_t teclado_ler(void){uint32_t f=suspender_interrupcoes();uint16_t t=0;if(inicio!=fim){t=fila[inicio];inicio=(uint8_t)((inicio+1)&127);}restaurar_interrupcoes(f);return t;}
void teclado_layout(bool b){uint32_t f=suspender_interrupcoes();abnt=b;acento=0;restaurar_interrupcoes(f);}
bool teclado_abnt(void){return abnt;}
bool mouse_ativo(void){return mouse_ok;}
unsigned mouse_coletar(borda_mouse bordas[MOUSE_BORDAS_MAX],estado_mouse *vivo,uint32_t *pulso){
    uint32_t f=suspender_interrupcoes();unsigned n=0;
    while(mouse_evento_ini!=mouse_evento_fim){
        evento_mouse_fila e=eventos_mouse[mouse_evento_ini];
        mouse_evento_ini=(mouse_evento_ini+1u)%MOUSE_EVENTOS;
        bordas[n++]=(borda_mouse){{e.x,e.y,e.esquerdo,mouse_ok,e.versao,0},e.pulso};
    }
    *vivo=(estado_mouse){mouse_x,mouse_y,mouse_botao,mouse_ok,versao,roda};
    roda=0;*pulso=relogio_pulsos();restaurar_interrupcoes(f);return n;
}
void mouse_posicao(int *x,int *y){
    uint32_t f=suspender_interrupcoes();*x=mouse_x;*y=mouse_y;restaurar_interrupcoes(f);
}

/* Preferência virtual explícita, sem acessar configurações do computador. */
static const char teclado_config[]="/furya-teclado.txt";
static int teclado_preferencia(const entrada_arquivo *e){
    if(!e||e->tipo!=1||comprimento(e->dados)!=e->tamanho)return -1;
    if(e->tamanho==2&&!strcmp(e->dados,"us"))return 0;
    if(e->tamanho==5&&!strcmp(e->dados,"abnt2"))return 1;
    return -1;
}
void teclado_carregar(void){
    int i=teclado_preferencia(arquivos_obter(teclado_config));
    if(i>=0)teclado_layout(i!=0);
}
int teclado_configurar(bool brasileiro){
    teclado_layout(brasileiro);
    const entrada_arquivo *e=arquivos_obter(teclado_config);
    if((e&&teclado_preferencia(e)<0)||!editor_pode_mover(0,teclado_config))return 1;
    const char *s=brasileiro?"abnt2":"us";
    if(!arquivos_gravar(teclado_config,s,comprimento(s)))return 1;
    editor_atualizar_mudanca(0,teclado_config);
    return arquivos_persistentes()?2:1;
}
