/* Léxico nativo P, GNU as Intel: cursor i386 cdecl e AMD64 SysV.
 * Sem alocação, leitura limitada ao terminador ou lookahead de símbolo. */
#include "p_lexer.h"
.intel_syntax noprefix
#ifdef __x86_64__
#define BP rbp
#define SP rsp
#define BX rbx
#define SI rsi
#define DI rdi
#define DX rdx
#define CX rcx
#define AX rax
#else
#define BP ebp
#define SP esp
#define BX ebx
#define SI esi
#define DI edi
#define DX edx
#define CX ecx
#define AX eax
#endif
.text
.macro inicio nome
    .globl \nome
    .type \nome,@function
\nome:
    push BP
    mov BP,SP
    push BX
    push SI
    push DI
.endm
.macro a1
#ifndef __x86_64__
    mov edi,[ebp+8]
#endif
.endm
.macro a2
    a1
#ifndef __x86_64__
    mov esi,[ebp+12]
#endif
.endm
.macro a3
    a2
#ifndef __x86_64__
    mov edx,[ebp+16]
#endif
.endm
.macro volta
    pop DI
    pop SI
    pop BX
    pop BP
    ret
.endm
.macro fim nome
    .size \nome,.-\nome
.endm
/* EAX contém byte ASCII, não é modificado pelos testes. */
.macro letra sim,nao
    cmp eax,'_'
    je \sim
    cmp eax,'A'
    jb \nao
    cmp eax,'Z'
    jbe \sim
    cmp eax,'a'
    jb \nao
    cmp eax,'z'
    jbe \sim
    jmp \nao
.endm
.macro digito sim,nao
    cmp eax,'0'
    jb \nao
    cmp eax,'9'
    jbe \sim
    jmp \nao
.endm
inicio p_lex_letra
    a1
    mov eax,edi
    letra .letra_sim,.letra_nao
.letra_sim:
    mov eax,1
    volta
.letra_nao:
    xor eax,eax
    volta
fim p_lex_letra

inicio p_lex_digito
    a1
    mov eax,edi
    digito .digito_sim,.digito_nao
.digito_sim:
    mov eax,1
    volta
.digito_nao:
    xor eax,eax
    volta
fim p_lex_digito

inicio p_lex_espaco
    a1
    test DI,DI
    jz .esp_null
    mov SI,[DI]
    test SI,SI
    jz .esp_null
.esp_loop:
    movzx eax,byte ptr [SI]
    cmp eax,' '
    je .esp_avancar
    cmp eax,9
    je .esp_avancar
    cmp eax,10
    je .esp_avancar
    cmp eax,13
    je .esp_avancar
    cmp eax,'#'
    je .esp_linha
    cmp eax,'/'
    jne .esp_ok
    cmp byte ptr [SI+1],'/'
    je .esp_linha
    cmp byte ptr [SI+1],'*'
    jne .esp_ok
    add SI,2
.esp_bloco:
    movzx eax,byte ptr [SI]
    test eax,eax
    jz .esp_nao_fechado
    cmp eax,'*'
    jne .esp_bloco_avancar
    cmp byte ptr [SI+1],'/'
    je .esp_bloco_fim
.esp_bloco_avancar:
    inc SI
    jmp .esp_bloco
.esp_bloco_fim:
    add SI,2
    jmp .esp_loop
.esp_linha:
    movzx eax,byte ptr [SI]
    test eax,eax
    jz .esp_ok
    cmp eax,10
    je .esp_loop
    inc SI
    jmp .esp_linha
.esp_avancar:
    inc SI
    jmp .esp_loop
.esp_ok:
    mov [DI],SI
    mov eax,1
    volta
.esp_nao_fechado:
    mov [DI],SI
.esp_null:
    xor eax,eax
    volta
fim p_lex_espaco

inicio p_lex_casar
    a3
    test DI,DI
    jz .casar_nao
    test SI,SI
    jz .casar_nao
    mov BX,[DI]
    test BX,BX
    jz .casar_nao
.casar_loop:
    movzx eax,byte ptr [SI]
    test eax,eax
    jz .casar_fim
    cmp al,[BX]
    jne .casar_nao
    inc SI
    inc BX
    jmp .casar_loop
.casar_fim:
    test edx,edx
    jz .casar_sim
    movzx eax,byte ptr [BX]
    letra .casar_nao,.casar_digito
.casar_digito:
    digito .casar_nao,.casar_sim
.casar_sim:
    mov [DI],BX
    mov eax,1
    volta
.casar_nao:
    xor eax,eax
    volta
fim p_lex_casar

inicio p_lex_nome
    a2
    test DI,DI
    jz .nome_nao
    test SI,SI
    jz .nome_nao
    mov BX,[DI]
    test BX,BX
    jz .nome_nao
    xor ecx,ecx
    movzx eax,byte ptr [BX]
    letra .nome_copiar,.nome_nao
.nome_copiar:
    cmp ecx,23
    jae .nome_longo
    mov [SI+CX],al
    inc ecx
    inc BX
    movzx eax,byte ptr [BX]
    letra .nome_copiar,.nome_digito
.nome_digito:
    digito .nome_copiar,.nome_ok
.nome_ok:
    mov byte ptr [SI+CX],0
    mov [DI],BX
    mov eax,1
    volta
.nome_longo:
    mov byte ptr [SI+CX],0
    mov [DI],BX
    mov eax,-1
    volta
.nome_nao:
    xor eax,eax
    volta
fim p_lex_nome

inicio p_lex_numero
    a2
    test DI,DI
    jz .num_null
    test SI,SI
    jz .num_null
    mov DX,[DI]
    test DX,DX
    jz .num_null
    xor ebx,ebx
    movzx eax,byte ptr [DX]
    digito .num_acumular,.num_ausente
.num_acumular:
    sub eax,'0'
    inc DX
    cmp ebx,214748364
    ja .num_overflow
    jb .num_multiplicar
    cmp eax,7
    ja .num_overflow
.num_multiplicar:
    imul ebx,ebx,10
    add ebx,eax
    movzx eax,byte ptr [DX]
    digito .num_acumular,.num_ok
.num_ok:
    mov [SI],ebx
    mov [DI],DX
    mov eax,1
    volta
.num_overflow:
    mov [SI],ebx
    mov [DI],DX
    mov eax,-1
    volta
.num_ausente:
    mov dword ptr [SI],0
.num_null:
    xor eax,eax
    volta
fim p_lex_numero

inicio p_lex_decimal
    a1
    test DI,DI
    jz .dec_nao
.dec_loop:
    movzx eax,byte ptr [DI]
    digito .dec_avancar,.dec_ponto
.dec_avancar:
    inc DI
    jmp .dec_loop
.dec_ponto:
    cmp eax,'.'
    jne .dec_nao
    movzx eax,byte ptr [DI+1]
    digito .dec_sim,.dec_nao
