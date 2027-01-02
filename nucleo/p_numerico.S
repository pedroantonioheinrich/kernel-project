/* Núcleo numérico nativo da Linguagem P. GNU as, sintaxe Intel.
 * Mesmos algoritmos/instruções em i386 (cdecl do Furya) e AMD64 SysV
 * (testes host); sem FPU, SSE, libc, libgcc ou aritmética C na execução.
 * Resultados só são publicados após validar toda a operação. */
#include "p_alu_op.h"
.intel_syntax noprefix
#ifdef __x86_64__
#define BP rbp
#define SP rsp
#define BX rbx
#define SI rsi
#define DI rdi
#define CX rcx
#define W 8
#else
#define BP ebp
#define SP esp
#define BX ebx
#define SI esi
#define DI edi
#define CX ecx
#define W 4
#endif
#define L1 (3*W+4)
#define L2 (3*W+8)
#define L3 (3*W+12)
#define L4 (3*W+16)
#define L5 (3*W+20)
#define LBUF (3*W+32)
#define ESCALA 10000
#ifdef P_NUM_MODELO
.section .rodata
.globl p_modelo_real_inicio,p_modelo_real_fim
p_modelo_real_inicio:
#else
.text
#endif
.macro prologo
    push BP
    mov BP,SP
    push BX
    push SI
    push DI
    sub SP,40
.endm
.macro retorno
    add SP,40
    pop DI
    pop SI
    pop BX
    pop BP
    ret
.endm
.macro fn nome
    .globl \nome
    .type \nome,@function
\nome:
.endm
.macro fim nome
    .size \nome,.-\nome
.endm

/* ALU inteira: id, a, b, resultado. status separado do dado. */
fn p_alu_exec
    prologo
#ifdef __x86_64__
    mov eax,esi
    mov ebx,edx
    mov edx,edi
    mov DI,rcx
    mov ecx,edx
#else
    mov ecx,[BP+8]
    mov eax,[BP+12]
    mov ebx,[BP+16]
    mov DI,[BP+20]
#endif
    test DI,DI
    jz .alu_invalido
    cmp ecx,PA_SOMA
    je .alu_soma
    cmp ecx,PA_SUB
    je .alu_sub
    cmp ecx,PA_MUL
    je .alu_mul
    cmp ecx,PA_DIV
    je .alu_div
    cmp ecx,PA_MOD
    je .alu_mod
    cmp ecx,PA_NEG
    je .alu_neg
    cmp ecx,PA_NAO
    je .alu_nao
    cmp ecx,PA_BOOL
    je .alu_bool
    cmp ecx,PA_ABS
    je .alu_abs
    cmp ecx,PA_EQ
    je .alu_eq
    cmp ecx,PA_NE
    je .alu_ne
    cmp ecx,PA_LT
    je .alu_lt
    cmp ecx,PA_GT
    je .alu_gt
    cmp ecx,PA_LE
    je .alu_le
    cmp ecx,PA_GE
    je .alu_ge
    jmp .alu_invalido
.alu_soma:
    add eax,ebx
    jo .alu_overflow
    jmp .alu_ok
.alu_sub:
    sub eax,ebx
    jo .alu_overflow
    jmp .alu_ok
.alu_mul:
    imul eax,ebx
    jo .alu_overflow
    jmp .alu_ok
.alu_div:
    test ebx,ebx
    jz .alu_zero
    cmp eax,0x80000000
    jne .alu_div_ok
    cmp ebx,-1
    je .alu_overflow
.alu_div_ok:
    cdq
    idiv ebx
    jmp .alu_ok
.alu_mod:
    test ebx,ebx
    jz .alu_zero
    cmp eax,0x80000000
    jne .alu_mod_ok
    cmp ebx,-1
    jne .alu_mod_ok
    xor eax,eax
    jmp .alu_ok
.alu_mod_ok:
    cdq
    idiv ebx
    mov eax,edx
    jmp .alu_ok
.alu_abs:
    test eax,eax
    jns .alu_ok
.alu_neg:
    neg eax
    jo .alu_overflow
    jmp .alu_ok
.alu_nao:
    test eax,eax
    sete al
    jmp .alu_booleano
.alu_bool:
    test eax,eax
    setne al
    jmp .alu_booleano
.alu_eq:
    cmp eax,ebx
    sete al
    jmp .alu_booleano
.alu_ne:
    cmp eax,ebx
    setne al
    jmp .alu_booleano
.alu_lt:
    cmp eax,ebx
    setl al
    jmp .alu_booleano
.alu_gt:
    cmp eax,ebx
    setg al
    jmp .alu_booleano
