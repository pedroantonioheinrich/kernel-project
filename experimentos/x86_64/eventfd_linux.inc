; eventfd2 Linux: contador de 64 bits por descrição aberta (não por alias).
; Apenas NONBLOCK; nenhum estado do host, nenhuma espera em CPL0.
%define EFD_FLAGS64 0x80801
section .text
bits 64
linux_eventfd2:
    test esi,~EFD_FLAGS64
    jnz mem_einval
    test esi,0x800
    jz .sem_bloqueio
    mov r15d,edi
    mov r10d,esi
    xor r14d,r14d
    mov eax,FD_EVENT64
    call fd_abrir_objeto
    test rax,rax
    js .fim
    lea ecx,[eax-3]
    lea rbx,[rel fd_cloexec]
    mov edx,r10d
    shr edx,19
    and edx,1
    mov [rbx+rcx],dl
    lea rbx,[rel fd_mapa]
    movzx ecx,byte [rbx+rcx]
    lea rbx,[rel fd_flags]
    mov dword [rbx+rcx*4],0x802 ; O_RDWR | O_NONBLOCK
    lea rbx,[rel eventfd_cont]
    cmp qword [rbx+rcx*8],0
    jne falha64
    mov [rbx+rcx*8],r15
    lea rbx,[rel eventfd_sem]
    cmp byte [rbx+rcx],0
    jne falha64
    and r10d,1
    mov [rbx+rcx],r10b
.fim:
    ret
.sem_bloqueio:
    mov rax,-38
    ret

; R12 descrição validada, RSI buffer, RDX bytes.
eventfd_read:
    cmp rdx,8
    jb mem_einval
    lea rbx,[rel eventfd_cont]
    mov r14,[rbx+r12*8]
    test r14,r14
    jz eventfd_eagain
    mov rdi,rsi
    mov esi,8
    mov edx,7
    call linux_validar_buffer
    jc eventfd_efault
    lea rbx,[rel eventfd_sem]
    cmp byte [rbx+r12],0
    je .normal
    mov rax,1
    dec r14
    jmp .publicar
.normal:
    mov rax,r14
    xor r14d,r14d
.publicar:
    mov [rdi],rax
    lea rbx,[rel eventfd_cont]
    mov [rbx+r12*8],r14
    mov eax,8
    ret

eventfd_write:
    cmp rdx,8
    jne mem_einval
    mov rdi,rsi
    mov esi,8
    mov edx,5
    call linux_validar_buffer
    jc eventfd_efault
    mov rax,[rdi]
    cmp rax,-1
    je mem_einval
    lea rbx,[rel eventfd_cont]
    add rax,[rbx+r12*8]
    jc eventfd_eagain
    cmp rax,-1
    je eventfd_eagain
    mov [rbx+r12*8],rax
    mov eax,8
    ret

eventfd_eagain:
    mov rax,-11
    ret
eventfd_efault:
    mov rax,-14
    ret

eventfd_fechar:
    lea rbx,[rel eventfd_cont]
    mov qword [rbx+r12*8],0
    lea rbx,[rel eventfd_sem]
    mov byte [rbx+r12],0
    ret

eventfd_final:
    lea rbx,[rel eventfd_cont]
    lea rdx,[rel eventfd_sem]
    xor ecx,ecx
.loop:
    cmp qword [rbx+rcx*8],0
    jne falha64
    cmp byte [rdx+rcx],0
    jne falha64
    inc ecx
    cmp ecx,FD_MAX
    jb .loop
    ret

section .bss align=8
eventfd_cont: resq FD_MAX
eventfd_sem: resb FD_MAX
