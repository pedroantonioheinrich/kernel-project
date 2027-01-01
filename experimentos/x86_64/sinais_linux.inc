; Estado real da máscara Linux AMD64, 64 sinais por thread.
; Registro/entrega de handlers e sinais pendentes ainda não implementados.
; Syscalls são atômicas em relação ao escalonamento (IRQ não troca CPL0).
%define SINAL_NAO_BLOQUEAVEL 0x40100 ; SIGKILL=9, SIGSTOP=19
section .text
bits 64
sinais_reset:
    push rax
    push rcx
    push rdi
    lea rdi,[rel sinais_mascaras]
    xor eax,eax
    mov ecx,THREAD_MAX
    cld
    rep stosq
    lea rdi,[rel sinais_acoes]
    mov ecx,(sinais_entrega_fim-sinais_acoes)/8
    rep stosq
    pop rdi
    pop rcx
    pop rax
    ret

; rt_sigprocmask(how,set,oldset,sigsetsize). ABI Linux usa 8 bytes, não
; o sizeof(sigset_t) de glibc. Captura set antes de escrever oldset,
; inclusive quando os dois ponteiros são iguais. Nenhuma mutação em erro.
linux_sigprocmask:
    cmp r10,8
    jne .invalido
    mov r14d,edi
    mov r13,rsi
    mov r15,rdx
    test r13,r13
    jz .validar_old
    cmp r14d,2 ; SIG_BLOCK=0, SIG_UNBLOCK=1, SIG_SETMASK=2
    ja .invalido
    mov rdi,r13
    mov esi,8
    mov edx,5
    call linux_validar_buffer
    jc .efault
    mov r12,[rdi]
    and r12,~SINAL_NAO_BLOQUEAVEL
.validar_old:
    test r15,r15
    jz .estado
    mov rdi,r15
    mov esi,8
    mov edx,7
    call linux_validar_buffer
    jc .efault
.estado:
    xor ecx,ecx
    cmp byte [rel thread_modo],0
    je .slot
    movzx ecx,byte [rel thread_atual]
.slot:
    cmp ecx,THREAD_MAX
    jae falha64
    lea rbx,[rel sinais_mascaras]
    mov rax,[rbx+rcx*8]
    test r15,r15
    jz .aplicar
    mov [r15],rax
.aplicar:
    test r13,r13
    jz .ok
    cmp r14d,2
    je .guardar
    cmp r14d,1
    je .desbloquear
    or r12,rax
    jmp .guardar
.desbloquear:
    not r12
    and r12,rax
.guardar:
    mov [rbx+rcx*8],r12
.ok:
    xor eax,eax
    ret
.invalido:
    mov rax,-22
    ret
.efault:
    mov rax,-14
    ret

section .bss align=8
sinais_mascaras: resq THREAD_MAX
