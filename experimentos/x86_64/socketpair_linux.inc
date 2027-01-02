; AF_UNIX SOCK_STREAM|SOCK_NONBLOCK, um par privado, 2 filas de 4 KiB.
; Nenhuma comunicação externa, sem SCM_RIGHTS ou bloqueio.
%define SOCK_CAP64 4096
section .text
bits 64

socketpair_iniciar:
    mov edi,SOCK_BASE64
    mov ecx,SOCK_CAP64*2/8
    xor eax,eax
    cld
    rep stosq
    ret

; socketpair(domain, type, protocol, sv[2]).
linux_socketpair:
    cmp edi,1 ; AF_UNIX
    jne .af
    test edx,edx
    jnz .proto
    cmp esi,0x801 ; STREAM|NONBLOCK
    je .flags
    cmp esi,0x80801 ; +CLOEXEC
    jne mem_einval
.flags:
    mov r11d,esi
    mov rdi,r10
    mov esi,8
    mov edx,7
    call linux_validar_buffer
    jc .efault
    mov r15,rdi
    cmp byte [rel sock_vivos],0
    jne .emfile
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
    mov eax,FD_SOCKET64
    call fd_abrir_objeto
    test rax,rax
    js falha64
    push rax
    mov r14d,1
    mov eax,FD_SOCKET64
    call fd_abrir_objeto
    test rax,rax
    js falha64
    mov r13d,eax
    pop r12
    mov edx,r11d
    shr edx,19
    and edx,1
    lea ecx,[r12d-3]
    lea rbx,[rel fd_cloexec]
    mov [rbx+rcx],dl
    lea rbx,[rel fd_mapa]
    movzx ecx,byte [rbx+rcx]
    lea rbx,[rel fd_flags]
    mov dword [rbx+rcx*4],0x802 ; RDWR | NONBLOCK
    lea ecx,[r13d-3]
    lea rbx,[rel fd_cloexec]
    mov [rbx+rcx],dl
    lea rbx,[rel fd_mapa]
    movzx ecx,byte [rbx+rcx]
    lea rbx,[rel fd_flags]
    mov dword [rbx+rcx*4],0x802
    mov byte [rel sock_rd_fechado],0
    mov byte [rel sock_wr_fechado],0
    mov byte [rel sock_vivos],3
    mov [r15],r12d
    mov [r15+4],r13d
    xor eax,eax
    ret
.af:
    mov rax,-97 ; EAFNOSUPPORT
    ret
.proto:
    mov rax,-93 ; EPROTONOSUPPORT
    ret
.emfile:
    mov rax,-24
    ret
.efault:
    mov rax,-14
    ret

; R12 descrição; índice 0/1 em ECX, par oposto EDX.
socket_lado:
    lea rbx,[rel fd_objeto]
    movzx ecx,byte [rbx+r12]
    cmp ecx,1
    ja falha64
    movzx eax,byte [rel sock_vivos]
    bt eax,ecx
    jnc falha64
    mov edx,ecx
    xor edx,1
    ret

; Estado local: EAX bits 1 EOF, 2 escrita fechada, 4 peer fechado.
socket_estado:
    call socket_lado
    xor eax,eax
    movzx ebx,byte [rel sock_vivos]
    bt ebx,edx
    jc .peer_vivo
    mov eax,7
    ret
.peer_vivo:
    movzx ebx,byte [rel sock_rd_fechado]
    bt ebx,ecx
    jc .rd
    movzx ebx,byte [rel sock_wr_fechado]
    bt ebx,edx
    jnc .wr
.rd:
    or eax,1
.wr:
    movzx ebx,byte [rel sock_wr_fechado]
    bt ebx,ecx
    jc .wr_fechado
    movzx ebx,byte [rel sock_rd_fechado]
    bt ebx,edx
    jnc .estado_fim
.wr_fechado:
    or eax,2
.estado_fim:
    ret

socket_read:
    xor r11d,r11d ; read() não usa MSG_PEEK.
socket_read_ou_peek:
    test rdx,rdx
    jz .zero
    mov r14,rdx
    call socket_estado
    mov r13d,ecx
    lea rbx,[rel sock_tamanho]
    mov rdx,[rbx+r13*8]
    test rdx,rdx
    jnz .dados
    test eax,1
    jnz .zero
    mov rax,-11
    ret