.dec_sim:
    mov eax,1
    volta
.dec_nao:
    xor eax,eax
    volta
fim p_lex_decimal
/* Decodifica somente os escapes históricos: \n, \t, barra e aspas.
 * Bytes UTF-8 são copiados intactos. Reserva um byte NUL na saída. */
inicio p_lex_texto
    a3
#ifndef __x86_64__
    mov ecx,[ebp+20]
#endif
    test DI,DI
    jz .txt_null
    test SI,SI
    jz .txt_null
    test CX,CX
    jz .txt_null
    mov BX,[DI]
    test BX,BX
    jz .txt_null
    push CX
    xor ecx,ecx
    test edx,edx
    jz .txt_limite
    dec edx
.txt_loop:
    movzx eax,byte ptr [BX]
    test eax,eax
    jz .txt_ausente
    cmp eax,34
    je .txt_ok
    inc BX
    cmp eax,92
    jne .txt_copia
    movzx eax,byte ptr [BX]
    test eax,eax
    jz .txt_incompleto
    inc BX
    cmp eax,'n'
    jne .txt_t
    mov eax,10
    jmp .txt_copia
.txt_t:
    cmp eax,'t'
    jne .txt_escape
    mov eax,9
    jmp .txt_copia
.txt_escape:
    cmp eax,92
    je .txt_copia
    cmp eax,34
    jne .txt_desconhecido
.txt_copia:
    cmp ecx,edx
    jae .txt_limite
    mov [SI+CX],al
    inc ecx
    jmp .txt_loop
.txt_ok:
    mov byte ptr [SI+CX],0
    inc BX
    mov eax,1
    jmp .txt_fim
.txt_limite:
    mov eax,-1
    jmp .txt_fim
.txt_desconhecido:
    mov eax,-2
    jmp .txt_fim
.txt_incompleto:
    mov eax,-3
    jmp .txt_fim
.txt_ausente:
    xor eax,eax
.txt_fim:
    mov [DI],BX
    pop DX
    mov [DX],ecx
    volta
.txt_null:
    xor eax,eax
    volta
fim p_lex_texto

inicio p_lex_posicao
    a2
    mov eax,1
    mov ecx,1
    test DI,DI
    jz .pos_fim
    test SI,SI
    jz .pos_fim
.pos_loop:
    cmp DI,SI
    jae .pos_fim
    movzx edx,byte ptr [DI]
    test edx,edx
    jz .pos_fim
    inc DI
    cmp edx,10
    jne .pos_col
    inc eax
    mov ecx,1
    jmp .pos_loop
.pos_col:
    inc ecx
    jmp .pos_loop
.pos_fim:
    and eax,65535
    shl ecx,16
    or eax,ecx
    volta
fim p_lex_posicao
/* Literal de largura fixa, cursor não consome byte que excede 31.
 * Reconhece decimal só quando há dígito após ponto; ".." fica ao parser. */
inicio p_lex_literal_num
    a3
    test DI,DI
    jz .lit_null
    test SI,SI
    jz .lit_null
    mov BX,[DI]
    test BX,BX
    jz .lit_null
    movzx eax,byte ptr [BX]
    digito .lit_inicio,.lit_null
.lit_inicio:
    xor ecx,ecx
    test edx,1
    jz .lit_inteiro
    mov byte ptr [SI],'-'
    inc ecx
.lit_inteiro:
    movzx eax,byte ptr [BX]
    digito .lit_copiar,.lit_ponto
.lit_copiar:
    cmp ecx,31
    jae .lit_longo
    mov [SI+CX],al
    inc BX
    inc ecx
    jmp .lit_inteiro
.lit_ponto:
    cmp eax,'.'
    jne .lit_int_fim
    movzx eax,byte ptr [BX+1]
    digito .lit_fracao,.lit_int_fim
.lit_fracao:
    test edx,2
    jz .lit_proibido
    cmp ecx,31
    jae .lit_longo
    mov byte ptr [SI+CX],'.'
    inc BX
    inc ecx
.lit_loop_fracao:
    movzx eax,byte ptr [BX]
    digito .lit_copia_fracao,.lit_dec_fim
.lit_copia_fracao:
    cmp ecx,31
    jae .lit_longo
    mov [SI+CX],al
    inc BX
    inc ecx
    jmp .lit_loop_fracao
.lit_int_fim:
    mov eax,1
    jmp .lit_ok
.lit_dec_fim:
    mov eax,2
.lit_ok:
    mov byte ptr [SI+CX],0
    jmp .lit_fim
.lit_longo:
    mov eax,-1
    jmp .lit_fim
.lit_proibido:
    mov eax,-2
.lit_fim:
    mov [DI],BX
    volta
.lit_null:
    xor eax,eax
    volta
fim p_lex_literal_num

/* Magnitude signed: 2147483647 ou 2147483648 quando negativo.
 * Cursor avança pelo dígito que provoca overflow, como scanner legado. */
inicio p_lex_numero_sinal
    a3
    test DI,DI
    jz .sin_null
    test SI,SI
    jz .sin_null
    xor ecx,ecx
    test edx,edx
    setne cl
    mov DX,[DI]
    test DX,DX
    jz .sin_null
    xor ebx,ebx
    movzx eax,byte ptr [DX]
    digito .sin_acum,.sin_ausente
.sin_acum:
    sub eax,'0'
    inc DX
    cmp ebx,214748364
    ja .sin_overflow
    jb .sin_mul
    cmp eax,7
    jbe .sin_mul
    cmp eax,8
    jne .sin_overflow
    test ecx,ecx
    jz .sin_overflow
.sin_mul:
    imul ebx,ebx,10
    add ebx,eax
    movzx eax,byte ptr [DX]
    digito .sin_acum,.sin_ok
.sin_ok:
    test ecx,ecx
    jz .sin_publica
    neg ebx
.sin_publica:
    mov [SI],ebx
    mov [DI],DX
    mov eax,1
    volta
.sin_overflow:
    mov [SI],ebx
    mov [DI],DX
    mov eax,-1
    volta
.sin_ausente:
    mov dword ptr [SI],0
.sin_null:
    xor eax,eax
    volta
fim p_lex_numero_sinal
/* Tabela estática do vocabulário sintático, comparação ASCII exata. */
inicio p_lex_reservada
    a1
    test DI,DI
    jz .res_nao
#ifdef __x86_64__
    lea BX,[rip+.res_tabela]
#else
    call .res_base
.res_base:
    pop BX
    add BX,.res_tabela-.res_base
#endif
.res_proxima:
    cmp byte ptr [BX],0
    je .res_nao
    xor ecx,ecx
.res_compara:
    movzx eax,byte ptr [BX+CX]
    cmp al,[DI+CX]
    jne .res_pula
    test eax,eax
    jz .res_sim
    inc ecx
    jmp .res_compara
.res_pula:
    cmp byte ptr [BX],0
    je .res_pulou
    inc BX
    jmp .res_pula
