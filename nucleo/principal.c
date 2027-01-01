#include "tema.h"
#include "comum.h"
#include "identidade.h"
#include "multiboot.h"
#include "video.h"
#include "arquitetura.h"
#include "entrada.h"
#include "memoria.h"
#include "tarefas.h"
#include "area_trabalho.h"
#include "brsh.h"
#include "aplicativos.h"
#include "arquivos.h"
#include "programas.h"
#include "paginacao.h"
#include "nativos.h"
#include "rede.h"
#include "driver.h"
#include "fpu.h"
#include "navegador.h"
#include "introducao.h"
static void tarefa_monitor(void){for(;;){monitor_atualizar();ceder();}}
static volatile uint32_t pulsos_auxiliares;
static void tarefa_auxiliar(void){uint32_t ultimo=0;for(;;){uint32_t t=relogio_pulsos();if(t!=ultimo){pulsos_auxiliares++;ultimo=t;}ceder();}}
void nucleo_principal(uint32_t magia,uint32_t endereco){
    serial_iniciar();serial_linha(SISTEMA_NOME " | inicialização");serial_linha("NÚCLEO: iniciando");
    if(magia!=0x2badb002u||!endereco){serial_linha("ERRO: Multiboot inválido");for(;;)__asm__ volatile("cli;hlt");}
    const informacao_multiboot *mb=(const informacao_multiboot*)(uintptr_t)endereco;
    memoria_iniciar(mb);
    if(!memoria_autoteste()){serial_linha("ERRO: heap");for(;;)__asm__ volatile("cli;hlt");}
    serial_linha("MEMÓRIA: autoteste OK");
    if(!video_iniciar(mb)){serial_linha("ERRO: modo gráfico RGB 32 bits indisponível. Use make executar.");for(;;)__asm__ volatile("cli;hlt");}
    serial_texto("VÍDEO: ");serial_numero(video_largura());serial_char('x');serial_numero(video_altura());serial_char('\n');
    introducao_etapa(1,"Vídeo gráfico inicializado.");
    if(!paginacao_iniciar(mb)){serial_linha("ERRO: paginação");for(;;)__asm__ volatile("cli;hlt");}
    gdt_usuario_iniciar();serial_linha("PROTEÇÃO: paginação e TSS ativos");introducao_etapa(2,"Memória protegida e processos isolados.");
    interrupcoes_iniciar();fpu_iniciar();entrada_iniciar(video_largura(),video_altura());
    serial_linha(mouse_ativo()?"MOUSE: PS/2 ativo":"MOUSE: indisponível; use teclado");introducao_etapa(3,"Processador e dispositivos de entrada prontos.");
    tarefas_iniciar();
    if(!tarefa_criar("Coleta do monitor",tarefa_monitor)||!tarefa_criar("Serviço de tempo",tarefa_auxiliar)){serial_linha("ERRO: tarefas");for(;;)__asm__ volatile("cli;hlt");}
    arquivos_iniciar();tema_carregar();teclado_carregar();aplicativos_iniciar();area_iniciar();brsh_iniciar();drivers_iniciar();rede_iniciar();
    introducao_etapa(4,"Volumes, desktop e serviços inicializados.");
    interrupcoes_ativar();uint16_t primeira=introducao_final();serial_linha("SISTEMA: pronto");
    if(primeira&&primeira!=10&&primeira!=TECLA_ESC)area_tecla(primeira);
    for(;;){
        uint16_t t;while((t=teclado_ler())!=0)area_tecla(t);
        brsh_atualizar();drivers_atualizar();rede_atualizar();navegador_atualizar();programas_atualizar();nativos_executar();ceder();area_atualizar();__asm__ volatile("hlt":::"memory");
    }
}
