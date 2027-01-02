#ifndef P_LEXER_H
#define P_LEXER_H
/* Lexer P: ASCII sintático; bytes UTF-8 preservados no lexer.
 * Cursor indica fonte terminada em NUL e deve ser ponteiro válido.
 * Saída nome comporta 24 bytes; número cabe em inteiro assinado positivo.
 * Status 1 sucesso, 0 ausência/entrada inválida, -1 limite excedido. */
#ifndef __ASSEMBLER__
typedef __UINT32_TYPE__ pl_u32;
int p_lex_letra(int c);
int p_lex_digito(int c);
int p_lex_espaco(const char **cursor);
int p_lex_casar(const char **cursor,const char *simbolo,int palavra);
int p_lex_nome(const char **cursor,char nome[24]);
int p_lex_numero(const char **cursor,pl_u32 *valor);
int p_lex_decimal(const char *cursor);
/* Literal numérico em buffer de32, flags 1 negativo / 2 aceita fração.
 * 1 inteiro, 2 decimal, 0 ausente, -1 longo, -2 fração proibida. */
int p_lex_literal_num(const char **cursor,char saida[32],int flags);
/* Magnitude com sinal externo: INT_MIN permitido; retorno 1/0/-1. */
int p_lex_numero_sinal(const char **cursor,pl_u32 *valor,int negativo);
/* Entrada da VM e conversão cadeia -> inteiro. Só espaços/tab nas bordas.
 * Retorno 1 e DWORD publicado no sucesso, 0 sem alterar saída na falha.
 * Lógico: 0/1/falso/verdadeiro, ASCII sem distinção de caixa. */
int p_vm_entrada_inteiro(const char *s,__INT32_TYPE__ *v);
int p_vm_entrada_logica(const char *s,__INT32_TYPE__ *v);
/* Comprimento de um ponto escalar UTF-8 (1..4), 0 inválido/truncado.
 * Não lê além de n bytes; NUL é um ponto ASCII, política de texto no caller. */
pl_u32 p_vm_utf8_passo(const char *s,pl_u32 n);
/* Conta escalares em n bytes (n<=INT32_MAX, sem NUL); marcas opcional
 * recebe n_escalars+1 fronteiras DWORD, cap em elementos. -1 sem escrita.
 * Origem/destino válidos, disjuntos e imutáveis durante a chamada. */
__INT32_TYPE__ p_vm_utf8_marcas(const char *s,pl_u32 n,pl_u32 *marcas,pl_u32 cap);
/* Recorte UTF-8: valida n bytes inteiros (sem NUL embutido), off na
 * fronteira e max <= INT32_MAX. Retorna quantidade completa ou -1.
 * Não escreve destino, usa p_vm_utf8_passo sobre extensão limitada. */
__INT32_TYPE__ p_vm_utf8_recorte(const char *s,pl_u32 n,pl_u32 off,pl_u32 max);
/* Substituição de ocorrências não sobrepostas. Mede integralmente antes
 * de publicar, exige NUL final dentro de cap. Retorna bytes ou -1.
 * Origem/padrão/reposição legíveis, destino disjunto; não altera fontes. */
__INT32_TYPE__ p_vm_substituir_bytes(const char *s,pl_u32 n,const char *antes,pl_u32 m,const char *depois,pl_u32 k,char *saida,pl_u32 cap);
/* Repete extensão n, quantidade não negativa; mede produto e NUL
 * antes de copiar, destino disjunto, -1 sem escrita. */
__INT32_TYPE__ p_vm_repetir_bytes(const char *s,pl_u32 n,pl_u32 qtd,char *saida,pl_u32 cap);
/* Caixa ASCII/latim-1, modo 0 minúscula/1 maiúscula. UTF-8 validado
 * pelo caller, destino disjunto e cap inclui NUL; -1 sem escrita. */
__INT32_TYPE__ p_vm_caixa_bytes(const char *s,pl_u32 n,char *saida,pl_u32 cap,pl_u32 modo);
/* Apara espaço/TAB/CR/LF, extensão explícita; destino disjunto,
 * cap inclui NUL; erro -1 sem escrever. */
__INT32_TYPE__ p_vm_aparar_bytes(const char *s,pl_u32 n,char *saida,pl_u32 cap);
/* Busca por bytes de extensões explícitas (n <= INT32_MAX).
 * Retorna primeiro offset, 0 para termo vazio válido, -1 ausente/inválido.
 * Ponteiros não nulos e extents válidos pelo caller; não escreve memória. */