.res_pulou:
    inc BX
    jmp .res_proxima
.res_nao:
    xor eax,eax
    volta
.res_sim:
    mov eax,1
    volta
fim p_lex_reservada
.res_tabela:
    .asciz "inicio"
    .asciz "usar"
    .asciz "registro"
    .asciz "funcao"
    .asciz "efeitos"
    .asciz "blood"
    .asciz "test"
    .asciz "prover"
    .asciz "afirmar"
    .asciz "mover"
    .asciz "emprestar"
    .asciz "modelo"
    .asciz "estado"
    .asciz "transicao"
    .asciz "quando"
    .asciz "invariante"
    .asciz "verificar"
    .asciz "inteiro"
    .asciz "real"
    .asciz "texto"
    .asciz "cadeia"
    .asciz "logico"
    .asciz "vazio"
    .asciz "constante"
    .asciz "exibir"
    .asciz "ler"
    .asciz "retorne"
    .asciz "retorno"
    .asciz "se"
    .asciz "senao"
    .asciz "enquanto"
    .asciz "sempre"
    .asciz "para"
    .asciz "de"
    .asciz "ate"
    .asciz "escolha"
    .asciz "caso"
    .asciz "padrao"
    .asciz "pare"
    .asciz "continue"
    .asciz "verdadeiro"
    .asciz "falso"
    .asciz "e"
    .asciz "ou"
    .asciz "nao"
    .byte 0
/* Busca por nome fixo de24 bytes, sem ler além do campo. Retorna índice ou
 * -1. Não depende de offsets internos do registro, além do primeiro campo. */
inicio p_lex_buscar_nome
#ifdef __x86_64__
    mov eax,esi
    mov SI,CX
    mov ecx,r8d
    mov edx,edx
#else
    mov edi,[ebp+8]
    mov eax,[ebp+12]
    mov edx,[ebp+16]
    mov esi,[ebp+20]
    mov ecx,[ebp+24]
#endif
    test DI,DI
    jz .busca_nao
    test SI,SI
    jz .busca_nao
    test eax,eax
    jz .busca_nao
    cmp eax,256
    ja .busca_nao
    cmp edx,24
    jb .busca_nao
    cmp edx,65536
    ja .busca_nao
    push AX
    push CX
    xor ebx,ebx
    test ecx,ecx
    jz .busca_proximo
    mov ebx,eax
    dec ebx
    mov eax,ebx
    imul eax,edx
    add DI,AX
.busca_proximo:
    xor ecx,ecx
.busca_compara:
    movzx eax,byte ptr [DI+CX]
    cmp al,[SI+CX]
    jne .busca_avanca
    test eax,eax
    jz .busca_achou
    inc ecx
    cmp ecx,24
    jb .busca_compara
.busca_avanca:
#ifdef __x86_64__
    dec dword ptr [SP+8]
#else
    dec dword ptr [SP+4]
#endif
    jz .busca_fim_nao
    cmp dword ptr [SP],0
    jne .busca_reverso
    inc ebx
    add DI,DX
    jmp .busca_proximo
.busca_reverso:
    dec ebx
    sub DI,DX
    jmp .busca_proximo
.busca_achou:
    mov eax,ebx
    jmp .busca_fim
.busca_fim_nao:
    mov eax,-1
.busca_fim:
    pop CX
    pop DX
    volta
.busca_nao:
    mov eax,-1
    volta
fim p_lex_buscar_nome
/* Emissão do bytecode P: layout conferido por static_assert no frontend.
 * Cada instrução tem opcode/arg/linha-coluna/unidade+padding (16 bytes).
 * Nenhuma gravação parcial em erro de limite/unidade. */
inicio p_front_emitir
    a3
#ifndef __x86_64__
    mov ecx,[ebp+20]
#endif
    test DI,DI
    jz .em_falha
    test SI,SI
    jz .em_falha
    test CX,CX
    jz .em_falha
    cmp edx,65536
    ja .em_falha
    cmp dword ptr [CX+12],255
    ja .em_falha
    mov eax,[SI]
    cmp eax,edx
    jae .em_falha
    push AX
    shl eax,4
    add DI,AX
    mov eax,[CX]
    mov [DI],eax
    mov eax,[CX+4]
    mov [DI+4],eax
    mov eax,[CX+8]
    mov [DI+8],eax
    mov eax,[CX+12]
    mov [DI+12],eax
    pop AX
    inc dword ptr [SI]
    volta
.em_falha:
    mov eax,-1
    volta
fim p_front_emitir

inicio p_front_corrigir
    a3
#ifndef __x86_64__
    mov ecx,[ebp+20]
#endif
    test DI,DI
    jz .corr_falha
    cmp esi,65536
    ja .corr_falha
    cmp edx,esi
    jae .corr_falha
    mov eax,edx
    shl eax,4
    mov [DI+AX+4],ecx
    mov eax,1
    volta
.corr_falha:
    xor eax,eax
    volta
fim p_front_corrigir
/* Backend P nativo: fluxo de bytes real, limites antes de gravação.
 * ABI i386 cdecl/AMD64 SysV. Fonte e destino não sobrepostos. */
inicio p_x86_anexar
#ifdef __x86_64__
    mov eax,r8d
#else
    mov edi,[ebp+8]
    mov esi,[ebp+12]
    mov edx,[ebp+16]
    mov ecx,[ebp+20]
    mov eax,[ebp+24]
#endif
    test DI,DI
    jz .x86_anexa_nao
    test SI,SI
    jz .x86_anexa_nao
    cmp edx,32768
    ja .x86_anexa_nao
    mov BX,SI
    cmp [BX],edx
    ja .x86_anexa_nao
    sub edx,[BX]
    cmp eax,edx
    ja .x86_anexa_nao
    test eax,eax
    jz .x86_anexa_ok
    test CX,CX
    jz .x86_anexa_nao
    mov SI,CX
    mov edx,[BX]
    add DI,DX
    mov ecx,eax
    cld
    rep movsb
    add [BX],eax
.x86_anexa_ok:
    mov eax,1
    volta
.x86_anexa_nao:
    xor eax,eax
    volta
fim p_x86_anexar

inicio p_x86_fix32
    a3
#ifndef __x86_64__
    mov ecx,[ebp+20]
#endif
    test DI,DI
    jz .x86_fix_nao
    cmp esi,32768
    ja .x86_fix_nao
    cmp esi,4
    jb .x86_fix_nao
    sub esi,4
    cmp edx,esi
    ja .x86_fix_nao
    mov eax,edx
    mov [DI+AX],ecx
    mov eax,1
    volta
.x86_fix_nao:
    xor eax,eax
    volta
fim p_x86_fix32
/* Registro transacional de relocalizações do backend. */
inicio p_x86_registrar
    a3
#ifdef __x86_64__
    mov BX,r8
#else
    mov ecx,[ebp+20]
    mov ebx,[ebp+24]
