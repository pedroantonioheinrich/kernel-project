; Entrada Multiboot 1 e segmentos planos de 32 bits.
section .multiboot
align 4
dd 0x1BADB002, 0x00000005, -(0x1BADB002+0x00000005)
dd 0,0,0,0,0
%ifndef VIDEO_L
%define VIDEO_L 800
%endif
%ifndef VIDEO_A
%define VIDEO_A 600
%endif
dd 0,VIDEO_L,VIDEO_A,32

section .text
global _start
extern nucleo_principal
_start:
    cli
    mov esi,eax
    mov edi,ebx
    lgdt [descritor_gdt]
    jmp 0x08:segmentos
segmentos:
    mov ax,0x10
    mov ds,ax
    mov es,ax
    mov fs,ax
    mov gs,ax
    mov ss,ax
    mov esp,pilha_topo
    xor ebp,ebp
    cld
    push edi
    push esi
    call nucleo_principal
.parar:
    cli
    hlt
    jmp .parar

section .rodata
align 8
gdt:
    dq 0
    dq 0x00CF9A000000FFFF
    dq 0x00CF92000000FFFF
gdt_fim:
descritor_gdt:
    dw gdt_fim-gdt-1
    dd gdt

section .bss
align 16
resb 32768
pilha_topo:
section .note.GNU-stack noalloc noexec nowrite progbits
