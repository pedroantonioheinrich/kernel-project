; Pipe anônimo não bloqueante de laboratório, 4 KiB, sem threads/escalonador.
section .text
bits 64
linux_pipe2:
    cmp rsi,0x800 ; O_NONBLOCK
    je .flags
    cmp rsi,0x80800 ; O_NONBLOCK|O_CLOEXEC
    jne mem_einval
.flags:
    mov r10,rsi
    cmp byte [rel pipe_leitor],0
    jne .emfile
    cmp byte [rel pipe_escritor],0
    jne .emfile
    mov esi,8
    mov edx,7
    call linux_validar_buffer
    jc .efault
    mov r15,rdi
    xor ecx,ecx
    xor edx,edx
.buscar:
    bt [rel fd_ativos],ecx
    jc .proximo
    inc edx
    cmp edx,2
    je .abrir
.proximo:
    inc ecx
    cmp ecx,FD_MAX
    jb .buscar
    jmp .emfile
.abrir:
    xor r14d,r14d
    mov eax,2
    call fd_abrir_objeto
    test rax,rax
    js falha64
    push rax
    xor r14d,r14d
    mov eax,3
    call fd_abrir_objeto
    test rax,rax
    js falha64
    mov r13d,eax
    pop r12
    mov edx,r10d
    shr edx,19
    and edx,1
    lea ecx,[r12d-3]
    lea rbx,[rel fd_cloexec]
    mov [rbx+rcx],dl
    lea rbx,[rel fd_mapa]
    movzx ecx,byte [rbx+rcx]
    lea rbx,[rel fd_flags]
    mov dword [rbx+rcx*4],0x800 ; reader NONBLOCK
    lea ecx,[r13d-3]
    lea rbx,[rel fd_cloexec]
    mov [rbx+rcx],dl
    lea rbx,[rel fd_mapa]
    movzx ecx,byte [rbx+rcx]
    lea rbx,[rel fd_flags]
    mov dword [rbx+rcx*4],0x801 ; writer NONBLOCK|WRONLY
    mov byte [rel pipe_leitor],1
    mov byte [rel pipe_escritor],1
    mov [r15],r12d
    mov [r15+4],r13d
    xor eax,eax
    ret
.emfile:
    mov rax,-24
    ret
.efault:
    mov rax,-14
    ret

; Chamado após validar fd, R12 índice, RSI buffer, RDX quantidade.
pipe_read:
    test rdx,rdx
    jz .zero
    mov r14,[rel pipe_tamanho]
    test r14,r14
    jnz .dados
    cmp byte [rel pipe_escritor],0
    je .zero
    mov rax,-11
    ret
.dados:
    cmp rdx,r14
    cmovb r14,rdx
    mov rdi,rsi
    mov rsi,r14
    mov edx,7
    call linux_validar_buffer
    jc .efault
    mov r12,[rel pipe_inicio]
    mov ebx,PIPE_BUFFER64
    mov rcx,r14
.copiar:
    mov al,[rbx+r12]
    stosb
    inc r12
    and r12,PIPE_CAP-1
    loop .copiar
    mov [rel pipe_inicio],r12
    sub [rel pipe_tamanho],r14
    mov rax,r14
    ret
.zero:
    xor eax,eax
    ret
.efault:
    mov rax,-14
    ret

pipe_write:
    cmp byte [rel pipe_leitor],0
    je .epipe
    test rdx,rdx
    jz .zero
    mov r14,PIPE_CAP
    sub r14,[rel pipe_tamanho]
    ; Escritas <= PIPE_BUF são atômicas; perfil não bloqueante.
    test r14,r14
    jz .eagain
    cmp rdx,PIPE_CAP
    ja .parcial
    cmp rdx,r14
    ja .eagain
.parcial:
    cmp rdx,r14
    cmovb r14,rdx
    mov rdi,rsi
    mov rsi,r14
    mov edx,5
    call linux_validar_buffer
    jc .efault
    mov rsi,rdi
    mov r12,[rel pipe_inicio]
    add r12,[rel pipe_tamanho]
    and r12,PIPE_CAP-1
    mov ebx,PIPE_BUFFER64
    mov rcx,r14