#endif
    test DI,DI
    jz .x86_reg_nao
    test SI,SI
    jz .x86_reg_nao
    test BX,BX
    jz .x86_reg_nao
    cmp edx,4096
    ja .x86_reg_nao
    mov eax,[SI]
    cmp eax,edx
    jae .x86_reg_nao
    cmp ecx,32768
    ja .x86_reg_nao
    cmp ecx,4
    jb .x86_reg_nao
    sub ecx,4
    cmp [BX],ecx
    ja .x86_reg_nao
    cmp dword ptr [BX+4],65535
    ja .x86_reg_nao
    cmp dword ptr [BX+8],1
    ja .x86_reg_nao
    imul eax,eax,6
    add DI,AX
    mov eax,[BX]
    mov [DI],ax
    mov eax,[BX+4]
    mov [DI+2],ax
    mov eax,[BX+8]
    mov [DI+4],ax
    inc dword ptr [SI]
    mov eax,1
    volta
.x86_reg_nao:
    xor eax,eax
    volta
fim p_x86_registrar
/* Operadores da gramática de expressão. Não consome espaços;
 * lexer p_lex_espaco preserva diagnóstico de comentário. */
inicio p_lex_operador
    a2
    test DI,DI
    jz .op_nao
    mov ecx,esi
    mov SI,[DI]
    test SI,SI
    jz .op_nao
    movzx eax,byte ptr [SI]
    test eax,eax
    jz .op_nao
    cmp ecx,0
    je .op_mul
    cmp ecx,1
    je .op_soma
    cmp ecx,2
    je .op_cmp
    cmp ecx,3
    je .op_e
    cmp ecx,5
    je .op_atrib
    cmp ecx,4
    jne .op_nao
    cmp al,'|'
    je .op_or_duplo
    cmp al,'o'
    je .op_ou_min
    cmp al,'O'
    jne .op_nao
    cmp byte ptr [SI+1],'U'
    jne .op_nao
    jmp .op_ou_palavra
.op_ou_min:
    cmp byte ptr [SI+1],'u'
    jne .op_nao
.op_ou_palavra:
    movzx eax,byte ptr [SI+2]
    letra .op_nao,.op_oudig
.op_oudig:
    digito .op_nao,.op_ou_ok
.op_or_duplo:
    cmp byte ptr [SI+1],'|'
    jne .op_nao
.op_ou_ok:
    mov eax,13
    jmp .op_dois
.op_e:
    cmp al,'&'
    je .op_and_duplo
    cmp al,'e'
    je .op_e_palavra
    cmp al,'E'
    jne .op_nao
.op_e_palavra:
    movzx eax,byte ptr [SI+1]
    letra .op_nao,.op_edig
.op_edig:
    digito .op_nao,.op_e_ok
.op_e_ok:
    mov eax,12
    jmp .op_um
.op_and_duplo:
    cmp byte ptr [SI+1],'&'
    jne .op_nao
    mov eax,12
    jmp .op_dois
.op_mul:
    cmp al,'*'
    je .op_m
    cmp al,'/'
    je .op_d
    cmp al,'%'
    jne .op_nao
    mov eax,3
    jmp .op_um
.op_m:
    mov eax,1
    jmp .op_um
.op_d:
    mov eax,2
    jmp .op_um
.op_soma:
    cmp al,'+'
    je .op_add
    cmp al,'-'
    jne .op_nao
    mov eax,5
    jmp .op_um
.op_add:
    mov eax,4
    jmp .op_um
.op_cmp:
    cmp al,'='
    je .op_eq
    cmp al,'!'
    je .op_ne
    cmp al,'<'
    je .op_lt
    cmp al,'>'
    jne .op_nao
    cmp byte ptr [SI+1],'='
    je .op_ge
    mov eax,11
    jmp .op_um
.op_ge:
    mov eax,9
    jmp .op_dois
.op_lt:
    cmp byte ptr [SI+1],'='
    je .op_le
    mov eax,10
    jmp .op_um
.op_le:
    mov eax,8
    jmp .op_dois
.op_eq:
    cmp byte ptr [SI+1],'='
    jne .op_nao
    mov eax,6
    jmp .op_dois
.op_ne:
    cmp byte ptr [SI+1],'='
    jne .op_nao
    mov eax,7
    jmp .op_dois
/* Atribuição: primeiro os lexemas de dois bytes, '=' simples por último.
 * A semântica decide se ++/-- é permitido; o scanner não faz conversões. */
.op_atrib:
    cmp al,'='
    je .op_atrib_simples
    cmp al,'+'
    je .op_atrib_mais
    cmp al,'-'
    je .op_atrib_menos
    cmp al,'*'
    je .op_atrib_mul
    cmp al,'/'
    je .op_atrib_div
    cmp al,'%'
    jne .op_nao
    mov eax,20
    jmp .op_atrib_igual
.op_atrib_mais:
    cmp byte ptr [SI+1],'+'
    je .op_atrib_inc
    mov eax,16
    jmp .op_atrib_igual
.op_atrib_menos:
    cmp byte ptr [SI+1],'-'
    je .op_atrib_dec
    mov eax,17
    jmp .op_atrib_igual
.op_atrib_mul:
    mov eax,18
    jmp .op_atrib_igual
.op_atrib_div:
    mov eax,19
.op_atrib_igual:
    cmp byte ptr [SI+1],'='
    jne .op_nao
    jmp .op_dois
.op_atrib_inc:
    mov eax,14
    jmp .op_dois
.op_atrib_dec:
    mov eax,15
    jmp .op_dois
.op_atrib_simples:
    mov eax,21
    jmp .op_um
.op_dois:
    inc SI
.op_um:
    inc SI
    mov [DI],SI
    volta
.op_nao:
    xor eax,eax
    volta
fim p_lex_operador

/* Fluxo associativo à esquerda em código real, chamando semântica opaca.
 * AMD64 SysV: pilha 16B antes de call; i386 cdecl: pilha 4B kernel. */
.globl p_parse_binarios
.type p_parse_binarios,@function
p_parse_binarios:
#ifdef __x86_64__
    push rbp
    mov rbp,rsp
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp,8
    mov r12,rdi
    mov r13,rsi
    test r12,r12
    jz .pb64_erro
    test r13,r13
    jz .pb64_erro
    cmp qword ptr [r13],0
    je .pb64_erro
    cmp qword ptr [r13+8],0
    je .pb64_erro
    cmp qword ptr [r13+16],0
    je .pb64_erro
    cmp qword ptr [r13+24],0
    je .pb64_erro
    mov rdi,r12
    call qword ptr [r13]
    mov r14d,eax
.pb64_loop:
    mov rdi,r12
    call qword ptr [r13+24]
    test eax,eax
    jz .pb64_ok
    mov rdi,r12
    call qword ptr [r13+8]
    test eax,eax
    js .pb64_ok
    mov r15d,eax
    cmp qword ptr [r13+32],0
    je .pb64_rhs
    mov rdi,r12
    mov esi,r14d
    mov edx,r15d
    call qword ptr [r13+32]
    mov r15d,eax