.alu_le:
    cmp eax,ebx
    setle al
    jmp .alu_booleano
.alu_ge:
    cmp eax,ebx
    setge al
.alu_booleano:
    movzx eax,al
.alu_ok:
    mov [DI],eax
    mov eax,PA_OK
    retorno
.alu_overflow:
    mov eax,PA_OVERFLOW
    retorno
.alu_zero:
    mov eax,PA_ZERO
    retorno
.alu_invalido:
    mov eax,PA_INVALIDO
    retorno
fim p_alu_exec

/* Auxiliar interno: EDX:EAX numerador signed64, EBX divisor signed32.
 * Divisão por magnitude unsigned, verifica EDX < divisor antes de DIV
 * para nunca disparar #DE. CF indica inválido/overflow, EAX quociente.
 * Preserva ponteiros DI/SI e frame BP. */
.dividir_seguro:
    test ebx,ebx
    jz .div_falha
    mov ecx,edx
    xor ecx,ebx
    test edx,edx
    jns .div_numerador
    neg eax
    adc edx,0
    neg edx
.div_numerador:
    test ebx,ebx
    jns .div_denominador
    neg ebx
.div_denominador:
    cmp edx,ebx
    jae .div_falha
    div ebx
    test ecx,ecx
    js .div_negativo
    cmp eax,0x7fffffff
    ja .div_falha
    clc
    ret
.div_negativo:
    cmp eax,0x80000000
    ja .div_falha
    neg eax
    clc
    ret
.div_falha:
    stc
    ret
.real_mul:
    imul ebx
    mov ebx,ESCALA
    jmp .dividir_seguro
.real_div:
    mov ecx,ESCALA
    imul ecx
    jmp .dividir_seguro

fn p_real_de_inteiro
    prologo
#ifdef __x86_64__
    mov eax,edi
    mov DI,rsi
#else
    mov eax,[BP+8]
    mov DI,[BP+12]
#endif
    test DI,DI
    jz .real_int_falha
    imul eax,eax,ESCALA
    jo .real_int_falha
    mov [DI],eax
    mov eax,1
    retorno
.real_int_falha:
    xor eax,eax
    retorno
fim p_real_de_inteiro

fn p_real_calcular
    prologo
#ifdef __x86_64__
    mov eax,esi
    mov ebx,edx
    mov edx,edi
    mov DI,rcx
    mov ecx,edx
#else
    mov ecx,[BP+8]
    mov eax,[BP+12]
    mov ebx,[BP+16]
    mov DI,[BP+20]
#endif
    test DI,DI
    jz .real_calc_falha
    cmp cl,'+'
    je .real_calc_soma
    cmp cl,'-'
    je .real_calc_sub
    cmp cl,'*'
    je .real_calc_mul
    cmp cl,'/'
    jne .real_calc_falha
    call .real_div
    jc .real_calc_falha
    jmp .real_calc_ok
.real_calc_mul:
    call .real_mul
    jc .real_calc_falha
    jmp .real_calc_ok
.real_calc_soma:
    add eax,ebx
    jo .real_calc_falha
    jmp .real_calc_ok
.real_calc_sub:
    sub eax,ebx
    jo .real_calc_falha
.real_calc_ok:
    mov [DI],eax
    mov eax,1
    retorno
.real_calc_falha:
    xor eax,eax
    retorno
fim p_real_calcular

/* Saltar espaços ASCII; devolve caractere em EBX, SI no primeiro não espaço. */
.pular_espaco:
    movzx ebx,byte ptr [SI]
    cmp bl,' '
    je .espaco_avancar
    cmp bl,9
    je .espaco_avancar
    cmp bl,10
    je .espaco_avancar
    cmp bl,13
    jne .espaco_fim
.espaco_avancar:
    inc SI
    jmp .pular_espaco
.espaco_fim:
    ret

fn p_real_ler
    prologo
#ifdef __x86_64__
    mov rax,rdi
    mov DI,rsi
    mov SI,rax
#else
    mov SI,[BP+8]
    mov DI,[BP+12]
#endif
    test SI,SI
    jz .ler_falha
    test DI,DI
    jz .ler_falha
    mov dword ptr [BP-L1],0 /* sinal */
    mov dword ptr [BP-L2],0 /* algum dígito */
    call .pular_espaco
    cmp bl,'-'
    jne .ler_mais
    mov dword ptr [BP-L1],1
    inc SI
    jmp .ler_inicio
.ler_mais:
    cmp bl,'+'
    jne .ler_inicio
    inc SI
.ler_inicio:
    xor eax,eax
