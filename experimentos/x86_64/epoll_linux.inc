; Epoll de nível, timeout limitado single-thread, sobre pipe/eventfd/timerfd.
; Registros por (descrição alvo, número FD); 8 por epoll, sem nesting/ET/ONESHOT.
%define EP_REC64 16
%define EP_ROW64 (FD_MAX*EP_REC64)
%define EP_BYTES64 (FD_MAX*EP_ROW64)
section .text
bits 64

linux_epoll_create1:
    test edi,~0x80000
    jnz mem_einval
    mov r10d,edi
    xor r14d,r14d
    mov eax,FD_EPOLL64
    call fd_abrir_objeto
    test rax,rax
    js .fim
    lea ecx,[eax-3]
    lea rbx,[rel fd_cloexec]
    shr r10d,19
    mov [rbx+rcx],r10b
    lea rbx,[rel fd_mapa]
    movzx ecx,byte [rbx+rcx]
    lea rbx,[rel fd_flags]
    mov dword [rbx+rcx*4],2
.fim:
    ret

; RDI epfd, RSI op, RDX alvo, R10 struct epoll_event packed (12 bytes).
linux_epoll_ctl:
    mov r14d,esi
    mov r15,r10
    mov r11d,edx
    call fd_validar
    jc ep_ebadf
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],FD_EPOLL64
    jne mem_einval
    mov r13,r12
    mov edi,r11d
    call fd_validar
    jc ep_ebadf
    cmp r12,r13
    je mem_einval
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],2
    je .alvo_ok
    cmp byte [rbx+r12],3
    je .alvo_ok
    cmp byte [rbx+r12],FD_EVENT64
    je .alvo_ok
%ifdef NET64_LOCAL64
    cmp byte [rbx+r12],FD_UDP64
    je .alvo_ok
%ifdef TCP64_LOCAL64
    cmp byte [rbx+r12],FD_TCP64
    je .alvo_ok
%endif
%endif
    cmp byte [rbx+r12],FD_SOCKET64
    je .alvo_ok
    cmp byte [rbx+r12],FD_TIMER64
    jne ep_eperm
.alvo_ok:
    cmp r14d,1
    jb mem_einval
    cmp r14d,3
    ja mem_einval
    imul rax,r13,EP_ROW64
    lea rbx,[rel ep_reg]
    add rbx,rax
    xor r9d,r9d ; primeiro livre
    mov ecx,FD_MAX
.buscar:
    movzx eax,byte [rbx]
    test eax,eax
    jnz .ativo
    test r9,r9
    cmovz r9,rbx
    jmp .proximo
.ativo:
    dec eax
    cmp eax,r12d
    jne .proximo
    cmp [rbx+1],r11b
    je .encontrado
.proximo:
    add rbx,EP_REC64
    loop .buscar
    cmp r14d,1
    jne ep_enoent
    test r9,r9
    jz ep_enospc
    mov rbx,r9
    jmp .novo
.encontrado:
    cmp r14d,1
    je ep_eexist
    cmp r14d,2
    je .apagar
.novo:
    push rbx
    mov rdi,r15
    mov esi,12
    mov edx,5
    call linux_validar_buffer
    pop rbx
    jc ep_efault
    mov edx,[r15]
    test edx,~0x201d ; IN OUT ERR HUP RDHUP
    jnz mem_einval
    mov rax,[r15+4]
    mov [rbx+8],rax
    mov [rbx+4],edx
    lea eax,[r12+1]
    mov [rbx],al
    mov [rbx+1],r11b
    xor eax,eax
    ret
.apagar:
    mov qword [rbx],0
    mov qword [rbx+8],0
    xor eax,eax
    ret

; RDI epfd, RSI saída, RDX maxevents, R10 timeout.
linux_epoll_pwait:
    test r8,r8 ; máscara temporária não implementada
    jnz ep_enosys
    jmp linux_epoll_wait

; epoll_pwait2: timespec somente leitura, mesmo prazo PIT que epoll_wait.
linux_epoll_pwait2:
    test r8,r8
    jnz ep_enosys
    test r10,r10
    jz ep_enosys
    mov r12,rdi
    mov r13,rsi
    mov r14,rdx
    mov rdi,r10
    mov edx,5
    call espera_timespec_ns
    jc .erro
    call espera_ns_para_ms
    mov rdi,r12
    mov rsi,r13
    mov rdx,r14
    mov r10d,eax
    jmp linux_epoll_wait
.erro:
    ret

linux_epoll_wait:
    cmp edx,1
    jl mem_einval
    cmp edx,FD_MAX
    ja mem_einval
    mov r14,rsi
    mov r15d,edx
    mov eax,r10d
    call espera_prazo_ms
    jc .ret_erro
    mov r13,rax
    call fd_validar
    jc ep_ebadf
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],FD_EPOLL64
    jne mem_einval
    mov r11d,r12d
    mov rdi,r14
    imul esi,r15d,12
    mov edx,7
    call linux_validar_buffer
    jc ep_efault
    push r13 ; prazo de espera, preservado durante IRQ0
    imul rax,r11,EP_ROW64
    lea r13,[rel ep_reg]
    add r13,rax
