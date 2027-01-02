/* Memória da máquina virtual P: Assembly GNU as, sintaxe Intel.
 * ABI i386 cdecl / AMD64 SysV, sem libc, sem ponteiros de 64 bits truncados.
 * Limites antes de ler/escrever: operandos, locais, saltos e agregados. */
#include "p_memoria.h"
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
.macro a4
    a3
#ifndef __x86_64__
    mov ecx,[ebp+20]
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
inicio p_vm_empilhar
    a3
    test DI,DI
    jz .push_falha
    test SI,SI
    jz .push_falha
    mov eax,[SI]
    cmp eax,PM_PILHA
    jae .push_falha
    mov [DI+AX*4],edx
    inc eax
    mov [SI],eax
    mov eax,1
    volta
.push_falha:
    xor eax,eax
    volta
fim p_vm_empilhar

inicio p_vm_retirar
    a4
    test DI,DI
    jz .pop_falha
    test SI,SI
    jz .pop_falha
    test CX,CX
    jz .pop_falha
    mov eax,[SI]
    cmp eax,PM_PILHA
    ja .pop_falha
    cmp eax,edx
    jbe .pop_falha
    dec eax
    mov ebx,[DI+AX*4]
    mov [CX],ebx
    mov [SI],eax
    mov eax,1
    volta
.pop_falha:
    xor eax,eax
    volta
fim p_vm_retirar

inicio p_vm_local
    a1
    xor eax,eax
    cmp edi,PM_CELULAS
    setb al
    volta
fim p_vm_local

inicio p_vm_salto
    a3
    xor eax,eax
    test DI,DI
    jz .salto_fim
    cmp esi,PM_COD
    ja .salto_fim
    cmp edx,esi
    jae .salto_fim
    mov [DI],edx
    inc eax
.salto_fim:
    volta
fim p_vm_salto

inicio p_vm_referencia
    a3
    test DI,DI
    jz .ref_invalida
    test DX,DX
    jz .ref_invalida
    mov eax,esi
    shr eax,8
    cmp eax,PM_CELULAS
    jae .ref_invalida
    mov ecx,esi
    and ecx,255
    dec ecx
    cmp ecx,1
    ja .ref_invalida
    inc ecx
.ref_loop:
    mov eax,[DI+AX*4]
    cmp eax,PM_CELULAS
    jae .ref_indice
    dec ecx
    jnz .ref_loop
    mov [DX],eax
    mov eax,1
    volta
.ref_invalida:
    xor eax,eax
    volta
.ref_indice:
    mov eax,-1
    volta
fim p_vm_referencia

inicio p_vm_vetor
    a3
    test DX,DX
    jz .vet_invalido
    mov eax,edi
    shr eax,8
    cmp eax,PM_CELULAS
    jae .vet_invalido
    and edi,255
    jz .vet_invalido
    mov ebx,eax
    add ebx,edi
    cmp ebx,PM_CELULAS
    ja .vet_invalido
    cmp esi,edi
    jae .vet_indice
    add eax,esi
    mov [DX],eax
    mov eax,1
    volta
.vet_invalido:
    xor eax,eax
    volta
.vet_indice:
    mov eax,-1
    volta
fim p_vm_vetor

inicio p_vm_matriz
    a4
    test CX,CX
    jz .mat_invalida
    mov eax,edi
    shr eax,16
    and eax,255
    cmp eax,PM_CELULAS
    jae .mat_invalida
    mov ebx,edi
    shr ebx,8
    and ebx,255
    jz .mat_invalida
    and edi,255
    jz .mat_invalida
    push AX
    mov eax,ebx
    imul eax,edi
    add eax,dword ptr [SP]
    cmp eax,PM_CELULAS
    pop AX
    ja .mat_invalida
    cmp esi,ebx
    jae .mat_indice
    cmp edx,edi
    jae .mat_indice
    imul esi,edi
    add eax,esi
    add eax,edx
    mov [CX],eax
    mov eax,1
    volta
.mat_invalida:
    xor eax,eax
    volta
.mat_indice:
    mov eax,-1
    volta
fim p_vm_matriz
/* Despacho e operações básicas da VM em Assembly. C não interpreta
 * estes oito opcodes: resultado é status de diagnóstico ou não tratado.
 * A semântica de pop antes de salto inválido é preservada. */
.macro basico_contexto
    test DI,DI
    jz .basico_estado