.pb64_rhs:
    mov rdi,r12
    call qword ptr [r13]
    mov edx,eax
    mov rdi,r12
    mov esi,r14d
    mov ecx,r15d
    call qword ptr [r13+16]
    mov r14d,eax
    jmp .pb64_loop
.pb64_erro:
    mov r14d,-1
.pb64_ok:
    mov eax,r14d
    add rsp,8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pop rbp
    ret
#else
    push ebp
    mov ebp,esp
    push ebx
    push esi
    push edi
    sub esp,4
    mov edi,[ebp+8]
    mov esi,[ebp+12]
    test edi,edi
    jz .pb32_erro
    test esi,esi
    jz .pb32_erro
    cmp dword ptr [esi],0
    je .pb32_erro
    cmp dword ptr [esi+4],0
    je .pb32_erro
    cmp dword ptr [esi+8],0
    je .pb32_erro
    cmp dword ptr [esi+12],0
    je .pb32_erro
    push edi
    call dword ptr [esi]
    add esp,4
    mov ebx,eax
.pb32_loop:
    push edi
    call dword ptr [esi+12]
    add esp,4
    test eax,eax
    jz .pb32_ok
    push edi
    call dword ptr [esi+4]
    add esp,4
    test eax,eax
    js .pb32_ok
    mov [ebp-16],eax
    cmp dword ptr [esi+16],0
    je .pb32_rhs
    push eax
    push ebx
    push edi
    call dword ptr [esi+16]
    add esp,12
    mov [ebp-16],eax
.pb32_rhs:
    push edi
    call dword ptr [esi]
    add esp,4
    push dword ptr [ebp-16]
    push eax
    push ebx
    push edi
    call dword ptr [esi+8]
    add esp,16
    mov ebx,eax
    jmp .pb32_loop
.pb32_erro:
    mov ebx,-1
.pb32_ok:
    mov eax,ebx
    add esp,4
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
#endif
.size p_parse_binarios,.-p_parse_binarios
/* Controle de laços e saídas: capacidade e publicação transacional. */
inicio p_front_laco_abrir
    a3
#ifndef __x86_64__
    mov ecx,[ebp+20]
#endif
    test DI,DI
    jz .labrir_nao
    test SI,SI
    jz .labrir_nao
    cmp ecx,64
    ja .labrir_nao
    cmp edx,65536
    jbe .labrir_inicio
    cmp edx,-1
    jne .labrir_nao
.labrir_inicio:
    mov eax,[SI]
    cmp eax,8
    jae .labrir_nao
    shl eax,3
    mov [DI+AX],edx
    mov [DI+AX+4],ecx
    inc dword ptr [SI]
    mov eax,1
    volta
.labrir_nao:
    xor eax,eax
    volta
fim p_front_laco_abrir

inicio p_front_laco_fechar
    a3
#ifndef __x86_64__
    mov ecx,[ebp+20]
#endif
    test DI,DI
    jz .lfechar_nao
    test SI,SI
    jz .lfechar_nao
    test DX,DX
    jz .lfechar_nao
    mov eax,[SI]
    test eax,eax
    jz .lfechar_nao
    cmp eax,8
    ja .lfechar_nao
    cmp dword ptr [DX],64
    ja .lfechar_nao
    cmp ecx,[DX]
    ja .lfechar_nao
    dec eax
    shl eax,3
    cmp [DI+AX+4],ecx
    jne .lfechar_nao
    mov dword ptr [DI+AX],0
    mov dword ptr [DI+AX+4],0
    mov [DX],ecx
    dec dword ptr [SI]
    mov eax,1
    volta
.lfechar_nao:
    xor eax,eax
    volta
fim p_front_laco_fechar

inicio p_front_laco_continue
    a2
    test DI,DI
    jz .lc_nao
    cmp esi,8
    ja .lc_nao
.lc_loop:
    test esi,esi
    jz .lc_nao
    dec esi
    mov eax,esi
    shl eax,3
    mov eax,[DI+AX]
    cmp eax,-1
    je .lc_loop
    cmp eax,65536
    ja .lc_nao
    volta
.lc_nao:
    mov eax,-1
    volta
fim p_front_laco_continue

inicio p_front_pare_anexar
    a3
    test DI,DI
    jz .pare_nao
    test SI,SI
    jz .pare_nao
    cmp edx,65535
    ja .pare_nao
    mov eax,[SI]
    cmp eax,64
    jae .pare_nao
    mov [DI+AX*4],edx
    inc dword ptr [SI]
    mov eax,1
    volta
.pare_nao:
    xor eax,eax
    volta
fim p_front_pare_anexar

inicio p_front_corrigir_lista
    a3
#ifdef __x86_64__
    mov ebx,r8d
#else
    mov ecx,[ebp+20]
    mov ebx,[ebp+24]
#endif
    test DI,DI
    jz .lista_nao
    cmp esi,65536
    ja .lista_nao
    cmp ebx,esi
    ja .lista_nao
    cmp ecx,64
    ja .lista_nao
    test ecx,ecx
    jz .lista_ok
    test DX,DX
    jz .lista_nao
    push DX
    push CX
.lista_validar:
    mov eax,[DX]
    cmp eax,esi
    jae .lista_invalidada
    add DX,4
    dec ecx
    jnz .lista_validar
    pop CX
    pop DX
.lista_gravar:
    mov eax,[DX]
    shl eax,4
    mov [DI+AX+4],ebx
    add DX,4
    dec ecx
    jnz .lista_gravar
.lista_ok:
    mov eax,1
    volta
.lista_invalidada:
    pop CX
    pop DX
.lista_nao:
    xor eax,eax
    volta
fim p_front_corrigir_lista
/* Entrada completa da VM: valores signed32; saída transacional, sem libc. */
inicio p_vm_entrada_inteiro
    a2
    test DI,DI
    jz .entint_nao
    test SI,SI
    jz .entint_nao
.entint_inicio:
    movzx eax,byte ptr [DI]
    cmp al,' '
    je .entint_pula
    cmp al,9
    jne .entint_sinal
.entint_pula:
    inc DI
    jmp .entint_inicio
.entint_sinal:
    mov edx,7
    cmp al,'-'
    jne .entint_mais
    mov edx,8
    inc DI
    jmp .entint_primeiro
.entint_mais:
    cmp al,'+'
    jne .entint_primeiro
    inc DI
.entint_primeiro:
    movzx eax,byte ptr [DI]
    sub eax,'0'
    cmp eax,9
    ja .entint_nao
    xor ebx,ebx
.entint_digito:
    cmp ebx,214748364
    ja .entint_nao
    jb .entint_acumula
    cmp eax,edx
    ja .entint_nao
