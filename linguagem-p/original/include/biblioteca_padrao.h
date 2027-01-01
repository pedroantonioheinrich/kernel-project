#ifndef BIBLIOTECA_PADRAO_H
#define BIBLIOTECA_PADRAO_H

#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#define iguais(s1, s2) ((s1) != NULL && (s2) != NULL && strcmp((s1), (s2)) == 0)
/* Concatenacao segura: aloca um novo buffer e atualiza o ponteiro destino. */
#define juntar(destino, origem) ((destino) = lp_juntar((destino), (origem)))

char* lp_juntar(const char* destino, const char* origem);

void ligar(int pino);
void desligar(int pino);
void esperar(int milissegundos);
void lp_exibir_alerta(const char* mensagem);
double ler_numero(void);
void ler_dados(char** destino);
size_t tamanho_texto(const char* texto);
char *ambiente(const char *nome);
bool arquivo_existe(const char *nome);
char *listar_arquivos(void);
int remover_arquivo(const char *nome);
int renomear_arquivo(const char *origem,const char *destino);
int anexar_arquivo(const char *nome,const char *texto);
int tamanho_arquivo(const char *nome);
char *ler_trecho_arquivo(const char *nome,int desloc,int maximo);
char *data_hora(void);
int quantidade_argumentos(void);
char *argumento(int indice);

/* Matematica e conversoes */
int valor_absoluto(int n);
double raiz(double x);
double potencia(double base, int expoente);
int arredondar(double x);
char* inteiro_para_cadeia(int n);
int cadeia_para_inteiro(const char *s);
double cadeia_para_real(const char *s);
char* real_para_cadeia(double x);

/* Verificacao de tipos de refinamento em tempo de execução */
void lp_verificar_refinamento(double valor, double minimo, double maximo,
                             const char* nome, int linha);

double lp_refinar_valor(double valor,double minimo,double maximo,const char *nome,int linha);

/* Texto UTF-8, índices de caracteres a partir de zero, até 511 bytes. */
bool contem_texto(const char *s,const char *termo);
int tamanho_caracteres(const char *s);
char *trecho_texto(const char *s,int inicio,int quantidade);
char *maiusculo(const char *s);
char *minusculo(const char *s);
char *substituir_texto(const char *s,const char *antes,const char *depois);
char *aparar_texto(const char *s);
bool comeca_com(const char *s,const char *prefixo);
bool termina_com(const char *s,const char *sufixo);
char *repetir_texto(const char *s,int vezes);
int contar_partes(const char *s,const char *sep);
char *parte_texto(const char *s,const char *sep,int indice);

/* JSON puro: mesmo parser limitado do núcleo, sem execução de texto. */
bool json_valido(const char *documento);
int json_tamanho(const char *documento);
bool json_existe(const char *documento,const char *chave);
char *json_obter(const char *documento,const char *chave);
char *json_indice(const char *documento,int indice);

/* Mensagens IPC locais privadas por processo; efeitos ipc. */
int lp_ipc_publicar(const char *nome);
int lp_ipc_localizar(const char *nome);
int lp_ipc_enviar(int pid,const char *texto);
int lp_ipc_enviar_hex(int pid,const char *texto);
char *lp_ipc_receber(void);
char *lp_ipc_receber_hex(void);
int lp_ipc_status(void);
int lp_ipc_origem(void);
int lp_ipc_fechar(void);

/* Superfície privada Furya: 320 x 200, RGB de 24 bits. */
int cor_rgb(int r,int g,int b);
int lp_grafico_abrir(void);
int lp_grafico_limpar(int cor);
int lp_grafico_retangulo(int x,int y,int l,int a,int cor);
int lp_grafico_texto(int x,int y,int cor,const char *texto);
int lp_grafico_apresentar(void);
int lp_grafico_tecla(void);
int lp_grafico_fechar(void);
int lp_grafico_linha(int x,int y,int fx,int fy,int cor);
int lp_grafico_circulo(int x,int y,int raio,int cor);
int lp_grafico_clique(void);
int lp_grafico_ponteiro(void);

#ifndef ABI_USUARIO_H
#define ipc_publicar lp_ipc_publicar
#define ipc_localizar lp_ipc_localizar
#define ipc_enviar lp_ipc_enviar
#define ipc_enviar_hex lp_ipc_enviar_hex
#define ipc_receber lp_ipc_receber
#define ipc_receber_hex lp_ipc_receber_hex
#define ipc_status lp_ipc_status
#define ipc_origem lp_ipc_origem
#define ipc_fechar lp_ipc_fechar
#define grafico_abrir lp_grafico_abrir
#define grafico_limpar lp_grafico_limpar
#define grafico_retangulo lp_grafico_retangulo
#define grafico_texto lp_grafico_texto
#define grafico_apresentar lp_grafico_apresentar
#define grafico_tecla lp_grafico_tecla
#define grafico_fechar lp_grafico_fechar
#define grafico_linha lp_grafico_linha
#define grafico_circulo lp_grafico_circulo
#define grafico_clique lp_grafico_clique
#define grafico_ponteiro lp_grafico_ponteiro
#endif

#endif
