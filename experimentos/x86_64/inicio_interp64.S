/* Linux AMD64 chama o entrypoint do interpretador com a pilha do aplicativo.
 * O loader devolve AT_ENTRY; a pilha original é restaurada antes do salto. */
.section .text.inicio64,"ax"
.global _start
.type _start,@function
_start:
    xor %ebp,%ebp
    mov %rsp,%r12
    mov %rsp,%rdi
    and $-16,%rsp
    call furya_ld_main
    test %rax,%rax
    jz 1f
    mov %r12,%rsp
    xor %ebp,%ebp
    xor %edx,%edx
    jmp *%rax
1:
    mov $60,%eax
    mov $70,%edi
    syscall
    ud2
.size _start,.-_start
.section .note.GNU-stack,"",@progbits