.dados:
    cmp r14,rdx
    cmova r14,rdx
    mov rdi,rsi
    mov rsi,r14
    mov edx,7
    call linux_validar_buffer
    jc .efault
    lea rbx,[rel sock_inicio]
    mov r12,[rbx+r13*8]
    mov ebx,r13d
    shl ebx,12
    add ebx,SOCK_BASE64
    mov rcx,r14
.copiar:
    mov al,[rbx+r12]
    stosb
    inc r12
    and r12,SOCK_CAP64-1
    loop .copiar
    test r11d,2
    jnz .ret
    lea rbx,[rel sock_inicio]
    mov [rbx+r13*8],r12
    lea rbx,[rel sock_tamanho]
    sub [rbx+r13*8],r14
.ret:
    mov rax,r14
    ret
.zero:
    xor eax,eax
    ret
.efault:
    mov rax,-14
    ret

socket_write:
    test rdx,rdx
    jz .zero
    mov r14,rdx
    call socket_estado
    mov r13d,edx ; destino é fila de recepção do par
    test eax,2
    jnz .epipe
    lea rbx,[rel sock_tamanho]
    mov eax,SOCK_CAP64
    sub rax,[rbx+r13*8]
    jz .eagain
    cmp r14,rax
    cmova r14,rax
    mov rdi,rsi
    mov rsi,r14
    mov edx,5
    call linux_validar_buffer
    jc .efault
    mov rsi,rdi
    lea rbx,[rel sock_inicio]
    mov r12,[rbx+r13*8]
    lea rbx,[rel sock_tamanho]
    add r12,[rbx+r13*8]
    and r12,SOCK_CAP64-1
    mov ebx,r13d
    shl ebx,12
    add ebx,SOCK_BASE64
    mov rcx,r14
.copiar:
    lodsb
    mov [rbx+r12],al
    inc r12
    and r12,SOCK_CAP64-1
    loop .copiar
    lea rbx,[rel sock_tamanho]
    add [rbx+r13*8],r14
    mov rax,r14
    ret
.zero:
    xor eax,eax
    ret
.epipe:
    mov rax,-32
    ret
.eagain:
    mov rax,-11
    ret
.efault:
    mov rax,-14
    ret

; sendto/recvfrom de stream ligado: NULL endereço, flags limitados.
socket_fd_validar:
    call fd_validar
    jc .ebadf
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],FD_SOCKET64
    jne .notsock
    clc
    ret
.ebadf:
    mov rax,-9
    stc
    ret
.notsock:
    mov rax,-88
    stc
    ret
linux_sendto:
%ifdef NET64_LOCAL64
    call fd_validar
    jc .udp_bad
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],FD_UDP64
    je udp64_sendto
%ifdef TCP64_LOCAL64
    cmp byte [rbx+r12],FD_TCP64
    je tcp64_sendto
%endif
%endif
    call socket_fd_validar
    jc .ret
    test r10d,~0x4040 ; MSG_DONTWAIT | MSG_NOSIGNAL
    jnz .flags
    test r8,r8
    jnz .dest
    test r9d,r9d
    jnz .dest
    jmp socket_write
.dest:
    mov rax,-106 ; EISCONN
    ret
.flags:
    mov rax,-95
.ret:
    ret
%ifdef NET64_LOCAL64
.udp_bad:
    mov rax,-9
    ret
%endif
linux_recvfrom:
%ifdef NET64_LOCAL64
    call fd_validar
    jc .udp_bad
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],FD_UDP64
    je udp64_recvfrom
%ifdef TCP64_LOCAL64
    cmp byte [rbx+r12],FD_TCP64
    je tcp64_recvfrom
%endif
%endif
    call socket_fd_validar
    jc .ret
    test r10d,~0x42 ; MSG_DONTWAIT | MSG_PEEK
    jnz .flags
    test r8,r8
    jnz .flags ; endereço remoto não exposto neste perfil privado
    test r9,r9
    jnz .flags
    mov r11d,r10d
    jmp socket_read_ou_peek
.flags:
    mov rax,-95
.ret:
    ret
