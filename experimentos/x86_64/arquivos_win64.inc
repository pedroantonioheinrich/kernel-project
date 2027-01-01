; APIs de arquivo Win64 próprias, apenas perfil PE26, VFS interna read-only.
; Syscalls privadas 0x46590002..06, sem acesso a host ou armazenamento de escrita.
%define WIN_HANDLE_BASE 0x200

section .text
bits 64
; RDI handle opaco -> RDI FD regular ativo ou CF=1.
win_file_fd:
    cmp rdi,WIN_HANDLE_BASE
    jb .erro
    sub rdi,WIN_HANDLE_BASE
    test edi,3
    jnz .erro
    shr rdi,2
    cmp rdi,3+FD_MAX
    jae .erro
    call fd_validar
    jc .erro
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],VFS_REG
    jne .erro
    clc
    ret
.erro:
    stc
    ret

; CreateFileA: caminho, GENERIC_READ, SHARE_READ, segurança NULL,
; (disposição <<32 | atributos), template NULL.
win_file_create:
    cmp qword [rel modo_amplo],1
    jne win_file_nao_suportado
    cmp qword [rel amplo_passo],26
    jne win_file_nao_suportado
    mov eax,0x80000000
    cmp rsi,rax
    jne .falha
    cmp rdx,1
    jne .falha
    test r10,r10
    jnz .falha
    test r9,r9
    jnz .falha
    mov rax,r8
    shr rax,32
    cmp rax,3
    jne .falha
    test r8d,r8d
    jz .atributos
    cmp r8d,0x80
    jne .falha
.atributos:
    mov esi,3
    mov edx,5
    call linux_validar_buffer
    jc .falha
    cmp byte [rdi],'C'
    je .drive
    cmp byte [rdi],'c'
    jne .falha
.drive:
    cmp byte [rdi+1],':'
    jne .falha
    cmp byte [rdi+2],0x5c
    jne .falha
    lea r12,[rdi+3]
    mov r13d,1
    xor r14d,r14d
    xor r15d,r15d
    mov byte [rel vfs_caminho],'/'
.capturar:
    cmp r13,256
    jae .falha
    mov rdi,r12
    mov esi,1
    mov edx,5
    call linux_validar_buffer
    jc .falha
    mov al,[r12]
    test al,al
    jz .fim_caminho
    cmp al,0x5c
    je .separador
    cmp al,0x20
    jb .falha
    cmp al,0x7e
    ja .falha
    cmp al,'/'
    je .falha
    cmp al,':'
    je .falha
    cmp al,'*'
    je .falha
    cmp al,'?'
    je .falha
    cmp al,0x22
    je .falha
    cmp al,'<'
    je .falha
    cmp al,'>'
    je .falha
    cmp al,'|'
    je .falha
    inc r14
    mov r15b,al
    jmp .gravar
.separador:
    test r14,r14
    jz .falha
    cmp r15b,'.'
    je .falha
    cmp r15b,' '
    je .falha
    xor r14d,r14d
    mov al,'/'
.gravar:
    lea rbx,[rel vfs_caminho]
    mov [rbx+r13],al
    inc r13
    inc r12
    jmp .capturar
.fim_caminho:
    test r14,r14
    jz .falha
    cmp r15b,'.'
    je .falha
    cmp r15b,' '
    je .falha
    lea rdx,[rel vfs_caminho]
    mov byte [rdx+r13],0
    xor edi,edi
    mov esi,VFS_ROOT
    mov rcx,r13
    xor r9d,r9d
    call vfs_chamar
    test rax,rax
    js .falha
    mov r14,rax
    mov rsi,rax
    mov edi,2
    call vfs_chamar
    cmp eax,VFS_REG
    jne .falha
    call fd_abrir_objeto
    test rax,rax
    js .falha
    lea rax,[WIN_HANDLE_BASE+rax*4]
    jmp linux_syscall.retorno
.falha:
    mov rax,-1
    jmp linux_syscall.retorno

; ReadFile: handle, buffer, DWORD len, DWORD* lidos, OVERLAPPED=NULL.
win_file_read:
    cmp qword [rel modo_amplo],1
    jne win_file_nao_suportado
    cmp qword [rel amplo_passo],26
    jne win_file_nao_suportado
    mov r12,rdi
    mov r13,rsi
    mov r14d,edx
    mov r15,r10
    mov r9,r8
    mov rdi,r15
    mov esi,4
    mov edx,7
    call linux_validar_buffer
    jc .falha
    test r9,r9
    jnz .zero
    cmp r14,4096
    ja .zero
    mov rdi,r12
    call win_file_fd
    jc .zero
    mov r12,rdi
    mov rdi,r13
    mov rsi,r14
    mov edx,7
    call linux_validar_buffer
    jc .zero
    test r14,r14
    jz .ler
    lea rax,[r13+r14]
    cmp r15,rax
    jae .ler
    lea rax,[r15+4]
    cmp r13,rax
    jb .falha
.ler:
    push r15
    mov rdi,r12
    mov rsi,r13
    mov rdx,r14
    call linux_read
    pop r15
    test rax,rax
    js .zero
    mov [r15],eax
    mov eax,1
    jmp linux_syscall.retorno
.zero:
    mov dword [r15],0
.falha:
    xor eax,eax
    jmp linux_syscall.retorno

win_file_close:
    cmp qword [rel modo_amplo],1
    jne win_file_nao_suportado
    cmp qword [rel amplo_passo],26
    jne win_file_nao_suportado
    call win_file_fd
    jc .falha
    call linux_close
    test rax,rax
    jnz .falha
    mov eax,1
    jmp linux_syscall.retorno
.falha:
    xor eax,eax
    jmp linux_syscall.retorno

; SetFilePointerEx: handle, distância signed64, saída opcional, método DWORD.
win_file_seek:
    cmp qword [rel modo_amplo],1
    jne win_file_nao_suportado
    cmp qword [rel amplo_passo],26
    jne win_file_nao_suportado
    mov r13,rsi
    mov r14,rdx
    mov r15d,r10d
    cmp r15,2
    ja .falha
    call win_file_fd
    jc .falha
    mov r12,rdi
    test r14,r14
    jz .seek
    mov rdi,r14
    mov esi,8
    mov edx,7
    call linux_validar_buffer
    jc .falha
.seek:
    push r14
    mov rdi,r12
    mov rsi,r13
    mov rdx,r15
    call linux_lseek
    pop r14
    test rax,rax
    js .falha
    test r14,r14
    jz .ok
    mov [r14],rax
.ok:
    mov eax,1
    jmp linux_syscall.retorno
.falha:
    xor eax,eax
    jmp linux_syscall.retorno

; GetFileSizeEx: handle regular vivo + LARGE_INTEGER* RW de 8 bytes.
win_file_size:
    cmp qword [rel modo_amplo],1
    jne win_file_nao_suportado
    cmp qword [rel amplo_passo],26
    jne win_file_nao_suportado
    mov r14,rsi
    call win_file_fd
    jc .falha
    mov rdi,r14
    mov esi,8
    mov edx,7
    call linux_validar_buffer
    jc .falha
    call ramfs_objeto
    mov [r14],r11
    mov eax,1
    jmp linux_syscall.retorno
.falha:
    xor eax,eax
    jmp linux_syscall.retorno

win_file_nao_suportado:
    mov rax,-38
    jmp linux_syscall.retorno
