; Pipe anônimo não bloqueante de laboratório, 4 KiB, sem threads/escalonador.
%define PIPE_CAP 4096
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
    lea rbx,[rel pipe_buffer]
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
    lea rbx,[rel pipe_buffer]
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

; poll(fd[], nfds, timeout=0), revents de 16 bits.
linux_poll:
    test rdx,rdx
    jnz mem_einval
    cmp rsi,FD_MAX
    ja mem_einval
    mov r13,rsi
    shl rsi,3
    mov edx,7
    call linux_validar_buffer
    jc .efault
    mov r14,rdi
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
    cmp byte [rbx+r12],FD_TIMER64
    je .timer
    jmp .invalido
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
    mov rax,r15
    ret
.efault:
    mov rax,-14
    ret

ipc_final:
    call eventfd_final
    call epoll_final
    call timerfd_final
    cmp byte [rel pipe_leitor],0
    jne falha64
    cmp byte [rel pipe_escritor],0
    jne falha64
    cmp qword [rel pipe_tamanho],0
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
section .bss align=4096
alignb 4096
pipe_buffer: resb PIPE_CAP
