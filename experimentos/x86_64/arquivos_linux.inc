; Ramfs somente leitura de laboratório; 8 descritores privados (fd 3..10).
; Nenhum acesso a arquivos do host, dispositivos, rede ou disco físico.
%define FD_MAX 8
section .text
bits 64
fd_validar:
    cmp rdi,3
    jb .erro
    cmp rdi,3+FD_MAX
    jae .erro
    lea r12,[rdi-3]
    bt [rel fd_ativos],r12d
    jnc .erro
    clc
    ret
.erro:
    stc
    ret

linux_openat:
    cmp rdi,-100 ; AT_FDCWD
    jne .ebadf
    cmp rdx,0 ; O_RDONLY
    je .flags
    cmp rdx,0x80000 ; O_RDONLY | O_CLOEXEC
    jne mem_einval
.flags:
    mov rdi,rsi
    mov esi,fixture_nome_fim-fixture_nome
    mov edx,5
    call linux_validar_buffer
    jc .efault
    lea rsi,[rel fixture_nome]
    mov ecx,fixture_nome_fim-fixture_nome
    repe cmpsb
    jne .enoent
    xor ecx,ecx
.buscar:
    bt [rel fd_ativos],ecx
    jnc .abrir
    inc ecx
    cmp ecx,FD_MAX
    jb .buscar
    mov rax,-24 ; EMFILE
    ret
.abrir:
    bts [rel fd_ativos],ecx
    lea rbx,[rel fd_pos]
    mov qword [rbx+rcx*8],0
    lea rbx,[rel fd_tipo]
    mov byte [rbx+rcx],1
    lea eax,[ecx+3]
    ret
.ebadf:
    mov rax,-9
    ret
.efault:
    mov rax,-14
    ret
.enoent:
    mov rax,-2
    ret

linux_read:
    ; Stdin é EOF neste ambiente sem entrada interativa.
    test rdi,rdi
    jz .zero
    call fd_validar
    jc .ebadf
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],2
    je pipe_read
    cmp byte [rbx+r12],1
    jne .ebadf
    test rdx,rdx
    jz .zero
    lea rbx,[rel fd_pos]
    mov r13,[rbx+r12*8]
    cmp r13,fixture_dados_fim-fixture_dados
    jae .zero
    mov r14,fixture_dados_fim-fixture_dados
    sub r14,r13
    cmp rdx,r14
    cmovb r14,rdx
    mov rdi,rsi
    mov rsi,r14
    mov edx,7
    call linux_validar_buffer
    jc .efault
    lea rsi,[rel fixture_dados]
    add rsi,r13
    mov rcx,r14
    rep movsb
    lea rbx,[rel fd_pos]
    add [rbx+r12*8],r14
    mov rax,r14
    ret
.zero:
    xor eax,eax
    ret
.ebadf:
    mov rax,-9
    ret
.efault:
    mov rax,-14
    ret

linux_lseek:
    call fd_validar
    jc .ebadf
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],1
    jne .espipe
    lea rbx,[rel fd_pos]
    xor eax,eax
    test rdx,rdx
    jz .base
    cmp rdx,1
    je .cur
    cmp rdx,2
    jne mem_einval
    mov eax,fixture_dados_fim-fixture_dados
    jmp .base
.cur:
    mov rax,[rbx+r12*8]
.base:
    add rax,rsi
    jo mem_einval
    test rax,rax
    js mem_einval
    mov [rbx+r12*8],rax
    ret
.ebadf:
    mov rax,-9
    ret

.espipe:
    mov rax,-29
    ret

linux_close:
    call fd_validar
    jc .ebadf
    btr [rel fd_ativos],r12d
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],2
    jne .ver_escritor
    mov byte [rel pipe_leitor],0
    jmp .limpar_tipo
.ver_escritor:
    cmp byte [rbx+r12],3
    jne .limpar_tipo
    mov byte [rel pipe_escritor],0
.limpar_tipo:
    mov byte [rbx+r12],0
    cmp byte [rel pipe_leitor],0
    jne .limpar_pos
    cmp byte [rel pipe_escritor],0
    jne .limpar_pos
    mov qword [rel pipe_tamanho],0
    mov qword [rel pipe_inicio],0
.limpar_pos:
    lea rbx,[rel fd_pos]
    mov qword [rbx+r12*8],0
    xor eax,eax
    ret
.ebadf:
    mov rax,-9
    ret

linux_fstat:
    call fd_validar
    jc .ebadf
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],1
    jne .ebadf
    mov rdi,rsi
    mov esi,144 ; struct stat Linux AMD64
    mov edx,7
    call linux_validar_buffer
    jc .efault
    mov r12,rdi
    xor eax,eax
    mov ecx,18
    rep stosq
    mov qword [r12+8],1 ; ino
    mov qword [r12+16],1 ; nlink
    mov dword [r12+24],0x8124 ; S_IFREG | 0444
    mov qword [r12+48],fixture_dados_fim-fixture_dados
    mov qword [r12+56],4096
    mov qword [r12+64],1
    mov rax,[rel rtc_epoch]
    mov [r12+72],rax
    mov [r12+88],rax
    mov [r12+104],rax
    xor eax,eax
    ret
.ebadf:
    mov rax,-9
    ret
.efault:
    mov rax,-14
    ret

arquivos_linux_final:
    cmp dword [rel fd_ativos],0
    jne falha64
    lea rax,[rel fd_pos]
    xor ecx,ecx
.loop:
    cmp qword [rax+rcx*8],0
    jne falha64
    lea rdx,[rel fd_tipo]
    cmp byte [rdx+rcx],0
    jne falha64
    inc ecx
    cmp ecx,FD_MAX
    jb .loop
    lea rsi,[rel msg_fd]
    call texto64
    ret

section .rodata
fixture_nome db "furya-fixture.txt",0
fixture_nome_fim:
fixture_dados: incbin ARQUIVO_FIXTURE64
fixture_dados_fim:
msg_fd db "FURYA64: OPENAT READ FSTAT LSEEK CLOSE RAMFS SEM FD VAZADO OK",10,0
section .data align=8
fd_pos: times FD_MAX dq 0
fd_ativos dd 0
fd_tipo: times FD_MAX db 0