.copiar:
    lodsb
    mov [rbx+r12],al
    inc r12
    and r12,PIPE_CAP-1
    loop .copiar
    add [rel pipe_tamanho],r14
    mov rax,r14
    ret
.zero:
    xor eax,eax
    ret
.eagain:
    mov rax,-11
    ret
.epipe:
    mov rax,-32 ; sem entrega de SIGPIPE neste perfil
    ret
.efault:
    mov rax,-14
    ret

; EAX timeout em ms signed. 0 imediata; 1..10000ms por PIT no
; contexto sem outras threads; indefinida/multithread ainda não suportada.
espera_prazo_ms:
    test eax,eax
    js .sem_suporte
    jz .agora
    cmp eax,10000
    ja .invalido
    cmp byte [rel thread_modo],0
    jne .sem_suporte
    add eax,9
    xor edx,edx
    mov ecx,10
    div ecx
    inc eax ; não vence antes do próximo tick
    add rax,[rel ticks64]
    clc
    ret
.agora:
    mov rax,[rel ticks64]
    clc
    ret
.sem_suporte:
    mov rax,-38
    stc
    ret
.invalido:
    mov rax,-22
    stc
    ret

; Valida timespec de prova (0..10 s) e retorna ns ou errno com CF.
; RDI endereço, EDX permissão PTE 5 ou7; valida integral antes de ler.
espera_timespec_ns:
    mov esi,16
    call linux_validar_buffer
    jc .efault
    mov rax,[rdi]
    cmp rax,10
    ja .inval
    mov rcx,[rdi+8]
    cmp rcx,1000000000
    jae .inval
    imul rax,1000000000
    add rax,rcx
    mov rcx,10000000000
    cmp rax,rcx
    ja .inval
    clc
    ret
.efault:
    mov rax,-14
    stc
    ret
.inval:
    mov rax,-22
    stc
    ret

espera_ns_para_ms:
    add rax,999999
    xor edx,edx
    mov ecx,1000000
    div rcx
    ret

; ppoll bruto: timeout RW (Linux atualiza o restante), sem máscara de
; sinais temporária ou infinita. Antes de qualquer cópia valida ponteiro.
linux_ppoll:
    test r10,r10
    jnz .sem_suporte
    test rdx,rdx
    jz .sem_suporte
    mov r12,rdi
    mov r13,rsi
    mov r14,rdx
    mov rdi,rdx
    mov edx,7
    call espera_timespec_ns
    jc .fim
    push r14
    push rax
    push qword [rel ticks64]
    call espera_ns_para_ms
    mov rdi,r12
    mov rsi,r13
    mov edx,eax
    call linux_poll
    pop rdx ; ticks iniciais
    pop rsi ; timeout original ns
    pop rdi ; timespec
    test rax,rax
    js .fim
    push rax
    mov rax,[rel ticks64]
    sub rax,rdx
    cmp rax,1000
    jae .zerar
    imul rax,10000000
    cmp rax,rsi
    jae .zerar
    sub rsi,rax
    mov rax,rsi
    xor edx,edx
    mov ecx,1000000000
    div rcx
    mov [rdi],rax
    mov [rdi+8],rdx
    pop rax
    ret
.zerar:
    mov qword [rdi],0
    mov qword [rdi+8],0
    pop rax
.fim:
    ret
.sem_suporte:
    mov rax,-38
    ret

; poll(fd[], nfds, timeout), revents de 16 bits.
linux_poll:
    mov eax,edx
    call espera_prazo_ms
    jc .ret_erro
    mov r12,rax
    cmp rsi,FD_MAX
    ja mem_einval
    mov r13,rsi
    shl rsi,3
    mov edx,7
    call linux_validar_buffer
    jc .efault
    mov r8,rdi
    mov r9,r13
    push r12
.reiniciar:
    mov r14,r8
    mov r13,r9
    xor r15d,r15d