.ler_inteiro:
    movzx ebx,byte ptr [SI]
    sub ebx,'0'
    cmp ebx,9
    ja .ler_inteiro_fim
    imul eax,eax,10
    add eax,ebx
    cmp eax,214748
    ja .ler_falha
    mov dword ptr [BP-L2],1
    inc SI
    jmp .ler_inteiro
.ler_inteiro_fim:
    mov [BP-L3],eax
    xor edx,edx /* fração */
    xor ecx,ecx /* casas */
    mov bl,[SI]
    cmp bl,'.'
    je .ler_decimal
    cmp bl,','
    jne .ler_final
.ler_decimal:
    inc SI
.ler_casa:
    movzx ebx,byte ptr [SI]
    sub ebx,'0'
    cmp ebx,9
    ja .ler_final
    cmp ecx,4
    jae .ler_falha
    imul edx,edx,10
    add edx,ebx
    inc ecx
    mov dword ptr [BP-L2],1
    inc SI
    jmp .ler_casa
.ler_final:
    cmp dword ptr [BP-L2],0
    je .ler_falha
    call .pular_espaco
    test bl,bl
    jnz .ler_falha
.ler_completar:
    cmp ecx,4
    jae .ler_combinar
    imul edx,edx,10
    inc ecx
    jmp .ler_completar
.ler_combinar:
    mov eax,[BP-L3]
    imul eax,eax,ESCALA
    add eax,edx
    cmp dword ptr [BP-L1],0
    jne .ler_negativo
    cmp eax,0x7fffffff
    ja .ler_falha
    jmp .ler_ok
.ler_negativo:
    cmp eax,0x80000000
    ja .ler_falha
    neg eax
.ler_ok:
    mov [DI],eax
    mov eax,1
    retorno
.ler_falha:
    xor eax,eax
    retorno
fim p_real_ler

fn p_real_texto
    prologo
#ifdef __x86_64__
    mov eax,edi
    mov DI,rsi
#else
    mov eax,[BP+8]
    mov DI,[BP+12]
#endif
    test eax,eax
    jns .texto_magnitude
    mov byte ptr [DI],'-'
    inc DI
    neg eax
.texto_magnitude:
    xor edx,edx
    mov ecx,ESCALA
    div ecx
    mov [BP-L1],edx
    lea SI,[BP-LBUF]
    xor ecx,ecx
    mov ebx,10
.texto_digitos:
    xor edx,edx
    div ebx
    add dl,'0'
    mov [SI+CX],dl
    inc ecx
    test eax,eax
    jnz .texto_digitos
.texto_inverter:
    dec ecx
    mov dl,[SI+CX]
    mov [DI],dl
    inc DI
    test ecx,ecx
    jnz .texto_inverter
    mov byte ptr [DI],'.'
    inc DI
    mov SI,DI
    mov ebx,1000
.texto_fracao:
    mov eax,[BP-L1]
    xor edx,edx
    div ebx
    add al,'0'
    mov [DI],al
    inc DI
    mov [BP-L1],edx
    test edx,edx
    jz .texto_terminar
    mov eax,ebx
    xor edx,edx
    mov ecx,10
    div ecx
    mov ebx,eax
    test ebx,ebx
    jnz .texto_fracao
.texto_terminar:
    mov byte ptr [DI],0
    retorno
fim p_real_texto

fn p_real_raiz
    prologo
#ifdef __x86_64__
    mov eax,edi
    mov DI,rsi
#else
    mov eax,[BP+8]
    mov DI,[BP+12]
#endif
    test DI,DI
    jz .raiz_falha
    test eax,eax
    js .raiz_falha
    mov ecx,ESCALA
    mul ecx
    mov [BP-L1],eax /* alvo baixo */
    mov [BP-L2],edx /* alvo alto */
    xor ebx,ebx /* lo */
    mov ecx,4634096 /* hi */
.raiz_loop:
    cmp ebx,ecx
    jae .raiz_ok
    mov eax,ecx
    sub eax,ebx
    inc eax
    shr eax,1
    add eax,ebx
    mov [BP-L3],eax
    mul eax
    cmp edx,[BP-L2]
    jb .raiz_lo
    ja .raiz_hi
    cmp eax,[BP-L1]
    jbe .raiz_lo
.raiz_hi:
    mov ecx,[BP-L3]
    dec ecx
    jmp .raiz_loop
.raiz_lo:
    mov ebx,[BP-L3]
    jmp .raiz_loop
.raiz_ok:
    mov [DI],ebx
    mov eax,1
    retorno
.raiz_falha:
    xor eax,eax
    retorno
fim p_real_raiz

fn p_real_potencia
    prologo
#ifdef __x86_64__
    mov eax,edi
    mov ebx,esi
    mov DI,rdx
