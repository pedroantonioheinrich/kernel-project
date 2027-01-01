#ifndef ABI_USUARIO_H
#define ABI_USUARIO_H
#include <stdint.h>
static inline int32_t sistema_chamada3(uint32_t n,uint32_t a,uint32_t b,uint32_t c){
    int32_t retorno;
    __asm__ volatile("int $0x80":"=a"(retorno):"0"(n),"b"(a),"c"(b),"d"(c):"memory","cc");
    return retorno;
}
static inline int32_t sistema_chamada(uint32_t n,uint32_t a,uint32_t b){return sistema_chamada3(n,a,b,0);}
static inline int32_t sistema_ler_arquivo(const char *nome,char *buf,uint32_t n){return sistema_chamada3(5,(uint32_t)(uintptr_t)nome,(uint32_t)(uintptr_t)buf,n);}
static inline int32_t sistema_gravar_arquivo(const char *nome,const char *buf,uint32_t n){return sistema_chamada3(6,(uint32_t)(uintptr_t)nome,(uint32_t)(uintptr_t)buf,n);}
static inline int32_t sistema_escrever(const char *texto,uint32_t n){return sistema_chamada(1,(uint32_t)(uintptr_t)texto,n);}
static inline uint32_t sistema_pid(void){return (uint32_t)sistema_chamada(3,0,0);}
static inline uint32_t sistema_tempo(void){return (uint32_t)sistema_chamada(4,0,0);}
static inline void sistema_ceder(void){(void)sistema_chamada(2,0,0);}
enum {GRAF_CIMA=256,GRAF_BAIXO,GRAF_ESQ,GRAF_DIR,GRAF_ESC=265};
static inline int32_t grafico_abrir(void){return sistema_chamada(7,0,0);}
static inline uint32_t grafico_pos(unsigned x,unsigned y){return (x&65535u)|((y&65535u)<<16);}
static inline int32_t grafico_retangulo(unsigned x,unsigned y,unsigned l,unsigned a,uint32_t cor){return sistema_chamada3(8,grafico_pos(x,y),grafico_pos(l,a),cor);}
static inline int32_t grafico_apresentar(void){return sistema_chamada(9,0,0);}
static inline int32_t grafico_tecla(void){return sistema_chamada(10,0,0);}
static inline int32_t grafico_texto(unsigned x,unsigned y,uint32_t cor,const char *s,uint32_t n){
    uint32_t req[4]={grafico_pos(x,y),cor,(uint32_t)(uintptr_t)s,n};
    return sistema_chamada(11,(uint32_t)(uintptr_t)req,0);
}
static inline int32_t grafico_clique(void){return sistema_chamada(77,0,0);}
/* 0 solto/fora/foco perdido; >0 geração*2^24 + 1 + x + y*65536. */
static inline int32_t grafico_ponteiro(void){return sistema_chamada(89,0,0);}
static inline int32_t grafico_fechar(void){return sistema_chamada(78,0,0);}
static inline int32_t grafico_linha(unsigned x,unsigned y,unsigned fx,unsigned fy,uint32_t cor){
    if(x>=320||fx>=320||y>=200||fy>=200||cor>0xffffffu)return -22;
    return sistema_chamada3(79,grafico_pos(x,y),grafico_pos(fx,fy),cor);
}
static inline int32_t grafico_circulo(unsigned x,unsigned y,unsigned r,uint32_t cor){
    if(x>=320||y>=200||r>320||cor>0xffffffu)return -22;
    return sistema_chamada3(80,grafico_pos(x,y),r,cor);
}
#define grafico_texto_literal(x,y,c,s) grafico_texto((x),(y),(c),(s),sizeof(s)-1)
static inline void sistema_dormir(uint32_t pulsos){(void)sistema_chamada(12,pulsos,0);}
static inline int32_t sistema_alocar_paginas(uint32_t n){return sistema_chamada(13,n,0);}
static inline int32_t sistema_liberar_paginas(uint32_t e,uint32_t n){return sistema_chamada(14,e,n);}
/* Socket de laboratório: um pedido de até 1024 bytes, leitura até 256. */
#define SISTEMA_SOCKET_PEDIDO_MAX 1024u
#define SISTEMA_SOCKET_LEITURA_MAX 256u
static inline int32_t socket_abrir(void){return sistema_chamada(15,0,0);}
static inline int32_t socket_estado(int32_t d){return sistema_chamada(16,(uint32_t)d,0);}
static inline int32_t socket_enviar(int32_t d,const void *buf,uint32_t n){return sistema_chamada3(17,(uint32_t)d,(uint32_t)(uintptr_t)buf,n);}
static inline int32_t socket_ler(int32_t d,void *buf,uint32_t n){return sistema_chamada3(18,(uint32_t)d,(uint32_t)(uintptr_t)buf,n);}
static inline int32_t socket_fechar(int32_t d){return sistema_chamada(19,(uint32_t)d,0);}
/* IPC: nome de 1 a 24 bytes; uma caixa por processo, oito mensagens de até 128 B. */
#define SISTEMA_IPC_MENSAGEM_MAX 128u
#define SISTEMA_IPC_FILA_MAX 8u
static inline int32_t ipc_publicar(const char *nome,uint32_t n){return sistema_chamada(20,(uint32_t)(uintptr_t)nome,n);}
static inline int32_t ipc_localizar(const char *nome,uint32_t n){return sistema_chamada(21,(uint32_t)(uintptr_t)nome,n);}
static inline int32_t ipc_enviar(uint32_t pid,const void *buf,uint32_t n){return sistema_chamada3(22,pid,(uint32_t)(uintptr_t)buf,n);}
static inline int32_t ipc_receber(void *buf,uint32_t n,uint32_t *origem){return sistema_chamada3(23,(uint32_t)(uintptr_t)buf,n,(uint32_t)(uintptr_t)origem);}
static inline int32_t ipc_fechar(void){return sistema_chamada(24,0,0);}
static inline int32_t ipc_aguardar(uint32_t pulsos){return sistema_chamada(25,pulsos,0);}
enum {SISTEMA_FPU_X87=1,SISTEMA_FPU_SSE=2,SISTEMA_FPU_SSE2=4};
static inline unsigned sistema_fpu_recursos(void){return (unsigned)sistema_chamada(26,0,0);}
/* Arena independente: até 512 páginas (2 MiB), preservando a ABI antiga. */
#define SISTEMA_PAGINAS_GRANDES_MAX 512u
static inline int32_t sistema_alocar_grande(uint32_t n){return sistema_chamada(27,n,0);}
static inline int32_t sistema_liberar_grande(uint32_t e,uint32_t n){return sistema_chamada(28,e,n);}
/* Pai/filho: quatro resultados pendentes por pai. Espera não guarda ponteiros de usuário. */
enum {FILHO_SAIU=1,FILHO_FALHOU=2,FILHO_ENCERRADO=3};
typedef struct {int32_t retorno;uint32_t tipo,vetor,erro;} sistema_resultado_filho;
_Static_assert(sizeof(sistema_resultado_filho)==16,"ABI filho");
static inline int32_t sistema_criar_processo(const char *p,uint32_t n){return sistema_chamada(29,(uint32_t)(uintptr_t)p,n);}
static inline int32_t sistema_aguardar_filho(uint32_t pid,uint32_t pulsos){return sistema_chamada(30,pid,pulsos);}
static inline int32_t sistema_colher_filho(uint32_t pid,sistema_resultado_filho *r){return sistema_chamada(31,pid,(uint32_t)(uintptr_t)r);}
/* Arquivos binários privados: 3 descritores, blocos de 1 a 256 bytes. */
enum {SISTEMA_ARQ_LER=1,SISTEMA_ARQ_GRAVAR=2,SISTEMA_ARQ_ATUALIZAR=3};
enum {SISTEMA_ARQ_INICIO=0,SISTEMA_ARQ_ATUAL=1,SISTEMA_ARQ_FIM=2};
#define SISTEMA_ARQ_BLOCO_MAX 256u
#define SISTEMA_ARQ_DESCRITORES_MAX 3u
static inline int32_t sistema_arquivo_abrir(const char *nome,uint32_t modo){return sistema_chamada(64,(uint32_t)(uintptr_t)nome,modo);}
static inline int32_t sistema_arquivo_ler(int32_t id,void *buf,uint32_t n){return sistema_chamada3(65,(uint32_t)id,(uint32_t)(uintptr_t)buf,n);}
static inline int32_t sistema_arquivo_gravar(int32_t id,const void *buf,uint32_t n){return sistema_chamada3(66,(uint32_t)id,(uint32_t)(uintptr_t)buf,n);}
static inline int32_t sistema_arquivo_buscar(int32_t id,int32_t desloc,uint32_t origem){return sistema_chamada3(67,(uint32_t)id,(uint32_t)desloc,origem);}
static inline int32_t sistema_arquivo_tamanho(int32_t id){return sistema_chamada(68,(uint32_t)id,0);}
static inline int32_t sistema_arquivo_fechar(int32_t id){return sistema_chamada(69,(uint32_t)id,0);}
static inline int32_t sistema_arquivo_abortar(int32_t id){return sistema_chamada(70,(uint32_t)id,0);}
/* Utilitários de texto em arquivos privados do próprio aplicativo. */
static inline int32_t sistema_dados_listar(char *buf,uint32_t cap){return sistema_chamada(82,(uint32_t)(uintptr_t)buf,cap);}
static inline int32_t sistema_dados_remover(const char *nome){return sistema_chamada(83,(uint32_t)(uintptr_t)nome,0);}
static inline int32_t sistema_dados_renomear(const char *a,const char *b){return sistema_chamada(84,(uint32_t)(uintptr_t)a,(uint32_t)(uintptr_t)b);}
static inline int32_t sistema_dados_anexar(const char *nome,const char *texto,uint32_t n){return sistema_chamada3(85,(uint32_t)(uintptr_t)nome,(uint32_t)(uintptr_t)texto,n);}
static inline int32_t sistema_dados_tamanho(const char *nome){return sistema_chamada(86,(uint32_t)(uintptr_t)nome,0);}
static inline int32_t sistema_dados_trecho(const char *nome,uint32_t desloc,uint32_t maximo,char *buf){
    uint32_t req[3]={desloc,maximo,(uint32_t)(uintptr_t)buf};
    return sistema_chamada(87,(uint32_t)(uintptr_t)nome,(uint32_t)(uintptr_t)req);
}
/* Linha de comando privada ASCII, até 127 bytes (sem NUL). */
#define SISTEMA_ARGUMENTOS_MAX 127u
static inline int32_t sistema_argumentos(char *buf,uint32_t cap){return sistema_chamada(71,(uint32_t)(uintptr_t)buf,cap);}
/* Data/hora RTC virtual ISO, texto de 19 bytes + NUL. */
static inline int32_t sistema_data_hora(char *buf,uint32_t cap){return sistema_chamada(88,(uint32_t)(uintptr_t)buf,cap);}
/* Nome do próprio processo, sem acesso a nomes de outros PIDs. */
#define SISTEMA_NOME_MAX 25u
static inline int32_t sistema_nome_processo(char *buf,uint32_t cap){return sistema_chamada(81,(uint32_t)(uintptr_t)buf,cap);}
static inline int32_t sistema_criar_processo_args(const char *p,uint32_t n,const char *args,uint32_t tamanho){
    uint32_t req[4]={(uint32_t)(uintptr_t)p,n,(uint32_t)(uintptr_t)args,tamanho};
    return sistema_chamada(72,(uint32_t)(uintptr_t)req,0);
}
/* Terminal: entrada explícita, no máximo 255 bytes e Enter; -11 aguarda,
 * -125 cancelada, -16 ocupado. Nunca captura teclado das outras janelas. */
#define SISTEMA_CONSOLE_MAX 255u
static inline int32_t sistema_console_abrir(void){return sistema_chamada(73,0,0);}
static inline int32_t sistema_console_ler(char *buf,uint32_t cap){return sistema_chamada(74,(uint32_t)(uintptr_t)buf,cap);}
static inline int32_t sistema_console_fechar(void){return sistema_chamada(75,0,0);}
/* Ambiente privado herdado: nome até 31 bytes, valor até 95. cap=0 consulta tamanho. */
#define SISTEMA_AMBIENTE_VALOR_MAX 95u
static inline int32_t sistema_ambiente(const char *nome,char *buf,uint32_t cap){return sistema_chamada3(76,(uint32_t)(uintptr_t)nome,(uint32_t)(uintptr_t)buf,cap);}
static inline __attribute__((noreturn)) void sistema_sair(int32_t codigo){
    (void)sistema_chamada(0,(uint32_t)codigo,0);
    for(;;)__asm__ volatile("ud2");
}
#endif