%ifdef NET64_LOCAL64
.udp_bad:
    mov rax,-9
    ret
%endif
linux_shutdown:
%ifdef TCP64_LOCAL64
    call fd_validar
    jc tcp64_ebadf
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],FD_TCP64
    je tcp64_shutdown
%endif
    call socket_fd_validar
    jc .ret
    cmp esi,2
    ja mem_einval
    call socket_lado
    cmp esi,1
    je .wr
    movzx eax,byte [rel sock_rd_fechado]
    bts eax,ecx
    mov [rel sock_rd_fechado],al
    cmp esi,2
    jne .ok
.wr:
    movzx eax,byte [rel sock_wr_fechado]
    bts eax,ecx
    mov [rel sock_wr_fechado],al
.ok:
    xor eax,eax
.ret:
    ret

; Preserva iteradores do poll/epoll R8..R15 e RSI.
socket_ready:
    call socket_estado
    mov edi,eax
    xor eax,eax
    test edi,1
    jz .dados
    or eax,0x2001 ; POLLRDHUP e EOF legível
.dados:
    lea rbx,[rel sock_tamanho]
    cmp qword [rbx+rcx*8],0
    je .escrita
    or eax,1
.escrita:
    test edi,2
    jnz .wakeup ; escrita não bloqueará: EPIPE
    cmp qword [rbx+rdx*8],SOCK_CAP64
    jae .hup
.wakeup:
    or eax,4
.hup:
    test edi,4
    jnz .hup_set
    and edi,3
    cmp edi,3
    jne .fim
.hup_set:
    or eax,0x10
.fim:
    ret

; Último close: descarta somente a fila de recepção do lado fechado,
; preserva bytes enviados ao outro extremo até read/EOF. Apaga a própria fila.
socket_fechar:
    call socket_lado
    movzx eax,byte [rel sock_vivos]
    btr eax,ecx
    mov [rel sock_vivos],al
    movzx eax,byte [rel sock_rd_fechado]
    btr eax,ecx
    mov [rel sock_rd_fechado],al
    movzx eax,byte [rel sock_wr_fechado]
    btr eax,ecx
    mov [rel sock_wr_fechado],al
    lea rbx,[rel sock_inicio]
    mov qword [rbx+rcx*8],0
    lea rbx,[rel sock_tamanho]
    mov qword [rbx+rcx*8],0
    mov edi,ecx
    shl edi,12
    add edi,SOCK_BASE64
    mov ecx,SOCK_CAP64/8
    xor eax,eax
    cld
    rep stosq
    ret

socket_final:
    cmp byte [rel sock_rd_fechado],0
    jne falha64
    cmp byte [rel sock_wr_fechado],0
    jne falha64
    cmp byte [rel sock_vivos],0
    jne falha64
    cmp qword [rel sock_inicio],0
    jne falha64
    cmp qword [rel sock_inicio+8],0
    jne falha64
    cmp qword [rel sock_tamanho],0
    jne falha64
    cmp qword [rel sock_tamanho+8],0
    jne falha64
    mov edi,SOCK_BASE64
    mov ecx,SOCK_CAP64*2/8
    xor eax,eax
    cld
    repe scasq
    jne falha64
    ret
section .data align=8
sock_inicio: dq 0,0
sock_tamanho: dq 0,0
sock_vivos: db 0
sock_rd_fechado: db 0
sock_wr_fechado: db 0

section .text
bits 64
; Metadados de sockets. SO_TYPE/DOMAIN/PROTOCOL, SO_ERROR.
; TCP consulta erro latente real, AF_UNIX/UDP sem fila de erros assíncrona.
; EFAULT antes de resetar SO_ERROR; comprimento de opção >=4.
linux_getsockopt:
    call fd_validar
    jc .bad
    lea rbx,[rel fd_tipo]
    movzx eax,byte [rbx+r12]
    mov r13d,1 ; tipo STREAM
    mov r14d,1 ; AF_UNIX
    xor r15d,r15d ; protocolo
    cmp eax,FD_SOCKET64
    je .tipo
%ifdef NET64_LOCAL64
    mov r14d,2
    cmp eax,FD_UDP64
    jne .tcp
    mov r13d,2
    mov r15d,17
    jmp .tipo