.entint_acumula:
    imul ebx,ebx,10
    add ebx,eax
    inc DI
    movzx eax,byte ptr [DI]
    sub eax,'0'
    cmp eax,9
    jbe .entint_digito
.entint_final:
    movzx eax,byte ptr [DI]
    test eax,eax
    jz .entint_ok
    cmp al,' '
    je .entint_branco
    cmp al,9
    jne .entint_nao
.entint_branco:
    inc DI
    jmp .entint_final
.entint_ok:
    cmp edx,8
    jne .entint_publica
    neg ebx
.entint_publica:
    mov [SI],ebx
    mov eax,1
    volta
.entint_nao:
    xor eax,eax
    volta
fim p_vm_entrada_inteiro

inicio p_vm_entrada_logica
    a2
    test DI,DI
    jz .entlog_nao
    test SI,SI
    jz .entlog_nao
.entlog_inicio:
    movzx eax,byte ptr [DI]
    cmp al,' '
    je .entlog_pula
    cmp al,9
    jne .entlog_tipo
.entlog_pula:
    inc DI
    jmp .entlog_inicio
.entlog_tipo:
    mov edx,1
    cmp al,'1'
    je .entlog_num
    xor edx,edx
    cmp al,'0'
    je .entlog_num
    or al,32
    cmp al,'v'
    je .entlog_verdadeiro
    cmp al,'f'
    jne .entlog_nao
#ifdef __x86_64__
    lea BX,[rip+.entlog_falso]
#else
    call .entlog_f_base
.entlog_f_base:
    pop BX
    add BX,.entlog_falso-.entlog_f_base
#endif
    jmp .entlog_compara
.entlog_verdadeiro:
    mov edx,1
#ifdef __x86_64__
    lea BX,[rip+.entlog_verd]
#else
    call .entlog_v_base
.entlog_v_base:
    pop BX
    add BX,.entlog_verd-.entlog_v_base
#endif
.entlog_compara:
    movzx eax,byte ptr [BX]
    test eax,eax
    jz .entlog_final
    movzx ecx,byte ptr [DI]
    cmp cl,'A'
    jb .entlog_exato
    cmp cl,'Z'
    ja .entlog_exato
    add cl,32
.entlog_exato:
    cmp al,cl
    jne .entlog_nao
    inc BX
    inc DI
    jmp .entlog_compara
.entlog_num:
    inc DI
.entlog_final:
    movzx eax,byte ptr [DI]
    test eax,eax
    jz .entlog_ok
    cmp al,' '
    je .entlog_branco
    cmp al,9
    jne .entlog_nao
.entlog_branco:
    inc DI
    jmp .entlog_final
.entlog_ok:
    mov [SI],edx
    mov eax,1
    volta
.entlog_nao:
    xor eax,eax
    volta
fim p_vm_entrada_logica
.entlog_falso: .asciz "falso"
.entlog_verd: .asciz "verdadeiro"
/* Um ponto escalar UTF-8; n é extensão disponível, não strlen.
 * Retorna comprimento em bytes ou 0. Não lê continuação sem limite. */
inicio p_vm_utf8_passo
    a2
    test DI,DI
    jz .utf8_invalido
    test esi,esi
    jz .utf8_invalido
    movzx eax,byte ptr [DI]
    cmp eax,0x80
    jb .utf8_ascii
    cmp eax,0xc2
    jb .utf8_invalido
    mov ebx,2
    cmp eax,0xe0
    jb .utf8_limite
    mov ebx,3
    cmp eax,0xf0
    jb .utf8_limite
    mov ebx,4
    cmp eax,0xf4
    ja .utf8_invalido
.utf8_limite:
    cmp esi,ebx
    jb .utf8_invalido
    movzx edx,byte ptr [DI+1]
    cmp eax,0xe0
    jne .utf8_ed
    cmp edx,0xa0
    jb .utf8_invalido
.utf8_ed:
    cmp eax,0xed
    jne .utf8_f0
    cmp edx,0xa0
    jae .utf8_invalido
.utf8_f0:
    cmp eax,0xf0
    jne .utf8_f4
    cmp edx,0x90
    jb .utf8_invalido
.utf8_f4:
    cmp eax,0xf4
    jne .utf8_continuacoes
    cmp edx,0x90
    jae .utf8_invalido
.utf8_continuacoes:
    mov ecx,1
.utf8_cont:
    movzx edx,byte ptr [DI+CX]
    and edx,0xc0
    cmp edx,0x80
    jne .utf8_invalido
    inc ecx
    cmp ecx,ebx
    jb .utf8_cont
    mov eax,ebx
    volta
.utf8_ascii:
    mov eax,1
    volta
.utf8_invalido:
    xor eax,eax
    volta
fim p_vm_utf8_passo
/* Repetição de bytes: produto de 32 bits com parte alta verificada.
 * Não lê/origina cópia até exigir capacidade para NUL final. */
inicio p_vm_repetir_bytes
    a3
#ifdef __x86_64__
    mov ebx,r8d
#else
    mov ecx,[ebp+20]
    mov ebx,[ebp+24]
#endif
    test DI,DI
    jz .repetir_erro
    test CX,CX
    jz .repetir_erro
    test esi,esi
    js .repetir_erro
    test edx,edx
    js .repetir_erro
    test ebx,ebx
    jle .repetir_erro
    mov eax,esi
    mul edx
    test edx,edx
    jnz .repetir_erro
    cmp eax,ebx
    jae .repetir_erro
    test eax,eax
    jz .repetir_vazio
    push DI
    mov ebx,esi
    mov DI,CX
    mov edx,eax
    cld
.repetir_loop:
    mov SI,[SP]
    mov ecx,ebx
    rep movsb
    sub edx,ebx
    jnz .repetir_loop
    mov byte ptr [DI],0
    pop SI
    volta
.repetir_vazio:
    mov byte ptr [CX],0
    volta
.repetir_erro:
    mov eax,-1
    volta
fim p_vm_repetir_bytes
/* Caixa PT-BR limitada a ASCII e U+00C0..U+00FE, sem × e ÷.
 * UTF-8 validado antes pelo caller. Extensão/capacidade antes de publicar. */
inicio p_vm_caixa_bytes
    a3
#ifdef __x86_64__
    mov ebx,r8d
#else
    mov ecx,[ebp+20]
    mov ebx,[ebp+24]
#endif
    test DI,DI
    jz .caixa_erro
    test DX,DX
    jz .caixa_erro
    test esi,esi
    js .caixa_erro
    test ecx,ecx
    jle .caixa_erro
    cmp esi,ecx
    jae .caixa_erro
    cmp ebx,1
    ja .caixa_erro
    mov ecx,esi
