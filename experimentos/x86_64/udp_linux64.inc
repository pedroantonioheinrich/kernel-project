; Laboratório NET64 opt-in: quatro sockets UDP IPv4 privados, virtual.
; Somente gateway 10.0.2.2:69 ou peer de resposta aprendido por socket.
; Cache individual de um datagrama: multiplexação sem roubar pacotes.
%ifdef NET64_LOCAL64
%define UDP_SLOTS64 4
%define UDP_CACHE64 520
section .text
bits 64

; R12 descrição válida, EAX slot ativo 0..3.
udp64_slot:
    lea rbx,[rel fd_objeto]
    movzx eax,byte [rbx+r12]
    cmp eax,UDP_SLOTS64
    jae falha64
    movzx ecx,byte [rel udp64_aberto]
    bt ecx,eax
    jnc falha64
    ret

linux_socket_ip:
    cmp edi,2
    jne .af
%ifdef TCP64_LOCAL64
    cmp esi,0x801
    je tcp64_socket
    cmp esi,0x80801
    je tcp64_socket
%endif
    cmp edx,0
    je .tipo
    cmp edx,17
    jne .proto
.tipo:
    cmp esi,0x802
    je .flags
    cmp esi,0x80802
    jne mem_einval
.flags:
    cmp byte [abs RTL64_ESTADO+54],1
    jne .down
    call rtl64_renovar_idle
    push rsi
    mov edi,5
    call rtl64_chamar
    pop rsi
    test eax,eax
    js .down
    mov r11d,esi
    xor r14d,r14d
    movzx eax,byte [rel udp64_aberto]
.buscar:
    bt eax,r14d
    jnc .abrir
    inc r14d
    cmp r14d,UDP_SLOTS64
    jb .buscar
    jmp .emfile
.abrir:
    mov eax,FD_UDP64
    call fd_abrir_objeto
    test rax,rax
    js .ret
    push rax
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
    movzx eax,byte [rel udp64_aberto]
    bts eax,r14d
    mov [rel udp64_aberto],al
    lea rbx,[rel udp64_ports]
    ; Porta sequencial com wrap; não colide com nenhum slot ativo.
    movzx edx,word [rel udp64_next]
.proxima_porta:
    inc edx
    cmp edx,49215
    jbe .verificar
    mov edx,49153
.verificar:
    xor ecx,ecx
.scan:
    cmp [rbx+rcx*2],dx
    je .proxima_porta
    inc ecx
    cmp ecx,UDP_SLOTS64
    jb .scan
    mov [rel udp64_next],dx
    mov [rbx+r14*2],dx
    lea rbx,[rel udp64_peers]
    mov word [rbx+r14*2],0
%ifdef TCP64_LOCAL64
    mov [abs RTL64_REQ],r14w
    mov [abs RTL64_REQ+6],dx
    mov edi,15
    call rtl64_chamar
    test eax,eax
    jns .registrado
    cmp eax,-100
    jne falha64
.registrado:
%endif
    pop rax
.ret:
    ret
.busy:
    mov rax,-16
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
    test r10d,~0x4040
    jnz .flags
    cmp r9d,16
    jne mem_einval
    cmp rdx,512
    ja .msgsize
    mov r13,rsi
    mov r14,rdx
    mov r15,r8
    call udp64_slot
    mov r12d,eax
    mov rdi,r15
    mov esi,16
    mov edx,5
    call linux_validar_buffer
    jc .efault
    cmp word [rdi],2
    jne .af
    cmp dword [rdi+4],0x0202000a
    jne .denied
    mov ax,[rdi+2]
    ror ax,8
    mov [abs RTL64_REQ],ax
    mov rdi,r13
    mov rsi,r14
    mov edx,5
    call linux_validar_buffer
    jc .efault
    mov rsi,rdi
    lea rdi,[abs RTL64_REQ+8]
    mov rcx,r14
    cld
    rep movsb
    mov [abs RTL64_REQ+2],r14w
    lea rbx,[rel udp64_ports]
    mov ax,[rbx+r12*2]
    mov [abs RTL64_REQ+6],ax
    lea rbx,[rel udp64_peers]
    mov ax,[rbx+r12*2]
    mov [abs RTL64_REQ+4],ax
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
    test r10d,~0x62 ; MSG_PEEK|MSG_TRUNC|MSG_DONTWAIT
    jnz .flags
    mov r13,rdx
    mov r14,r8
    mov r15,r9
    call udp64_slot
    push r10 ; flags
    push rax ; slot solicitado
    push qword 0 ; comprimento do sockaddr a copiar
    mov r12,rsi
    mov eax,512
    cmp r13,rax
    cmova r13,rax
    mov rdi,r12
    mov rsi,r13
    mov edx,7
    call linux_validar_buffer
    jc .efault
    test r14,r14
    jz .receber ; addr NULL ignora addrlen
    test r15,r15
    jz .efault
    mov rdi,r15
    mov esi,4
    mov edx,7
    call linux_validar_buffer
    jc .efault
    mov esi,[r15]
    test esi,esi
    js .einval
    cmp esi,16
    jbe .validar_origem
    mov esi,16
.validar_origem:
    mov [rsp],rsi
    test esi,esi
    jz .receber
    mov rdi,r14
    mov edx,7
    call linux_validar_buffer
    jc .efault