.loop:
    test r13,r13
    jz .fim
    mov word [r14+6],0
    movsxd rdi,dword [r14]
    test rdi,rdi
    js .proximo
    call fd_validar
    jc .invalido
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],1
    je .leitura
    cmp byte [rbx+r12],2
    je .pipe_leitura
    cmp byte [rbx+r12],3
    je .pipe_escrita
    cmp byte [rbx+r12],FD_EVENT64
    je .evento
%ifdef NET64_LOCAL64
    cmp byte [rbx+r12],FD_UDP64
    je .udp
%ifdef TCP64_LOCAL64
    cmp byte [rbx+r12],FD_TCP64
    je .tcp
%endif
%endif
    cmp byte [rbx+r12],FD_SOCKET64
    je .socket
    cmp byte [rbx+r12],FD_TIMER64
    je .timer
    jmp .invalido
%ifdef TCP64_LOCAL64
.tcp:
    call tcp64_ready
    jmp .socket_mask
%endif
.udp:
%ifdef NET64_LOCAL64
    call udp64_ready
    jmp .socket_mask
%endif
.socket:
    call socket_ready
.socket_mask:
    movzx edx,word [r14+4]
    or edx,0x18
    and eax,edx
    mov [r14+6],ax
    jmp .contar
.timer:
    call timerfd_ready
    test eax,eax
    jz .contar
    jmp .leitura
.evento:
    lea rbx,[rel eventfd_cont]
    mov rax,[rbx+r12*8]
    test rax,rax
    jz .evento_escrita
    test word [r14+4],1
    jz .evento_escrita
    or word [r14+6],1
.evento_escrita:
    cmp rax,-2
    je .contar
    test word [r14+4],4
    jz .contar
    or word [r14+6],4
    jmp .contar
.pipe_leitura:
    cmp byte [rel pipe_escritor],0
    jne .tem_escritor
    or word [r14+6],0x10 ; POLLHUP
.tem_escritor:
    cmp qword [rel pipe_tamanho],0
    je .contar
.leitura:
    test word [r14+4],1 ; POLLIN
    jz .contar
    or word [r14+6],1
    jmp .contar
.pipe_escrita:
    cmp byte [rel pipe_leitor],0
    je .pipe_erro
    cmp qword [rel pipe_tamanho],PIPE_CAP
    jae .contar
    test word [r14+4],4 ; POLLOUT
    jz .contar
    or word [r14+6],4
    jmp .contar
.pipe_erro:
    or word [r14+6],8 ; POLLERR
    jmp .contar
.invalido:
    or word [r14+6],0x20 ; POLLNVAL
.contar:
    cmp word [r14+6],0
    je .proximo
    inc r15
.proximo:
    add r14,8
    dec r13
    jmp .loop
.fim:
    test r15,r15
    jnz .ret
    mov rax,[rel ticks64]
    cmp rax,[rsp]
    jae .ret
    ; Nenhuma execução de usuário durante esta espera de uma VM single-thread.
    sti
    hlt
    cli
    jmp .reiniciar
.ret:
    add rsp,8
    mov rax,r15
.ret_erro:
    ret
.efault:
    mov rax,-14
    ret

ipc_final:
    call socket_final
%ifdef NET64_LOCAL64
    call udp64_final
%ifdef TCP64_LOCAL64
    call tcp64_final
%endif
%endif
    call eventfd_final
    call epoll_final
    call timerfd_final
    cmp byte [rel pipe_leitor],0
    jne falha64
    cmp byte [rel pipe_escritor],0
    jne falha64
    cmp qword [rel pipe_tamanho],0
    jne falha64
    mov edi,PIPE_BUFFER64
    mov ecx,PIPE_CAP/8
    xor eax,eax
    cld
    repe scasq
    jne falha64
    lea rsi,[rel msg_ipc]
    call texto64
    ret

section .rodata
msg_ipc db "FURYA64: PIPE2 READ WRITE POLL EAGAIN EOF HUP OK",10,0
section .data align=8
pipe_inicio dq 0
pipe_tamanho dq 0
pipe_leitor db 0
pipe_escritor db 0
