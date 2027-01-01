; Prova independente de inicialização x86-64. Não substitui o kernel Furya.
bits 32
section .multiboot align=4
dd 0x1BADB002, 0x00000003, -(0x1BADB002+0x00000003)

section .text
global _start
_start:
    cli
    cld
    mov esp,pilha_topo
    call uart32
    mov esi,msg32
    call texto32
    ; PAE e long mode precisam estar realmente disponíveis.
    mov eax,1
    cpuid
    test edx,1<<6
    jz sem64
    mov eax,0x80000000
    cpuid
    cmp eax,0x80000001
    jb sem64
    mov eax,0x80000001
    cpuid
    test edx,1<<29
    jz sem64

    mov eax,cr4
    or eax,1<<5
    mov cr4,eax
    mov eax,pml4
    mov cr3,eax
    mov ecx,0xc0000080
    rdmsr
    or eax,1<<8
    wrmsr
    lgdt [gdtr]
    mov eax,cr0
    or eax,0x80000001
    mov cr0,eax
    jmp 0x08:modo64

sem64:
    mov esi,msg_sem64
    call texto32
.parar:
    cli
    hlt
    jmp .parar

uart32:
    mov dx,0x3f9
    xor al,al
    out dx,al
    mov dx,0x3fb
    mov al,0x80
    out dx,al
    mov dx,0x3f8
    mov al,1
    out dx,al
    mov dx,0x3f9
    xor al,al
    out dx,al
    mov dx,0x3fb
    mov al,3
    out dx,al
    mov dx,0x3fa
    mov al,0xc7
    out dx,al
    mov dx,0x3fc
    mov al,0x0b
    out dx,al
    ret
texto32:
    lodsb
    test al,al
    jz .fim
    mov cl,al
.espera:
    mov dx,0x3fd
    in al,dx
    test al,0x20
    jz .espera
    mov al,cl
    mov dx,0x3f8
    out dx,al
    jmp texto32
.fim:
    ret

bits 64
modo64:
    mov ax,0x10
    mov ds,ax
    mov es,ax
    mov ss,ax
    lea rsp,[rel pilha_topo]
    ; LMA indica o modo longo ativo, não apenas solicitado.
    mov ecx,0xc0000080
    rdmsr
    test eax,1<<10
    jz falha64
    mov rax,cr0
    bt rax,31
    jnc falha64
    mov rax,cr4
    bt rax,5
    jnc falha64
    lea rsi,[rel msg64]
    call texto64
    mov rax,0x100000000
    add rax,42
    mov rbx,0x10000002a
    cmp rax,rbx
    jne falha64
    lea rsi,[rel msg_reg]
    call texto64

    ; ABI System V AMD64: RDI/RSI são os primeiros argumentos,
    ; RAX é o retorno, RSP alinhada a 16 bytes antes de CALL.
    and rsp,-16
    mov rdi,0x100000000
    mov rsi,0x20000002a
    call carga64
    mov rbx,0x30000002a
    cmp rax,rbx
    jne falha64
    lea rsi,[rel msg_c64]
    call texto64
    jmp parar64
falha64:
    lea rsi,[rel msg_falha]
    call texto64
parar64:
    cli
    hlt
    jmp parar64
texto64:
    lodsb
    test al,al
    jz .fim
    mov cl,al
.espera:
    mov dx,0x3fd
    in al,dx
    test al,0x20
    jz .espera
    mov al,cl
    mov dx,0x3f8
    out dx,al
    jmp texto64
.fim:
    ret

align 16
carga64:
    incbin ARQUIVO_CARGA64

section .rodata align=8
msg32 db "FURYA64: entrada protegida 32 bits",10,0
msg_sem64 db "FURYA64: CPU sem PAE/long mode; parada segura",10,0
msg64 db "FURYA64: LONG MODE ATIVO (LMA/PG/PAE)",10,0
msg_reg db "FURYA64: registradores 64 bits OK",10,0
msg_c64 db "FURYA64: C FREESTANDING AMD64 ABI OK",10,0
msg_falha db "FURYA64: falha na validacao",10,0
align 8
gdt:
    dq 0
    dq 0x00209a0000000000
    dq 0x0000920000000000
gdt_fim:
gdtr:
    dw gdt_fim-gdt-1
    dd gdt

; Identidade supervisor do primeiro GiB, apenas para o experimento.
section .data align=4096
pml4:
    dd pdpt+3,0
    times 511 dq 0
align 4096
pdpt:
    dd pd+3,0
    times 511 dq 0
align 4096
pd:
%assign i 0
%rep 512
    dq (i*0x200000)|0x83
%assign i i+1
%endrep

section .bss align=16
resb 16384
pilha_topo:
section .note.GNU-stack noalloc noexec nowrite progbits
