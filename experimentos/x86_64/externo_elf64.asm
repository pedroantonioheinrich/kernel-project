bits 64
default rel
global _start
section .text
_start:
    cmp qword [rel dados],123
    jne .falha
    cmp qword [rel vazio],0
    jne .falha
    mov qword [rel vazio],456
    mov eax,1
    mov edi,1
    lea rsi,[rel msg]
    mov edx,msg_fim-msg
    syscall
    cmp rax,msg_fim-msg
    jne .falha
    xor edi,edi
    jmp .fim
.falha:
    mov edi,1
.fim:
    mov eax,60
    syscall
    ud2
section .rodata
msg: db "FURYA64: ELF EXTERNO BRFS EXECUTADO",10
msg_fim:
section .data
dados: dq 123
section .bss
vazio: resq 1