.tcp:
%ifdef TCP64_LOCAL64
    cmp eax,FD_TCP64
    jne .notsock
    mov r15d,6
    cmp esi,1
    jne .opt
    cmp edx,4
    je tcp64_getsockopt
    jmp .tipo
%endif
%endif
    jmp .notsock
.tipo:
    cmp esi,1
    jne .opt
    cmp edx,3
    je .valor
    cmp edx,39
    je .dominio
    cmp edx,38
    je .protocolo
    cmp edx,4
    jne .opt
    xor r13d,r13d
    jmp .valor
.dominio:
    mov r13d,r14d
    jmp .valor
.protocolo:
    mov r13d,r15d
.valor:
    mov r14,r10
    mov r15,r8
    mov rdi,r15
    mov esi,4
    mov edx,7
    call linux_validar_buffer
    jc .fault
    cmp dword [r15],4
    jb mem_einval
    mov rdi,r14
    mov esi,4
    mov edx,7
    call linux_validar_buffer
    jc .fault
    mov [r14],r13d
    mov dword [r15],4
    xor eax,eax
    ret
.opt:
    mov rax,-92
    ret
.bad:
    mov rax,-9
    ret
.notsock:
    mov rax,-88
    ret
.fault:
    mov rax,-14
    ret

; getsockname/getpeername. EAX=0/1, FD RDI, addr RSI, socklen* RDX.
; Constrói sockaddr exclusivamente em pilha supervisor. Cópia parcial
; quando cap<16 (AF_INET) ou <2 (UNIX sem nome); len recebe tamanho real.
linux_sockname:
    mov r15d,eax
    mov r13,rsi
    mov r14,rdx
    call fd_validar
    jc .bad
    sub rsp,16
    xor eax,eax
    mov [rsp],rax
    mov [rsp+8],rax
    lea rbx,[rel fd_tipo]
    movzx eax,byte [rbx+r12]
    cmp eax,FD_SOCKET64
    jne .ip
    mov word [rsp],1
    mov r15d,2
    jmp .entregar
.ip:
%ifdef NET64_LOCAL64
    cmp eax,FD_UDP64
    jne .tcp
    test r15d,r15d
    jnz .notconn
    cmp byte [abs RTL64_ESTADO+54],1
    jne .down
    call udp64_slot
    lea rbx,[rel udp64_ports]
    mov ax,[rbx+rax*2]
    ror ax,8
    mov [rsp+2],ax
    mov eax,[abs RTL64_ESTADO+32]
    mov [rsp+4],eax
    jmp .inet
.tcp:
%ifdef TCP64_LOCAL64
    cmp eax,FD_TCP64
    jne .notsock
    mov edi,20
    call rtl64_chamar
    test eax,eax
    js .neg
    test r15d,r15d
    jnz .peer
    mov ax,[abs RTL64_REQ]
    ror ax,8
    mov [rsp+2],ax
    mov eax,[abs RTL64_REQ+8]
    mov [rsp+4],eax
    jmp .inet
.peer:
    mov ax,[abs RTL64_REQ+4]
    test ax,ax
    jz .notconn
    ror ax,8
    mov [rsp+2],ax
    mov dword [rsp+4],0x6402000a
.inet:
    mov word [rsp],2
    mov r15d,16
    jmp .entregar
%else
.inet:
    mov word [rsp],2
    mov r15d,16
    jmp .entregar
%endif
%endif
.notsock:
    mov rax,-88
    jmp .fim
.down:
    mov rax,-100
    jmp .fim
.notconn:
    mov rax,-107
    jmp .fim
.neg:
    cdqe
    jmp .fim
.entregar:
    mov rdi,r14
    mov esi,4
    mov edx,7
    call linux_validar_buffer
    jc .fault
    mov esi,[r14]
    cmp esi,r15d
    cmova esi,r15d
    mov rdi,r13
    mov edx,7
    call linux_validar_buffer
    jc .fault
    mov rcx,rsi
    mov rsi,rsp
    cld
    rep movsb
    mov [r14],r15d
    xor eax,eax
.fim:
    add rsp,16
    ret
.bad:
    mov rax,-9
    ret
.fault:
    mov rax,-14
    jmp .fim