.endm
.macro basico_pilha
    basico_contexto
    mov BX,[DI+PM_CTX_SP]
    test BX,BX
    jz .basico_estado
    mov SI,[DI+PM_CTX_PILHA]
    test SI,SI
    jz .basico_estado
    mov eax,[BX]
.endm
.macro basico_pop
    basico_pilha
    cmp eax,PM_PILHA
    ja .basico_vazia
    cmp eax,[DI+PM_CTX_BASE]
    jbe .basico_vazia
    dec eax
    mov [BX],eax
.endm
inicio p_vm_basico
    a3
    cmp esi,PM_OP_VALOR
    je .basico_push
    cmp esi,PM_OP_LER
    je .basico_ler
    cmp esi,PM_OP_GUARDAR
    je .basico_guardar
    cmp esi,PM_OP_ZERAR
    je .basico_zerar
    cmp esi,PM_OP_SALTO
    je .basico_salto
    cmp esi,PM_OP_FALSO
    je .basico_cond
    cmp esi,PM_OP_VERDADE
    je .basico_cond
    cmp esi,PM_OP_DESCARTAR
    je .basico_descartar
    xor eax,eax
    volta
.basico_ler:
    basico_contexto
    cmp edx,PM_CELULAS
    jae .basico_local
    mov SI,[DI+PM_CTX_LOCAIS]
    test SI,SI
    jz .basico_estado
    mov eax,edx
    mov edx,[SI+AX*4]
.basico_push:
    basico_pilha
    cmp eax,PM_PILHA
    jae .basico_cheia
    mov [SI+AX*4],edx
    inc eax
    mov [BX],eax
    jmp .basico_ok
.basico_guardar:
    basico_contexto
    cmp edx,PM_CELULAS
    jae .basico_local
    mov SI,[DI+PM_CTX_LOCAIS]
    test SI,SI
    jz .basico_estado
    mov ecx,edx
    basico_pop
    mov edx,[SI+AX*4]
    mov SI,[DI+PM_CTX_LOCAIS]
    mov [SI+CX*4],edx
    jmp .basico_ok
.basico_zerar:
    basico_contexto
    mov SI,[DI+PM_CTX_LOCAIS]
    test SI,SI
    jz .basico_estado
    mov eax,edx
    shr eax,8
    cmp eax,PM_CELULAS
    jae .basico_vetor
    and edx,255
    jz .basico_vetor
    mov ecx,eax
    add ecx,edx
    cmp ecx,PM_CELULAS
    ja .basico_vetor
    lea DI,[SI+AX*4]
    mov ecx,edx
    xor eax,eax
    cld
    rep stosd
    jmp .basico_ok
.basico_descartar:
    basico_pop
    jmp .basico_ok
.basico_cond:
    mov ecx,esi
    basico_pop
    mov eax,[SI+AX*4]
    cmp ecx,PM_OP_FALSO
    jne .basico_verdade
    test eax,eax
    jnz .basico_ok
    jmp .basico_salto
.basico_verdade:
    test eax,eax
    jz .basico_ok
.basico_salto:
    basico_contexto
    mov ecx,[DI+PM_CTX_TOTAL]
    cmp ecx,PM_COD
    ja .basico_salto_erro
    cmp edx,ecx
    jae .basico_salto_erro
    mov BX,[DI+PM_CTX_PC]
    test BX,BX
    jz .basico_estado
    mov [BX],edx
.basico_ok:
    mov eax,PMB_OK
    volta
.basico_cheia:
    mov eax,PMB_CHEIA
    volta
.basico_vazia:
    mov eax,PMB_VAZIA
    volta
.basico_local:
    mov eax,PMB_LOCAL
    volta
.basico_salto_erro:
    mov eax,PMB_SALTO
    volta
.basico_vetor:
    mov eax,PMB_VETOR
    volta
.basico_estado:
    mov eax,PMB_ESTADO
    volta
fim p_vm_basico
/* ABI do quadro de chamadas: 64 valores + retorno + base.
 * Todas as validações antecedem escrita de novo quadro/SP/PC. */
.macro chamada_pcs estado
    test DI,DI
    jz \estado
    mov BX,[DI+PMC_PC]
    test BX,BX
    jz \estado
    mov BX,[DI+PMC_PILHA]
    test BX,BX
    jz \estado
    mov BX,[DI+PMC_QUADROS]
    test BX,BX
    jz \estado
    mov BX,[DI+PMC_SP]
    test BX,BX
    jz \estado
    mov BX,[DI+PMC_PROF]
    test BX,BX
    jz \estado
