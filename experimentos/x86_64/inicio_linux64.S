/* Entrada de processo ELF AMD64: pilha argc/argv/envp/auxv. */
.section .text.inicio64,"ax"
.global _start
.type _start,@function
_start:
    xor %ebp,%ebp
    mov (%rsp),%rdi
    lea 8(%rsp),%rsi
    lea 16(%rsp,%rdi,8),%rdx
    mov %rdx,%rcx
1:
    cmpq $0,(%rcx)
    lea 8(%rcx),%rcx
    jne 1b
    and $-16,%rsp
    call furya_linux_main
    mov %eax,%edi
    mov $60,%eax
    syscall
    ud2
.size _start,.-_start
.section .note.GNU-stack,"",@progbits
