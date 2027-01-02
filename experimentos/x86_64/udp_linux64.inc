; Laboratório NET64 opt-in: um socket UDP IPv4 não conectado, virtual.
; Apenas gateway 10.0.2.2:69/porta de resposta TFTP, sem tráfego externo.
; Buffer supervisor de 512 bytes; valida todas as páginas antes de copiar.
%ifdef NET64_LOCAL64
section .text
bits 64
linux_socket_ip:
    cmp edi,2 ; AF_INET
    jne .af
    cmp edx,0
    je .tipo
    cmp edx,17
    jne .proto
.tipo:
    cmp esi,0x802 ; SOCK_DGRAM | NONBLOCK
    je .flags
    cmp esi,0x80802
    jne mem_einval
.flags:
    cmp byte [rel rtl64_resultado+54],1
    jne .down
    cmp byte [rel udp64_aberto],0
    jne .emfile
    mov r11d,esi
    xor r14d,r14d
    mov eax,FD_UDP64
    call fd_abrir_objeto
    test rax,rax
    js .ret
    lea ecx,[eax-3]
    lea rbx,[rel fd_cloexec]
    mov edx,r11d
    shr edx,19
    and edx,1
    mov [rbx+rcx],dl
    lea rbx,[rel fd_mapa]
    movzx ecx,byte [rbx+rcx]
    lea rbx,[rel fd_flags]
    mov dword [rbx+rcx*4],0x802
    mov byte [rel udp64_aberto],1
    mov byte [rel udp64_pendente],0
    mov dx,[rel udp64_porta]
    inc dx
    cmp dx,49215
    jbe .porta
    mov dx,49153
.porta:
    mov [rel udp64_porta],dx
    mov word [rel rtl64_resultado+52],0 ; não herda peer de FD anterior
.ret:
    ret
.af:
    mov rax,-97
    ret
.proto:
    mov rax,-93
    ret
.down:
    mov rax,-100
    ret
.emfile:
    mov rax,-24
    ret

udp64_sendto:
    test r10d,~0x4040 ; MSG_DONTWAIT/NOSIGNAL
    jnz .flags
    cmp r9d,16
    jne mem_einval
    cmp rdx,512
    ja .msgsize
    mov r13,rsi
    mov r14,rdx
    mov r15,r8
    mov rdi,r15
    mov esi,16
    mov edx,5
    call linux_validar_buffer
    jc .efault
    cmp word [rdi],2
    jne .af
    cmp dword [rdi+4],0x0202000a ; 10.0.2.2
    jne .denied
    mov ax,[rdi+2]
    ror ax,8
    mov [rel rtl64_req],ax
    mov rdi,r13
    mov rsi,r14
    mov edx,5
    call linux_validar_buffer
    jc .efault
    mov rsi,rdi
    lea rdi,[rel rtl64_req+8]
    mov rcx,r14
    cld
    rep movsb
    mov [rel rtl64_req+2],r14w
    mov ax,[rel udp64_porta]
    mov [rel rtl64_req+6],ax
    mov edi,2
    call rtl64_chamar
    cdqe
    ret
.flags:
    mov rax,-95
    ret
.msgsize:
    mov rax,-90
    ret
.af:
    mov rax,-97
    ret
.denied:
    mov rax,-13
    ret
.efault:
    mov rax,-14
    ret

udp64_recvfrom:
    test r10d,~0x40
    jnz .flags
    mov r12,rsi
    mov r13,rdx
    mov r14,r8
    mov r15,r9
    mov eax,512
    cmp r13,rax
    cmova r13,rax
    mov rdi,r12
    mov rsi,r13
    mov edx,7
    call linux_validar_buffer
    jc .efault
    test r14,r14
    jz .sem_origem
    test r15,r15
    jz .efault
    mov rdi,r15
    mov esi,4
    mov edx,7
    call linux_validar_buffer
    jc .efault
    cmp dword [r15],16
    jb mem_einval
    mov rdi,r14
    mov esi,16
    mov edx,7
    call linux_validar_buffer
    jc .efault
    jmp .receber
.sem_origem:
    test r15,r15
    jnz .efault
.receber:
    call udp64_carregar
    test rax,rax
    js .ret
    cmp r13,rax
    cmova r13,rax
    lea rsi,[rel rtl64_req_rx+8]
    mov rdi,r12
    mov rcx,r13
    cld
    rep movsb
    test r14,r14
    jz .sem_escrever
    mov word [r14],2
    mov ax,[rel rtl64_req_rx+4]
    ror ax,8
    mov [r14+2],ax
    mov dword [r14+4],0x0202000a
    mov qword [r14+8],0
    mov dword [r15],16
.sem_escrever:
    mov byte [rel udp64_pendente],0
    mov rax,r13
.ret:
    ret
.flags:
    mov rax,-95
    ret
.efault:
    mov rax,-14
    ret

; Cache de uma datagrama; poll/epoll não consomem dados para aplicação.
udp64_carregar:
    cmp byte [rel udp64_pendente],0
    jne .ja
    mov ax,[rel udp64_porta]
    mov [rel rtl64_req_rx+6],ax
    mov edi,3
    call rtl64_chamar
    cdqe
    test rax,rax
    js .ret
    mov byte [rel udp64_pendente],1
.ja:
    movzx eax,word [rel rtl64_req_rx+2]
.ret:
    ret

; Preserva RSI, R8-R15 e RDI usados pelos iteradores de poll/epoll.
udp64_ready:
    push rsi
    push rdi
    push r8
    push r9
    push r10
    push r11
    call udp64_carregar
    xor ebx,ebx
    test rax,rax
    js .erro_rx
    or ebx,1
    jmp .tx
.erro_rx:
    cmp rax,-11
    je .tx
    or ebx,8
.tx:
    push rbx
    mov edi,5
    call rtl64_chamar
    pop rbx
    test eax,eax
    js .erro_tx
    jz .fim
    or ebx,4
    jmp .fim
.erro_tx:
    or ebx,8
.fim:
    mov eax,ebx
    pop r11
    pop r10
    pop r9
    pop r8
    pop rdi
    pop rsi
    ret

udp64_fechar:
    mov byte [rel udp64_aberto],0
    mov byte [rel udp64_pendente],0
    mov word [rel rtl64_resultado+52],0
    lea rdi,[rel rtl64_req]
    mov ecx,520/8
    xor eax,eax
    cld
    rep stosq
    lea rdi,[rel rtl64_req_rx]
    mov ecx,520/8
    rep stosq
    ret
udp64_final:
    cmp byte [rel udp64_aberto],0
    jne falha64
    cmp byte [rel udp64_pendente],0
    jne falha64
    ret
section .data align=2
udp64_porta dw 49152
udp64_aberto db 0
udp64_pendente db 0
%endif