.receber:
    mov edi,[rsp+8]
    call udp64_carregar
    test rax,rax
    js .ret
    mov r10,rax ; comprimento integral para MSG_TRUNC
    cmp r13,rax
    cmova r13,rax
    mov eax,[rsp+8]
    imul eax,UDP_CACHE64
    lea rbx,[abs RTL64_UDP_CACHE]
    add rbx,rax
    lea rsi,[rbx+8]
    mov rdi,r12
    mov rcx,r13
    cld
    rep movsb
    test r14,r14
    jz .sem_escrever
    mov ecx,[rsp]
    sub rsp,16
    mov word [rsp],2
    mov ax,[rbx+4]
    ror ax,8
    mov [rsp+2],ax
    mov dword [rsp+4],0x0202000a
    mov qword [rsp+8],0
    mov rsi,rsp
    mov rdi,r14
    cld
    rep movsb
    add rsp,16
    mov dword [r15],16 ; comprimento real mesmo com cópia truncada
.sem_escrever:
    test dword [rsp+16],2 ; PEEK mantém datagrama e prontidão
    jnz .resultado
    mov ecx,[rsp+8]
    movzx eax,byte [rel udp64_pendente]
    btr eax,ecx
    mov [rel udp64_pendente],al
    mov rdi,rbx
    mov ecx,UDP_CACHE64/8
    xor eax,eax
    cld
    rep stosq
.resultado:
    mov rax,r13
    test dword [rsp+16],0x20
    cmovnz rax,r10
.ret:
    add rsp,24
    ret
.flags:
    mov rax,-95
    ret
.efault:
    mov rax,-14
    jmp .ret
.einval:
    mov rax,-22
    jmp .ret

; Carregar até oito datagramas válidos do driver. Entregar ao cache
; correto por porta de destino, mesmo se outro socket fez a consulta.
; Um cache por slot: se cheio, preservar o primeiro e descartar o novo.
; EDI slot solicitado. Preserva RBX, R12-R15.
udp64_carregar:
    push rbx
    push r12
    push r13
    mov r12d,edi
    movzx eax,byte [rel udp64_pendente]
    bt eax,r12d
    jc .ja
    mov r13d,8
.loop:
    mov edi,3
    call rtl64_chamar
    cdqe
    test rax,rax
    js .ret
    movzx edx,word [abs RTL64_REQ_RX+6]
    xor ecx,ecx
    lea rbx,[rel udp64_ports]
.local:
    cmp [rbx+rcx*2],dx
    je .alvo
    inc ecx
    cmp ecx,UDP_SLOTS64
    jb .local
    jmp .proximo
.alvo:
    movzx eax,byte [rel udp64_aberto]
    bt eax,ecx
    jnc .proximo
    movzx edx,word [abs RTL64_REQ_RX+4]
    lea rbx,[rel udp64_peers]
    cmp word [rbx+rcx*2],0
    je .aprender
    cmp [rbx+rcx*2],dx
    jne .proximo
    jmp .pend
.aprender:
    mov [rbx+rcx*2],dx
.pend:
    movzx eax,byte [rel udp64_pendente]
    bt eax,ecx
    jc .proximo
    bts eax,ecx
    mov [rel udp64_pendente],al
    push rcx
    imul eax,ecx,UDP_CACHE64
    lea rdi,[abs RTL64_UDP_CACHE]
    add rdi,rax
    lea rsi,[abs RTL64_REQ_RX]
    mov ecx,UDP_CACHE64/8
    cld
    rep movsq
    pop rcx
    cmp ecx,r12d
    je .ja
.proximo:
    dec r13d
    jnz .loop
    mov rax,-11
    jmp .ret
.ja:
    imul eax,r12d,UDP_CACHE64
    lea rbx,[abs RTL64_UDP_CACHE]
    movzx eax,word [rbx+rax+2]
.ret:
    pop r13
    pop r12
    pop rbx
    ret

udp64_ready:
    push rsi
    push rdi
    push r8
    push r9
    push r10
    push r11
    call udp64_slot
    mov edi,eax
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
    call udp64_slot
    mov ecx,eax
    movzx eax,byte [rel udp64_aberto]
    btr eax,ecx
    mov [rel udp64_aberto],al
    movzx eax,byte [rel udp64_pendente]
    btr eax,ecx
    mov [rel udp64_pendente],al
    lea rbx,[rel udp64_ports]
%ifdef TCP64_LOCAL64
    mov dx,[rbx+rcx*2]
    mov [abs RTL64_REQ],cx
    mov [abs RTL64_REQ+6],dx
    push rcx
    mov edi,16
    call rtl64_chamar
    pop rcx
    test eax,eax
    jns .removido
    cmp eax,-100
    jne falha64
.removido:
%endif
    mov word [rbx+rcx*2],0
    lea rbx,[rel udp64_peers]
    mov word [rbx+rcx*2],0
    imul eax,ecx,UDP_CACHE64
    lea rdi,[abs RTL64_UDP_CACHE]
    add rdi,rax
    mov ecx,UDP_CACHE64/8
    xor eax,eax
    cld
    rep stosq
    cmp byte [rel udp64_aberto],0
    jne .ret
    lea rdi,[abs RTL64_REQ]
    mov ecx,520/8
    rep stosq
    lea rdi,[abs RTL64_REQ_RX]
    mov ecx,520/8
    rep stosq
%ifdef TCP64_LOCAL64
    mov edi,14
    call rtl64_chamar
%endif
.ret:
    ret
udp64_final:
    cmp byte [rel udp64_aberto],0
    jne falha64
    cmp byte [rel udp64_pendente],0
    jne falha64
    lea rdi,[abs RTL64_UDP_CACHE]
    mov ecx,UDP_CACHE64*UDP_SLOTS64/8
    xor eax,eax
    cld
    repe scasq
    jne falha64
    ret
section .data align=2
udp64_next dw 49152
udp64_aberto db 0
udp64_pendente db 0
udp64_ports: times UDP_SLOTS64 dw 0
udp64_peers: times UDP_SLOTS64 dw 0
%endif