.reiniciar:
    lea rbx,[rel ep_cursor]
    movzx r8d,byte [rbx+r11]
    xor r9d,r9d
    xor r10d,r10d
.loop:
    mov eax,r8d
    shl eax,4
    lea rsi,[r13+rax]
    movzx r12d,byte [rsi]
    test r12d,r12d
    jz .proximo
    dec r12d
    cmp r12d,FD_MAX
    jae falha64
    lea rbx,[rel fd_desc_refs]
    cmp byte [rbx+r12],0
    je falha64
    call ep_prontidao
    mov edx,[rsi+4]
    or edx,0x18 ; ERR/HUP sempre
    and eax,edx
    jz .proximo
    lea rdx,[r9+r9*2]
    mov [r14+rdx*4],eax
    mov rax,[rsi+8]
    mov [r14+rdx*4+4],rax
    inc r9d
.proximo:
    inc r8d
    and r8d,FD_MAX-1
    inc r10d
    cmp r9d,r15d
    jae .fim
    cmp r10d,FD_MAX
    jb .loop
.fim:
    lea rbx,[rel ep_cursor]
    mov [rbx+r11],r8b
    test r9d,r9d
    jnz .ret
    mov rax,[rel ticks64]
    cmp rax,[rsp]
    jae .ret
    sti
    hlt
    cli
    jmp .reiniciar
.ret:
    add rsp,8
    mov eax,r9d
.ret_erro:
    ret

; R12 descrição de pipe/eventfd; EAX máscara real. Preserva iteradores.
ep_prontidao:
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],2
    je .pipe_rd
    cmp byte [rbx+r12],3
    je .pipe_wr
%ifdef NET64_LOCAL64
    cmp byte [rbx+r12],FD_UDP64
    je udp64_ready
%ifdef TCP64_LOCAL64
    cmp byte [rbx+r12],FD_TCP64
    je tcp64_ready
%endif
%endif
    cmp byte [rbx+r12],FD_SOCKET64
    je socket_ready
    cmp byte [rbx+r12],FD_TIMER64
    je timerfd_ready
    cmp byte [rbx+r12],FD_EVENT64
    jne falha64
    lea rbx,[rel eventfd_cont]
    xor eax,eax
    cmp qword [rbx+r12*8],0
    je .efd_wr
    or eax,1
.efd_wr:
    cmp qword [rbx+r12*8],-2
    je .fim
    or eax,4
.fim:
    ret
.pipe_rd:
    xor eax,eax
    cmp byte [rel pipe_escritor],0
    jne .pipe_dados
    or eax,0x10
.pipe_dados:
    cmp qword [rel pipe_tamanho],0
    je .fim
    or eax,1
    ret
.pipe_wr:
    xor eax,eax
    cmp byte [rel pipe_leitor],0
    jne .pipe_espaco
    mov eax,8
    ret
.pipe_espaco:
    cmp qword [rel pipe_tamanho],PIPE_CAP
    jae .fim
    mov eax,4
    ret

; Último close da descrição: elimina registros alvo globalmente e sua
; própria linha (se era epoll). Preserva R12/R13/R14/R15 para dup2/close.
epoll_fechar_ref:
    lea edx,[r12+1]
    lea rbx,[rel ep_reg]
    mov ecx,FD_MAX*FD_MAX
.loop:
    cmp [rbx],dl
    jne .proximo
    mov qword [rbx],0
    mov qword [rbx+8],0
.proximo:
    add rbx,EP_REC64
    loop .loop
    imul rax,r12,EP_ROW64
    lea rdi,[rel ep_reg]
    add rdi,rax
    mov ecx,EP_ROW64/8
    xor eax,eax
    cld
    rep stosq
    lea rbx,[rel ep_cursor]
    mov byte [rbx+r12],0
    ret

epoll_final:
    lea rdi,[rel ep_reg]
    xor eax,eax
    mov ecx,EP_BYTES64/8
    cld
    repe scasq
    jne falha64
    cmp qword [rel ep_cursor],0
    jne falha64
    ret

ep_ebadf: mov rax,-9
    ret
ep_efault: mov rax,-14
    ret
ep_eexist: mov rax,-17
    ret
ep_enoent: mov rax,-2
    ret
ep_eperm: mov rax,-1
    ret
ep_enospc: mov rax,-28
    ret
ep_enosys: mov rax,-38
    ret

section .bss align=8
ep_reg: resb EP_BYTES64
ep_cursor: resb FD_MAX
