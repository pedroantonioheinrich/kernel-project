bits 64
default rel
global demo
section .text code align=16
demo:
    ; Entrada de laboratorio: pilha de 16 bytes alinhada, sem PEB/TEB.
    test rsp,15
    jnz falha
    lea rax,[rel numero]
    cmp [rel ponteiro],rax
    jne falha
    cmp qword [rax],42
    jne falha
    cmp qword [rel vazio],0
    jne falha
    mov ecx,1
    mov edx,2
    mov r8d,3
    mov r9d,4
    sub rsp,48
    mov qword [rsp+32],5
    call soma
    add rsp,48
    cmp eax,15
    jne falha
    mov [rel vazio],rax
    cmp qword [rel vazio],15
    jne falha
    xor edi,edi
    jmp sair
soma:
    ; ABI Microsoft x64: quatro registradores, quinto na pilha e shadow space do chamador.
    mov rax,rsp
    and eax,15
    cmp eax,8
    jne falha
    mov [rsp+8],rcx
    mov [rsp+16],rdx
    mov [rsp+24],r8
    mov [rsp+32],r9
    mov eax,[rsp+8]
    add eax,[rsp+16]
    add eax,[rsp+24]
    add eax,[rsp+32]
    add eax,[rsp+40]
    ret
falha:
    mov edi,1
sair:
    ; Saida de teste pela ABI Linux do laboratorio, NAO API Win32.
    mov eax,60
    syscall
    ud2
section .data data align=8
ponteiro: dq numero
numero: dq 42
section .bss bss align=8
vazio: resq 1