#else
    mov eax,[BP+8]
    mov ebx,[BP+12]
    mov DI,[BP+16]
#endif
    test DI,DI
    jz .pot_falha
    cmp ebx,-31
    jl .pot_falha
    cmp ebx,31
    jg .pot_falha
    mov [BP-L1],eax /* base */
    mov [BP-L2],ebx /* expoente */
    mov dword ptr [BP-L3],ESCALA /* acumulador */
    test ebx,ebx
    jns .pot_loop
    neg ebx
    mov [BP-L2],ebx
    mov ebx,[BP-L1]
    mov eax,ESCALA
    call .real_div
    jc .pot_falha
    mov [BP-L1],eax
.pot_loop:
    cmp dword ptr [BP-L2],0
    je .pot_ok
    test dword ptr [BP-L2],1
    jz .pot_proximo
    mov eax,[BP-L3]
    mov ebx,[BP-L1]
    call .real_mul
    jc .pot_falha
    mov [BP-L3],eax
.pot_proximo:
    shr dword ptr [BP-L2],1
    jz .pot_ok
    mov eax,[BP-L1]
    mov ebx,eax
    call .real_mul
    jc .pot_falha
    mov [BP-L1],eax
    jmp .pot_loop
.pot_ok:
    mov eax,[BP-L3]
    mov [DI],eax
    mov eax,1
    retorno
.pot_falha:
    xor eax,eax
    retorno
fim p_real_potencia

fn p_real_arredondar
#ifdef __x86_64__
    mov eax,edi
#else
    mov eax,[esp+4]
#endif
    cdq
    mov ecx,ESCALA
    idiv ecx
    cmp edx,5000
    jl .arred_neg
    inc eax
    ret
.arred_neg:
    cmp edx,-5000
    jg .arred_fim
    dec eax
.arred_fim:
    ret
fim p_real_arredondar

/* Comparação entre inteiro e decimal de escala 10000, sem arredondar
 * nem exigir que o inteiro promovido caiba em 32 bits. */
fn p_alu_comparar_misto
    prologo
#ifdef __x86_64__
    mov [BP-L1],edi
    mov eax,esi
    mov [BP-L3],edx
    mov [BP-L2],ecx
    mov DI,r8
#else
    mov ecx,[BP+8]
    mov [BP-L1],ecx
    mov eax,[BP+12]
    mov ecx,[BP+16]
    mov [BP-L3],ecx
    mov ecx,[BP+20]
    mov [BP-L2],ecx
    mov DI,[BP+24]
#endif
    test DI,DI
    jz .misto_invalido
    test dword ptr [BP-L2],~3
    jnz .misto_invalido
    test dword ptr [BP-L2],1
    jnz .misto_a_real
    mov ebx,ESCALA
    imul ebx
    jmp .misto_a
.misto_a_real:
    cdq
.misto_a:
    mov [BP-L4],eax
    mov [BP-L5],edx
    mov eax,[BP-L3]
    test dword ptr [BP-L2],2
    jnz .misto_b_real
    mov ebx,ESCALA
    imul ebx
    jmp .misto_comparar
.misto_b_real:
    cdq
.misto_comparar:
    cmp [BP-L5],edx
    jl .misto_menor
    jg .misto_maior
    cmp [BP-L4],eax
    jb .misto_menor
    ja .misto_maior
    xor eax,eax
    jmp .misto_op
.misto_menor:
    mov eax,-1
    jmp .misto_op
.misto_maior:
    mov eax,1
.misto_op:
    mov ecx,[BP-L1]
    cmp ecx,PA_EQ
    je .misto_eq
    cmp ecx,PA_NE
    je .misto_ne
    cmp ecx,PA_LT
    je .misto_lt
    cmp ecx,PA_GT
    je .misto_gt
    cmp ecx,PA_LE
    je .misto_le
    cmp ecx,PA_GE
    jne .misto_invalido
    test eax,eax
    setge al
    jmp .misto_ok
.misto_eq:
    test eax,eax
    sete al
    jmp .misto_ok
.misto_ne:
    test eax,eax
    setne al
    jmp .misto_ok
.misto_lt:
    test eax,eax
    setl al
    jmp .misto_ok
.misto_gt:
    test eax,eax
    setg al
    jmp .misto_ok
.misto_le:
    test eax,eax
    setle al
.misto_ok:
    movzx eax,al
    mov [DI],eax
    xor eax,eax
    retorno
.misto_invalido:
    mov eax,PA_INVALIDO
    retorno
fim p_alu_comparar_misto

#ifdef P_NUM_MODELO
p_modelo_real_fim:
#endif
.section .note.GNU-stack,"",@progbits