__INT32_TYPE__ p_vm_buscar_bytes(const char *s,pl_u32 n,const char *termo,pl_u32 m);
/* Entrada após aspas iniciais. NUL apenas no sucesso; n = bytes copiados.
 * 0 aspas ausentes, -1 limite, -2 escape desconhecido, -3 escape incompleto.
 * Cursor no ponto do diagnóstico; não escreve fora de cap. */
int p_lex_texto(const char **cursor,char *saida,pl_u32 cap,pl_u32 *n);
/* Linha em bits0..15 e coluna em16..31; contagem de bytes, base1. */
pl_u32 p_lex_posicao(const char *inicio,const char *pos);
/* Tabela de palavras reservadas e busca exata de nomes de até23 bytes.
 * Entrada base aponta para n registros cujo primeiro campo é char[24],
 * n <=256 e passo entre24 e65536. Reverso preserva sombreamento. */
int p_lex_reservada(const char *nome);
int p_lex_buscar_nome(const void *base,pl_u32 n,pl_u32 passo,const char *nome,int reverso);
/* Registro de emissão estável: quatro DWORD, o último unidade <=255.
 * Escreve instrução de16 bytes e incrementa usado somente no sucesso;
 * retorna índice ou -1. Corrigir modifica exclusivamente argumento. */
typedef struct {pl_u32 op,arg,pos,unidade;} pl_emissao;
int p_front_emitir(void *base,pl_u32 *usado,pl_u32 limite,const pl_emissao *e);
int p_front_corrigir(void *base,pl_u32 usado,pl_u32 indice,pl_u32 alvo);
/* Backend x86: anexa um bloco de bytes integral, ou nada, sem sobreposição.
 * Corrige DWORD little-endian apenas dentro da extensão já emitida. */
int p_x86_anexar(void *base,pl_u32 *usado,pl_u32 cap,const void *fonte,pl_u32 n);
int p_x86_fix32(void *base,pl_u32 usado,pl_u32 pos,pl_u32 valor);
/* Registro de relocalização persistido: WORD pos, WORD alvo, byte absoluto,
 * byte reservado zerado. Descritor de entrada em três DWORD. */
typedef struct {__UINT16_TYPE__ pos,alvo;unsigned char absoluto,reservado;} pl_relocacao;
typedef struct {pl_u32 pos,alvo,absoluto;} pl_relocacao_entrada;
int p_x86_registrar(pl_relocacao *base,pl_u32 *usado,pl_u32 cap,pl_u32 codigo,const pl_relocacao_entrada *r);
/* Operadores por família: 0 multiplicativos, 1 aditivos, 2 comparação,
 * 3 E, 4 OU, 5 atribuição (++ -- += -= *= /= %= = em 14..21).
 * Resultado 1..21, 0 ausência (cursor não muda). */
int p_lex_operador(const char **cursor,pl_u32 familia);
/* Laço associativo à esquerda. Callbacks semânticos C opacos, ordem:
 * ler, enquanto continuar: operador (-1 ausência), ler, combinar. */
typedef struct {
    int (*ler)(void *ctx);
    int (*operador)(void *ctx);
    int (*combinar)(void *ctx,int esquerda,int direita,int op);
    int (*continuar)(void *ctx);
    /* Opcional: ação antes de ler RHS (salto curto-circuito); devolve
       valor opaco que substituirá op no callback combinar. */
    int (*preparar)(void *ctx,int esquerda,int op);
} pl_parse_cadeia;
int p_parse_binarios(void *ctx,const pl_parse_cadeia *rotinas);
/* Laços/ESCOLHA: 8 registros de dois DWORD, 64 índices PARE.
 * inicio=UINT32_MAX marca escolha, ignorada por CONTINUE.
 * Fechamento e correção em lote validam antes de alterar. */
typedef struct {pl_u32 inicio,primeiro;} pl_laco;
int p_front_laco_abrir(pl_laco *base,pl_u32 *total,pl_u32 inicio,pl_u32 primeiro);
int p_front_laco_fechar(pl_laco *base,pl_u32 *total,pl_u32 *pares,pl_u32 primeiro);
int p_front_laco_continue(const pl_laco *base,pl_u32 total);
int p_front_pare_anexar(pl_u32 *base,pl_u32 *total,pl_u32 indice);
int p_front_corrigir_lista(void *base,pl_u32 usados,const pl_u32 *lista,pl_u32 n,pl_u32 alvo);
#endif
#endif
