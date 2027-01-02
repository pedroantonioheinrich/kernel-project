%ifdef TCP64_LOCAL64
section .text
bits 64
; Uma conexão TCP e até quatro slots UDP via demultiplexação do driver.
tcp64_socket:
    cmp edx,0
    je .proto
    cmp edx,6
    jne .protocol
.proto:
    cmp byte [abs RTL64_ESTADO+54],1
    jne .down
    cmp byte [rel tcp64_aberto],0
    jne .busy
    call rtl64_renovar_idle
    push rsi
    mov edi,5
    call rtl64_chamar
    pop rsi
    test eax,eax
    js .down
    mov r11d,esi
    xor r14d,r14d
    mov eax,FD_TCP64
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
    mov byte [rel tcp64_aberto],1
.ret:
    ret
.protocol:
    mov rax,-93
    ret
.down:
    mov rax,-100
    ret
.busy:
    mov rax,-16
    ret
tcp64_fd:
    call fd_validar
    jc .bad
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],FD_TCP64
    jne .not_socket
    clc
    ret
.bad:
    mov rax,-9
    stc
    ret
.not_socket:
    mov rax,-95
    stc
    ret
tcp64_connect:
    call tcp64_fd
    jc .ret
    cmp edx,16
    jne mem_einval
    mov rdi,rsi
    mov esi,16
    mov edx,5
    call linux_validar_buffer
    jc tcp64_efault
    cmp word [rdi],2
    jne .af
    cmp dword [rdi+4],0x6402000a
    jne .denied
    mov ax,[rdi+2]
    ror ax,8
    cmp ax,8080
    je .porta_ok
%ifdef DNS64_LOCAL64
    cmp ax,53
    je .porta_ok
%endif
    jmp .denied
.porta_ok:
    mov [abs RTL64_REQ],ax
    mov edi,7
    call rtl64_chamar
    cdqe
.ret:
    ret
.af:
    mov rax,-97
    ret
.denied:
    mov rax,-13
    ret
tcp64_getsockopt:
    call tcp64_fd
    jc .ret
    cmp esi,1
    jne .opt
    cmp edx,4
    jne .opt
    mov r13,r10
    mov r14,r8
    mov rdi,r14
    mov esi,4
    mov edx,7
    call linux_validar_buffer
    jc tcp64_efault
    cmp dword [r14],4
    jb mem_einval
    mov rdi,r13
    mov esi,4
    mov edx,7
    call linux_validar_buffer
    jc tcp64_efault
    mov edi,12
    call rtl64_chamar
    test eax,eax
    js .neg
    mov [r13],eax
    mov dword [r14],4
    xor eax,eax
.ret:
    ret
.neg:
    cdqe
    ret
.opt:
    mov rax,-92
    ret
tcp64_sendto:
    test r10d,~0x4040
    jnz tcp64_flags
    or r8,r9
    jnz tcp64_flags
tcp64_write:
    mov r13,rsi
    mov r14,rdx
    mov eax,512
    cmp r14,rax
    cmova r14,rax
    mov rdi,r13
    mov rsi,r14
    mov edx,5
    call linux_validar_buffer
    jc tcp64_efault
    mov rsi,r13
    lea rdi,[abs RTL64_REQ+8]
    mov rcx,r14
    cld
    rep movsb
    mov [abs RTL64_REQ+2],r14w
    mov edi,9
    call rtl64_chamar
    cdqe
    ret
tcp64_recvfrom:
    test r10d,~0x42
    jnz tcp64_flags
    or r8,r9
    jnz tcp64_flags
    and r10d,2
    jmp tcp64_read_flags
tcp64_read:
    xor r10d,r10d
tcp64_read_flags:
    mov r13,rsi
    mov r14,rdx
    mov eax,512
    cmp r14,rax
    cmova r14,rax
    mov rdi,r13
    mov rsi,r14
    mov edx,7
    call linux_validar_buffer
    jc tcp64_efault
    mov [abs RTL64_REQ+2],r14w
    mov [abs RTL64_REQ+4],r10w
    mov edi,10
    call rtl64_chamar
    cdqe
    test rax,rax
    jle .ret
    mov rcx,rax
    lea rsi,[abs RTL64_REQ+8]
    mov rdi,r13
    cld
    rep movsb
.ret:
    ret
tcp64_shutdown:
    cmp esi,2
    ja mem_einval
    cmp esi,1
    jne tcp64_flags
    mov edi,13
    call rtl64_chamar
    cdqe
    ret
tcp64_ebadf:
    mov rax,-9
    ret
tcp64_efault:
    mov rax,-14
    ret
tcp64_flags:
    mov rax,-95
    ret
tcp64_ready:
    push rdi
    push rsi
    push r8
    push r9
    push r10
    push r11
    mov edi,8
    call rtl64_chamar
    test eax,eax
    jns .ok
    mov eax,8
.ok:
    pop r11
    pop r10
    pop r9
    pop r8
    pop rsi
    pop rdi
    ret
tcp64_fechar:
    mov edi,11
    call rtl64_chamar
    mov byte [rel tcp64_aberto],0
    lea rdi,[abs RTL64_REQ]
    xor eax,eax
    mov ecx,520/8
    cld
    rep stosq
    ret
tcp64_final:
    cmp byte [rel tcp64_aberto],0
    jne falha64
    ret
section .data
tcp64_aberto db 0
%endif
