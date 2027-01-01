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
    mov r12,rsi
    mov rdi,r12
    lea rsi,[rel fixture_nome]
    call ramfs_comparar_nome
    cmp eax,-14
    je .efault
    mov r15d,1
    test eax,eax
    jnz .escolhido
    mov rdi,r12
    lea rsi,[rel biblioteca_nome]
    call ramfs_comparar_nome
    cmp eax,-14
    je .efault
    test eax,eax
%ifdef MODULO_LIBC64
    jnz .biblioteca_encontrada
    cmp qword [rel modulo_tamanho],0
    je .enoent
    mov rdi,r12
    lea rsi,[rel libc_nome]
    call ramfs_comparar_nome
    cmp eax,-14
    je .efault
    test eax,eax
    jnz .libc_encontrada
    mov rdi,r12
    lea rsi,[rel libc_nome_lib64]
    call ramfs_comparar_nome
    cmp eax,-14
    je .efault
    test eax,eax
    jnz .libc_encontrada
    mov rdi,r12
    lea rsi,[rel libc_nome_usr]
    call ramfs_comparar_nome
    cmp eax,-14
    je .efault
    test eax,eax
    jz .enoent
.libc_encontrada:
    mov r15d,3
    jmp .escolhido
.biblioteca_encontrada:
%else
    jz .enoent
%endif
    mov r15d,2
.escolhido:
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
    lea rbx,[rel fd_objeto]
    mov [rbx+rcx],r15b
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
    call ramfs_objeto
    lea rbx,[rel fd_pos]
    mov r13,[rbx+r12*8]
    cmp r13,r11
    jae .zero
    mov r14,r11
    sub r14,r13
    cmp rdx,r14
    cmovb r14,rdx
    mov rdi,rsi
    mov rsi,r14
    mov edx,7
    call linux_validar_buffer
    jc .efault
    lea rsi,[r10+r13]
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
    call ramfs_objeto
    lea rbx,[rel fd_pos]
    xor eax,eax
    test rdx,rdx
    jz .base
    cmp rdx,1
    je .cur
    cmp rdx,2
    jne mem_einval
    mov rax,r11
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
    lea rbx,[rel fd_objeto]
    mov byte [rbx+r12],0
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
    call ramfs_objeto
    lea rbx,[rel fd_objeto]
    movzx r13d,byte [rbx+r12]
    mov rdi,rsi
    mov esi,144 ; struct stat Linux AMD64
    mov edx,7
    call linux_validar_buffer
    jc .efault
    mov r12,rdi
    xor eax,eax
    mov ecx,18
    rep stosq
    mov [r12+8],r13 ; ino
    mov qword [r12+16],1 ; nlink
    mov dword [r12+24],0x8124 ; S_IFREG | 0444
    mov [r12+48],r11
    mov qword [r12+56],4096
    lea rax,[r11+511]
    shr rax,9
    mov [r12+64],rax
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
    lea rdx,[rel fd_objeto]
    cmp byte [rdx+rcx],0
    jne falha64
    inc ecx
    cmp ecx,FD_MAX
    jb .loop
    lea rsi,[rel msg_fd]
    call texto64
    ret

; Compara um nome de cada vez sem tocar bytes além do NUL do nome.
; RDI usuário, RSI nome constante kernel; RAX 1 igual, 0 distinto, -EFAULT.
ramfs_comparar_nome:
    mov r13,rdi
    mov r14,rsi
.byte:
    mov rdi,r13
    mov esi,1
    mov edx,5
    call linux_validar_buffer
    jc .erro
    mov al,[r13]
    cmp al,[r14]
    jne .distinto
    test al,al
    jz .igual
    inc r13
    inc r14
    jmp .byte
.igual:
    mov eax,1
    ret
.distinto:
    xor eax,eax
    ret
.erro:
    mov rax,-14
    ret

; R12 índice validado de arquivo regular; R10 bytes, R11 comprimento.
ramfs_objeto:
    lea rbx,[rel fd_objeto]
    cmp byte [rbx+r12],1
    jne .biblioteca
    lea r10,[rel fixture_dados]
    mov r11,fixture_dados_fim-fixture_dados
    ret
.biblioteca:
    cmp byte [rbx+r12],2
%ifdef MODULO_LIBC64
    je .biblioteca_ok
    cmp byte [rbx+r12],3
    jne falha64
    mov r11,[rel modulo_tamanho]
    test r11,r11
    jz falha64
    mov r10d,0x2000000
    ret
.biblioteca_ok:
%else
    jne falha64
%endif
    lea r10,[rel biblioteca_dados]
    mov r11,biblioteca_dados_fim-biblioteca_dados
    ret

section .rodata
fixture_nome db "furya-fixture.txt",0
fixture_nome_fim:
fixture_dados: incbin ARQUIVO_FIXTURE64
fixture_dados_fim:
biblioteca_nome db "libfurya-demo.so",0
biblioteca_dados: incbin ARQUIVO_LIB64
biblioteca_dados_fim:
%ifdef MODULO_LIBC64
libc_nome db "libc.so.6",0
libc_nome_lib64 db "/lib64/libc.so.6",0
libc_nome_usr db "/usr/lib64/libc.so.6",0
%endif
msg_fd db "FURYA64: OPENAT READ FSTAT LSEEK CLOSE RAMFS SEM FD VAZADO OK",10,0
section .data align=8
fd_pos: times FD_MAX dq 0
fd_ativos dd 0
fd_tipo: times FD_MAX db 0
fd_objeto: times FD_MAX db 0
