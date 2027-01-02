; getrandom pequeno por RDRAND se hardware anunciar suporte (sem PRNG falso).
section .text
bits 64
aleatorio_iniciar:
    mov qword [rel rng_bytes],0
    mov byte [rel rng_auxv_pronto],0
    mov eax,1
    cpuid
    bt ecx,30
    setc [rel rng_disponivel]
    ret

linux_getrandom:
    cmp rdx,1 ; 0 ou GRND_NONBLOCK; bits desconhecidos mesmo com zero
    ja mem_einval
    test rsi,rsi
    jz .zero
    ; Linux permite retorno parcial; limita trabalho por chamada e
    ; valida exatamente o prefixo que pode ser escrito.
    mov eax,4096
    cmp rsi,rax
    cmova rsi,rax
    cmp byte [rel rng_disponivel],1
    jne .enosys
    mov edx,7
    call linux_validar_buffer
    jc .efault
    mov r12,rdi
    mov r13,rsi
    xor r14d,r14d
.palavra:
    mov ecx,10
.tentar:
    rdrand rax
    jc .obtido
    loop .tentar
    test r14,r14
    jnz .parcial
    mov rax,-11
    ret
.obtido:
    mov ecx,8
.byte:
    mov [r12+r14],al
    shr rax,8
    inc r14
    cmp r14,r13
    je .parcial
    loop .byte
    jmp .palavra
.parcial:
    add [rel rng_bytes],r14
    mov rax,r14
    ret
.zero:
    xor eax,eax
    ret
.enosys:
    mov rax,-38
    ret
.efault:
    mov rax,-14
    ret

aleatorio_final:
    cmp byte [rel rng_disponivel],1
    jne .sem
    cmp byte [rel rng_auxv_pronto],1
    jne falha64
    cmp qword [rel rng_bytes],32
    jne falha64
    lea rsi,[rel msg_rng]
    call texto64
    ret
.sem:
    cmp byte [rel rng_auxv_pronto],0
    jne falha64
    cmp qword [rel rng_bytes],0
    jne falha64
    lea rsi,[rel msg_rng_sem]
    call texto64
    ret
section .rodata
msg_rng db "FURYA64: GETRANDOM RDRAND 32 BYTES OK",10,0
msg_rng_sem db "FURYA64: GETRANDOM SEM RDRAND ENOSYS OK",10,0
section .data align=8
rng_bytes dq 0
rng_disponivel db 0
rng_auxv_pronto db 0
