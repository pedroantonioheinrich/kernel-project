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
.section .note.GNU-stack,"",@progbits