.caixa_loop:
    test esi,esi
    jz .caixa_fim
    mov al,[DI]
    cmp al,0xc3
    jne .caixa_ascii
    cmp esi,2
    jb .caixa_copiar
    mov [DX],al
    inc DI
    inc DX
    dec esi
    mov al,[DI]
    test ebx,ebx
    jz .caixa_latim_minus
    cmp al,0xa0
    jb .caixa_copiar
    cmp al,0xbe
    ja .caixa_copiar
    cmp al,0xb7
    je .caixa_copiar
    sub al,32
    jmp .caixa_copiar
.caixa_latim_minus:
    cmp al,0x80
    jb .caixa_copiar
    cmp al,0x9e
    ja .caixa_copiar
    cmp al,0x97
    je .caixa_copiar
    add al,32
    jmp .caixa_copiar
.caixa_ascii:
    test ebx,ebx
    jz .caixa_ascii_minus
    cmp al,'a'
    jb .caixa_copiar
    cmp al,'z'
    ja .caixa_copiar
    sub al,32
    jmp .caixa_copiar
.caixa_ascii_minus:
    cmp al,'A'
    jb .caixa_copiar
    cmp al,'Z'
    ja .caixa_copiar
    add al,32
.caixa_copiar:
    mov [DX],al
    inc DI
    inc DX
    dec esi
    jmp .caixa_loop
.caixa_fim:
    mov byte ptr [DX],0
    mov eax,ecx
    volta
.caixa_erro:
    mov eax,-1
    volta
fim p_vm_caixa_bytes
/* Apara apenas espaço ASCII, TAB, CR e LF nas extremidades.
 * Origem validada pelo caller; mede antes de escrever, cap inclui NUL. */
inicio p_vm_aparar_bytes
    a3
#ifndef __x86_64__
    mov ecx,[ebp+20]
#endif
    test DI,DI
    jz .aparar_erro
    test DX,DX
    jz .aparar_erro
    test esi,esi
    js .aparar_erro
    test ecx,ecx
    jle .aparar_erro
.aparar_frente:
    test esi,esi
    jz .aparar_copiar
    movzx eax,byte ptr [DI]
    cmp eax,32
    je .aparar_frente_avancar
    cmp eax,9
    je .aparar_frente_avancar
    cmp eax,10
    je .aparar_frente_avancar
    cmp eax,13
    jne .aparar_tras
.aparar_frente_avancar:
    inc DI
    dec esi
    jmp .aparar_frente
.aparar_tras:
    test esi,esi
    jz .aparar_copiar
    movzx eax,byte ptr [DI+SI-1]
    cmp eax,32
    je .aparar_tras_recuar
    cmp eax,9
    je .aparar_tras_recuar
    cmp eax,10
    je .aparar_tras_recuar
    cmp eax,13
    jne .aparar_copiar
.aparar_tras_recuar:
    dec esi
    jmp .aparar_tras
.aparar_copiar:
    cmp esi,ecx
    jae .aparar_erro
    mov eax,esi
    mov ecx,esi
    mov SI,DI
    mov DI,DX
    cld
    rep movsb
    mov byte ptr [DI],0
    volta
.aparar_erro:
    mov eax,-1
    volta
fim p_vm_aparar_bytes
/* Primeira ocorrência byte a byte em extensões explícitas.
 * Retorna offset assinado ou -1. Não lê além de n/m. */
inicio p_vm_buscar_bytes
    a3
#ifndef __x86_64__
    mov ecx,[ebp+20]
#endif
    test DI,DI
    jz .vm_busca_nao
    test DX,DX
    jz .vm_busca_nao
    test esi,esi
    js .vm_busca_nao
    cmp ecx,esi
    ja .vm_busca_nao
    test ecx,ecx
    jz .vm_busca_vazia
    sub esi,ecx /* último offset admissível, sem soma que estoure */
    push SI
    xor ebx,ebx
.vm_busca_candidato:
    xor esi,esi
.vm_busca_compara:
    mov al,[DX+SI]
    cmp al,[DI+SI]
    jne .vm_busca_proximo
    inc esi
    cmp esi,ecx
    jb .vm_busca_compara
    mov eax,ebx
    pop SI
    volta
.vm_busca_proximo:
    cmp ebx,dword ptr [SP]
    jae .vm_busca_ausente
    inc ebx
    inc DI
    jmp .vm_busca_candidato
.vm_busca_ausente:
    pop SI
.vm_busca_nao:
    mov eax,-1
    volta
.vm_busca_vazia:
    xor eax,eax
    volta
fim p_vm_buscar_bytes
/* Valida todo o texto e resolve extensão de recorte UTF-8 em bytes.
 * Stack local: ponteiro0, n8, off12, max16, pos20, fim24, alvo28,
 * fronteira32. Retorno -1 inválido; não escreve no destino do caller. */
inicio p_vm_utf8_recorte
    a3
#ifndef __x86_64__
    mov ecx,[ebp+20]
#endif
    test DI,DI
    jz .recorte_erro_direto
    cmp edx,esi
    ja .recorte_erro_direto
    test ecx,ecx
    js .recorte_erro_direto
    sub SP,56
    mov [SP],DI
    mov [SP+8],esi
    mov [SP+12],edx
    mov [SP+16],ecx
    mov dword ptr [SP+20],0
    mov [SP+24],edx
    cmp edx,esi
    sete byte ptr [SP+32]
    mov eax,esi
    sub eax,edx
    cmp eax,ecx
    cmova eax,ecx
    add eax,edx
    mov [SP+28],eax
.recorte_loop:
    mov ebx,[SP+20]
    cmp ebx,[SP+8]
    jae .recorte_validar
    mov DI,[SP]
    add DI,BX
    cmp byte ptr [DI],0
    je .recorte_erro
    mov esi,[SP+8]
    sub esi,ebx
#ifndef __x86_64__
    push esi
    push edi
#endif
    call p_vm_utf8_passo
#ifndef __x86_64__
    add esp,8
#endif
    test eax,eax
    jz .recorte_erro
    cmp ebx,[SP+12]
    jne .recorte_fronteira
    mov byte ptr [SP+32],1
.recorte_fronteira:
    add eax,ebx
    cmp ebx,[SP+12]
    jb .recorte_avanca
    cmp eax,[SP+28]
    ja .recorte_avanca
    mov [SP+24],eax
.recorte_avanca:
    mov [SP+20],eax
    jmp .recorte_loop
.recorte_validar:
    cmp byte ptr [SP+32],1
    jne .recorte_erro
    mov eax,[SP+24]
    sub eax,[SP+12]
    jnz .recorte_ok
    cmp dword ptr [SP+16],0
    je .recorte_ok
    mov edx,[SP+12]
    cmp edx,[SP+8]
    jb .recorte_erro
.recorte_ok:
    add SP,56
    volta
.recorte_erro:
    add SP,56
.recorte_erro_direto:
    mov eax,-1
    volta
fim p_vm_utf8_recorte
/* Conta pontos escalares e opcionalmente publica fronteiras DWORD.
 * Primeira passagem valida extensão inteira e capacidade; segunda passagem
 * publica posições após garantia. Input/output não sobrepostos, imutáveis
 * durante a chamada. Stack56 como recorte; null marcas só conta. */
