/* Dispara SIGUSR1 por tgkill raw, verifica GPR, SSE, DF e red zone. */
.text
.global furya_sinal_regs
.type furya_sinal_regs,@function
furya_sinal_regs:
    push %rbx
    push %r12
    mov $0x1357,%ebx
    mov $0x2468,%r12d
    mov $0x4567,%r8d
    mov $0x5678,%r9d
    mov $0x6789,%r10d
    movd %r12d,%xmm15
    pshufd $0,%xmm15,%xmm15
    movq $0x12345678,-16(%rsp)
    std
    mov $234,%eax
    syscall
    pushfq
    testq $0x400,(%rsp)
    lea 8(%rsp),%rsp
    cld
    jz .Lerro_sinal
    test %rax,%rax
    jne .Lerro_sinal
    cmp $0x1357,%rbx
    jne .Lerro_sinal
    cmp $0x2468,%r12
    jne .Lerro_sinal
    cmp $0x4567,%r8
    jne .Lerro_sinal
    cmp $0x5678,%r9
    jne .Lerro_sinal
    cmp $0x6789,%r10
    jne .Lerro_sinal
    cmpq $0x12345678,-16(%rsp)
    jne .Lerro_sinal
    movd %r12d,%xmm0
    pshufd $0,%xmm0,%xmm0
    pcmpeqd %xmm15,%xmm0
    pmovmskb %xmm0,%eax
    cmp $0xffff,%eax
    jne .Lerro_sinal
    xor %eax,%eax
    jmp .Lfim_sinal
.Lerro_sinal:
    mov $1,%eax
.Lfim_sinal:
    pop %r12
    pop %rbx
    ret
.size furya_sinal_regs,.-furya_sinal_regs
.section .note.GNU-stack,"",@progbits
