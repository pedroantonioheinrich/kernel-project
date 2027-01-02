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
.section .note.GNU-stack,"",@progbits
