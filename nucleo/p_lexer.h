#ifndef P_LEXER_H
#define P_LEXER_H
/* Lexer P: ASCII sintático; texto UTF-8 preservado pelo parser.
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
#endif
#endif