.endm
inicio p_vm_chamada
    a3
    chamada_pcs .ch_estado
    mov eax,[DI+PMC_TOTAL]
    cmp eax,PM_COD
    ja .ch_pc
    cmp edx,eax
    jae .ch_pc
    mov BX,[DI+PMC_PC]
    cmp [BX],eax
    jae .ch_pc
    cmp esi,PM_CELULAS
    ja .args
    mov BX,[DI+PMC_PROF]
    mov eax,[BX]
    cmp eax,PM_QUADROS-1
    jae .depth
    mov CX,[DI+PMC_QUADROS]
    imul eax,eax,PM_QUADRO_BYTES
    add CX,AX
    mov ecx,[CX+PM_QUADRO_BASE]
    mov BX,[DI+PMC_SP]
    mov eax,[BX]
    cmp eax,PM_PILHA
    ja .ch_estado
    cmp eax,ecx
    jb .ch_estado
    sub eax,esi
    jc .args
    cmp eax,ecx
    jb .args
    /* EAX base dos argumentos, ESI n, EDX entrada, DI contexto. */
    push DI
    push DX
    push SI
    push AX
    mov BX,[DI+PMC_PROF]
    mov eax,[BX]
    inc eax
    imul eax,eax,PM_QUADRO_BYTES
    mov DI,[DI+PMC_QUADROS]
    add DI,AX
    mov ecx,PM_QUADRO_BYTES/4
    xor eax,eax
    cld
    rep stosd
    pop AX
    pop SI
    pop DX
    pop DI
    mov BX,[DI+PMC_PROF]
    mov ecx,[BX]
    inc ecx
    imul ecx,ecx,PM_QUADRO_BYTES
    mov BX,[DI+PMC_QUADROS]
    add BX,CX
    mov [BX+PM_QUADRO_BASE],eax
    mov CX,[DI+PMC_PC]
    mov ecx,[CX]
    mov [BX+PM_QUADRO_RETORNO],ecx
    push DI
    push DX
    push AX
    mov ecx,esi
    mov SI,[DI+PMC_PILHA]
    lea SI,[SI+AX*4]
    mov DI,BX
    cld
    rep movsd
    pop AX
    pop DX
    pop DI
    mov BX,[DI+PMC_SP]
    mov [BX],eax
    mov BX,[DI+PMC_PROF]
    inc dword ptr [BX]
    mov BX,[DI+PMC_PC]
    mov [BX],edx
    mov eax,PMC_OK
    volta
.args:
    mov eax,PMC_ARGS
    volta
.depth:
    mov eax,PMC_DEPTH
    volta
.ch_pc:
    mov eax,PMC_PC_ERRO
    volta
.ch_estado:
    mov eax,PMC_ESTADO
    volta
fim p_vm_chamada

inicio p_vm_retorno
    a2
    chamada_pcs .ret_estado
    mov eax,[BX] /* profundidade */
    test eax,eax
    jz .ret_estado
    cmp eax,PM_QUADROS
    jae .ret_estado
    imul eax,eax,PM_QUADRO_BYTES
    mov BX,[DI+PMC_QUADROS]
    add BX,AX
    mov eax,[BX+PM_QUADRO_BASE]
    cmp eax,PM_PILHA
    jae .cheia
    mov CX,[DI+PMC_SP]
    mov ecx,[CX]
    cmp ecx,PM_PILHA
    ja .ret_estado
    cmp ecx,eax
    jb .ret_estado
    mov edx,[BX+PM_QUADRO_RETORNO]
    cmp dword ptr [DI+PMC_TOTAL],PM_COD
    ja .ret_pc
    cmp edx,[DI+PMC_TOTAL]
    jae .ret_pc
    mov CX,[DI+PMC_PILHA]
    mov [CX+AX*4],esi
    inc eax
    mov CX,[DI+PMC_SP]
    mov [CX],eax
    mov CX,[DI+PMC_PC]
    mov [CX],edx
    mov CX,[DI+PMC_PROF]
    dec dword ptr [CX]
    mov DI,BX
    mov ecx,PM_QUADRO_BYTES/4
    xor eax,eax
    cld
    rep stosd
    mov eax,PMC_OK
    volta
.cheia:
    mov eax,PMC_CHEIA
    volta
.ret_pc:
    mov eax,PMC_PC_ERRO
    volta
.ret_estado:
    mov eax,PMC_ESTADO
    volta
fim p_vm_retorno
.section .note.GNU-stack,"",@progbits