inicio p_vm_utf8_marcas
    a3
#ifndef __x86_64__
    mov ecx,[ebp+20]
#endif
    test DI,DI
    jz .marcas_erro_direto
    test esi,esi
    js .marcas_erro_direto
    sub SP,56
    mov [SP],DI
    mov [SP+8],esi
    mov [SP+16],DX
    mov [SP+24],ecx
    mov dword ptr [SP+28],0
    mov dword ptr [SP+32],0
.marcas_validar:
    mov ebx,[SP+28]
    cmp ebx,[SP+8]
    jae .marcas_cap
    mov DI,[SP]
    add DI,BX
    cmp byte ptr [DI],0
    je .marcas_erro
    mov esi,[SP+8]
    sub esi,ebx
#ifndef __x86_64__
    push esi
    push edi
#endif
    call p_vm_utf8_passo
#ifndef __x86_64__
    add esp,8
#endif
    test eax,eax
    jz .marcas_erro
    add eax,ebx
    mov [SP+28],eax
    inc dword ptr [SP+32]
    jmp .marcas_validar
.marcas_cap:
    mov DX,[SP+16]
    test DX,DX
    jz .marcas_ok
    mov eax,[SP+32]
    cmp eax,[SP+24]
    jae .marcas_erro
    mov dword ptr [SP+28],0
    mov dword ptr [SP+36],0
.marcas_publicar:
    mov ebx,[SP+28]
    mov DX,[SP+16]
    mov ecx,[SP+36]
    mov [DX+CX*4],ebx
    cmp ebx,[SP+8]
    jae .marcas_ok
    inc dword ptr [SP+36]
    mov DI,[SP]
    add DI,BX
    mov esi,[SP+8]
    sub esi,ebx
#ifndef __x86_64__
    push esi
    push edi
#endif
    call p_vm_utf8_passo
#ifndef __x86_64__
    add esp,8
#endif
    /* Segunda passagem sobre texto validado e não sobreposto ao destino. */
    add eax,ebx
    mov [SP+28],eax
    jmp .marcas_publicar
.marcas_ok:
    mov eax,[SP+32]
    add SP,56
    volta
.marcas_erro:
    add SP,56
.marcas_erro_direto:
    mov eax,-1
    volta
fim p_vm_utf8_marcas
/* Substituição não sobreposta de bytes: mede primeiro, só publica se
 * resultado cabe em cap-1. Fonte/busca/depois/destino não nulos, extensões
 * válidas, destino disjunto. Locais: s0,n8,antes16,m24,depois32,k40,
 * saída48,cap56,i60,w64,trecho68,achou72,passagem80. */
inicio p_vm_substituir_bytes
    sub SP,104
#ifdef __x86_64__
    mov [SP],rdi
    mov [SP+8],esi
    mov [SP+16],rdx
    mov [SP+24],ecx
    mov [SP+32],r8
    mov [SP+40],r9d
    mov rax,[rbp+16]
    mov [SP+48],rax
    mov eax,[rbp+24]
    mov [SP+56],eax
#else
    mov eax,[ebp+8]
    mov [SP],eax
    mov eax,[ebp+12]
    mov [SP+8],eax
    mov eax,[ebp+16]
    mov [SP+16],eax
    mov eax,[ebp+20]
    mov [SP+24],eax
    mov eax,[ebp+24]
    mov [SP+32],eax
    mov eax,[ebp+28]
    mov [SP+40],eax
    mov eax,[ebp+32]
    mov [SP+48],eax
    mov eax,[ebp+36]
    mov [SP+56],eax
#endif
    mov AX,[SP]
    test AX,AX
    jz .subst_erro
    mov AX,[SP+16]
    test AX,AX
    jz .subst_erro
    mov AX,[SP+32]
    test AX,AX
    jz .subst_erro
    mov AX,[SP+48]
    test AX,AX
    jz .subst_erro
    cmp dword ptr [SP+8],0x7fffffff
    ja .subst_erro
    cmp dword ptr [SP+24],0
    je .subst_erro
    cmp dword ptr [SP+40],0x7fffffff
    ja .subst_erro
    cmp dword ptr [SP+56],0
    je .subst_erro
    cmp dword ptr [SP+56],0x7fffffff
    ja .subst_erro
    mov byte ptr [SP+80],0
.subst_inicio:
    mov dword ptr [SP+60],0
    mov dword ptr [SP+64],0
.subst_loop:
    mov ebx,[SP+60]
    cmp ebx,[SP+8]
    jae .subst_fim_passagem
    mov DI,[SP]
    add DI,BX
    mov esi,[SP+8]
    sub esi,ebx
    mov DX,[SP+16]
    mov ecx,[SP+24]
#ifndef __x86_64__
    push ecx
    push edx
    push esi
    push edi
#endif
    call p_vm_buscar_bytes
#ifndef __x86_64__
    add esp,16
#endif
    mov [SP+72],eax
    test eax,eax
    jns .subst_trecho
    mov eax,[SP+8]
    sub eax,[SP+60]
.subst_trecho:
    mov [SP+68],eax
    add eax,[SP+64]
    jc .subst_erro
    cmp eax,[SP+56]
    jae .subst_erro
    cmp byte ptr [SP+80],0
    je .subst_medir_trecho
    mov DI,[SP+48]
    mov eax,[SP+64]
    add DI,AX
    mov SI,[SP]
    mov eax,[SP+60]
    add SI,AX
    mov ecx,[SP+68]
    cld
    rep movsb
.subst_medir_trecho:
    mov eax,[SP+68]
    add [SP+64],eax
    add [SP+60],eax
    cmp dword ptr [SP+72],0
    jl .subst_fim_passagem
    mov eax,[SP+40]
    add eax,[SP+64]
    jc .subst_erro
    cmp eax,[SP+56]
    jae .subst_erro
    cmp byte ptr [SP+80],0
    je .subst_medir_depois
    mov DI,[SP+48]
    mov eax,[SP+64]
    add DI,AX
    mov SI,[SP+32]
    mov ecx,[SP+40]
    cld
    rep movsb
.subst_medir_depois:
    mov eax,[SP+40]
    add [SP+64],eax
    mov eax,[SP+24]
    add [SP+60],eax
    jmp .subst_loop
.subst_fim_passagem:
    cmp byte ptr [SP+80],0
    jne .subst_publicar_fim
    mov byte ptr [SP+80],1
    jmp .subst_inicio
.subst_publicar_fim:
    mov eax,[SP+64]
    mov DI,[SP+48]
    mov byte ptr [DI+AX],0
    add SP,104
    volta
.subst_erro:
    mov eax,-1
    add SP,104
    volta
fim p_vm_substituir_bytes
.section .note.GNU-stack,"",@progbits
