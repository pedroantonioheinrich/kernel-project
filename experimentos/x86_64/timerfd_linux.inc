; Timerfd CLOCK_MONOTONIC, PIT de 100Hz, somente NONBLOCK.
; Prazos absolutos em ticks, intervalos e pendências por descrição aberta.
section .text
bits 64

linux_timerfd_create:
    cmp edi,1 ; CLOCK_MONOTONIC
    jne mem_einval
    test esi,~0x80800
    jnz mem_einval
    test esi,0x800
    jz ep_enosys
    mov r10d,esi
    xor r14d,r14d
    mov eax,FD_TIMER64
    call fd_abrir_objeto
    test rax,rax
    js .fim
    lea ecx,[eax-3]
    lea rbx,[rel fd_cloexec]
    shr r10d,19
    and r10d,1
    mov [rbx+rcx],r10b
    lea rbx,[rel fd_mapa]
    movzx ecx,byte [rbx+rcx]
    lea rbx,[rel fd_flags]
    mov dword [rbx+rcx*4],0x802
.fim:
    ret

; R12 descrição validada. Atualiza expirações atrasadas sem laço.
; Preserva R8..R15, RDI/RSI (poll/epoll possuem iteradores nesses GPRs).
timerfd_update:
    lea rbx,[rel timerfd_prazo]
    mov rax,[rbx+r12*8]
    test rax,rax
    jz .fim
    mov rcx,[rel ticks64]
    cmp rcx,rax
    jb .fim
    sub rcx,rax
    lea rdx,[rel timerfd_intervalo]
    mov rdx,[rdx+r12*8]
    test rdx,rdx
    jz .uma
    mov rax,rcx
    mov rcx,rdx
    xor edx,edx
    div rcx
    inc rax
    ; próximo prazo = agora - resto + período.
    push rax
    mov rax,[rel ticks64]
    sub rax,rdx
    add rax,rcx
    mov [rbx+r12*8],rax
    pop rax
    jmp .pendente
.uma:
    mov qword [rbx+r12*8],0
    mov eax,1
.pendente:
    lea rbx,[rel timerfd_pendente]
    add [rbx+r12*8],rax
    jnc .fim
    mov qword [rbx+r12*8],-1
.fim:
    ret

; timespec de usuário já validada -> ticks arredondados para cima.
; Limite explícito: sete dias por intervalo/prazo monotônico.
timerfd_ticks:
    mov rax,[rdi]
    cmp rax,604800
    ja .erro
    mov rcx,[rdi+8]
    cmp rcx,1000000000
    jae .erro
    imul rax,100
    push rax
    mov rax,rcx
    add rax,9999999
    xor edx,edx
    mov ecx,10000000
    div rcx
    pop rcx
    add rax,rcx
    clc
    ret
.erro:
    stc
    ret

; RDI saída validada de 32 bytes, R12 descrição.
timerfd_snapshot:
    call timerfd_update
    lea rbx,[rel timerfd_intervalo]
    mov rax,[rbx+r12*8]
    xor edx,edx
    mov ecx,100
    div rcx
    imul rdx,10000000
    mov [rdi],rax
    mov [rdi+8],rdx
    lea rbx,[rel timerfd_prazo]
    mov rax,[rbx+r12*8]
    test rax,rax
    jz .restante
    sub rax,[rel ticks64]
.restante:
    xor edx,edx
    div rcx
    imul rdx,10000000
    mov [rdi+16],rax
    mov [rdi+24],rdx
    ret

linux_timerfd_settime:
    test esi,~1 ; TFD_TIMER_ABSTIME somente
    jnz mem_einval
    mov r13d,esi
    mov r14,rdx
    mov r15,r10
    call fd_validar
    jc ep_ebadf
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],FD_TIMER64
    jne mem_einval
    mov rdi,r14
    mov esi,32
    mov edx,5
    call linux_validar_buffer
    jc ep_efault
    test r15,r15
    jz .capturar
    mov rdi,r15
    mov esi,32
    mov edx,7
    call linux_validar_buffer
    jc ep_efault
.capturar:
    mov rdi,r14
    call timerfd_ticks
    jc mem_einval
    push rax
    lea rdi,[r14+16]
    call timerfd_ticks
    pop r14
    jc mem_einval
    test rax,rax
    jz .prazo
    test r13d,r13d
    jnz .prazo
    inc rax ; tick atual pode estar prestes a ocorrer
    add rax,[rel ticks64]
.prazo:
    mov r13,rax
    test r15,r15
    jz .publicar
    mov rdi,r15
    call timerfd_snapshot ; entrada já copiada; permite sobreposição
.publicar:
    lea rbx,[rel timerfd_prazo]
    mov [rbx+r12*8],r13
    lea rbx,[rel timerfd_intervalo]
    mov [rbx+r12*8],r14
    lea rbx,[rel timerfd_pendente]
    mov qword [rbx+r12*8],0
    xor eax,eax
    ret

linux_timerfd_gettime:
    mov r14,rsi
    call fd_validar
    jc ep_ebadf
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],FD_TIMER64
    jne mem_einval
    mov rdi,r14
    mov esi,32
    mov edx,7
    call linux_validar_buffer
    jc ep_efault
    call timerfd_snapshot
    xor eax,eax
    ret

timerfd_read:
    cmp rdx,8
    jb mem_einval
    call timerfd_update
    lea rbx,[rel timerfd_pendente]
    cmp qword [rbx+r12*8],0
    je eventfd_eagain
    mov rdi,rsi
    mov esi,8
    mov edx,7
    call linux_validar_buffer
    jc ep_efault
    lea rbx,[rel timerfd_pendente]
    mov rax,[rbx+r12*8]
    mov [rdi],rax
    mov qword [rbx+r12*8],0
    mov eax,8
    ret

timerfd_ready:
    call timerfd_update
    lea rbx,[rel timerfd_pendente]
    xor eax,eax
    cmp qword [rbx+r12*8],0
    setne al
    ret

timerfd_fechar:
    lea rbx,[rel timerfd_prazo]
    mov qword [rbx+r12*8],0
    lea rbx,[rel timerfd_intervalo]
    mov qword [rbx+r12*8],0
    lea rbx,[rel timerfd_pendente]
    mov qword [rbx+r12*8],0
    ret

timerfd_final:
    lea rdi,[rel timerfd_prazo]
    mov ecx,FD_MAX*3
    xor eax,eax
    cld
    repe scasq
    jne falha64
    ret

section .bss align=8
timerfd_prazo: resq FD_MAX
timerfd_intervalo: resq FD_MAX
timerfd_pendente: resq FD_MAX
