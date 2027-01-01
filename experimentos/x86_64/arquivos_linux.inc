; Ramfs somente leitura de laboratório; 8 descritores privados (fd 3..10).
; Nenhum acesso a arquivos do host, dispositivos, rede ou disco físico.
%define FD_MAX 8
section .text
bits 64
fd_validar:
    mov edi,edi ; FD é int Linux, bits altos não fazem parte do argumento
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

%define VFS_ROOT 16
%define VFS_REG 1
%define VFS_DIR 4

linux_openat:
    ; VFS de RAM é integralmente somente leitura.
    test edx,0x6c3 ; acesso de escrita/criação/truncamento/append
    jnz .erofs
    test edx,~0xb8800 ; O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC|O_LARGEFILE|O_NONBLOCK (inerte em arquivo/diretorio)
    jnz mem_einval
    mov r15d,edx
    call vfs_resolver_at
    test rax,rax
    js .fim
    mov r14,rax ; inode/objeto
    mov rsi,rax
    mov edi,2 ; tipo
    call vfs_chamar
    cmp eax,VFS_DIR
    je .tipo
    cmp eax,VFS_REG
    jne falha64
    test r15d,0x10000
    jnz .enotdir
.tipo:
    jmp fd_abrir_objeto
.fim:
    ret
.erofs:
    mov rax,-30
    ret
.enotdir:
    mov rax,-20
    ret

; R14 objeto e RAX tipo previamente validados; compartilha a tabela VFS.
fd_abrir_objeto:
    mov r13,rax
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
    mov [rbx+rcx],r13b
    lea rbx,[rel fd_objeto]
    mov [rbx+rcx],r14b
    lea eax,[ecx+3]
    ret

; RDI dirfd, RSI caminho usuário -> id de objeto ou errno negativo.
; Caminho absoluto ignora dirfd, relativo usa raiz (AT_FDCWD) ou diretório.
; Captura cópia limitada no supervisor antes de chamar C; execução sequencial.
vfs_resolver_at:
    mov r14,rsi
    mov r13,rdi
    mov rdi,rsi
    mov esi,1
    mov edx,5
    call linux_validar_buffer
    jc .efault
    mov r12d,VFS_ROOT
    cmp byte [r14],'/'
    je .base
    cmp r13d,-100
    je .base
    mov rdi,r13
    call fd_validar
    jc .ebadf
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],VFS_DIR
    jne .enotdir
    lea rbx,[rel fd_objeto]
    movzx r12d,byte [rbx+r12]
.base:
    xor r13d,r13d
.copiar:
    lea rdi,[r14+r13]
    mov esi,1
    mov edx,5
    call linux_validar_buffer
    jc .efault
    mov al,[rdi]
    lea rbx,[rel vfs_caminho]
    mov [rbx+r13],al
    test al,al
    jz .resolver
    inc r13
    cmp r13,4096
    jb .copiar
    mov rax,-36 ; ENAMETOOLONG
    ret
.resolver:
    xor edi,edi
    mov rsi,r12
    lea rdx,[rel vfs_caminho]
    mov rcx,r13
    xor r9d,r9d
    jmp vfs_chamar
.efault:
    mov rax,-14
    ret
.ebadf:
    mov rax,-9
    ret
.enotdir:
    mov rax,-20
    ret

; ABI freestanding: RDI op, RSI id, RDX caminho, RCX comprimento/cookie,
; R8 recursos, R9 saída supervisor, sétimo argumento plano BRFS supervisor.
vfs_chamar:
    xor r8d,r8d
%ifdef MODULO_LIBC64
    cmp qword [rel modulo_tamanho],0
    setne r8b
%endif
    push rbp
    mov rbp,rsp
    and rsp,-16
    sub rsp,16
    mov qword [rsp],0
%ifdef BRFS_LOCAL64
    cmp byte [rel brfs_montado],1
    jne .sem_brfs
    or r8d,2
    lea rax,[rel brfs_plano]
    mov [rsp],rax
.sem_brfs:
%endif
    call vfs_c
    mov rsp,rbp
    pop rbp
    ret

linux_access:
    cmp esi,7
    ja mem_einval
    mov r15d,esi
    mov rsi,rdi
    mov edi,-100
    call vfs_resolver_at
    test rax,rax
    js .fim
    ; W_OK recusado para qualquer objeto; X_OK somente diretórios.
    test r15d,2
    jnz .negado
    test r15d,1
    jz .ok
    mov rsi,rax
    mov edi,2
    call vfs_chamar
    cmp eax,VFS_DIR
    jne .negado
.ok:
    xor eax,eax
.fim:
    ret
.negado:
    mov rax,-13
    ret

; getdents64 Linux: ino64, off64, reclen16, d_type, nome NUL/alinhado.
; Diretórios do namespace real; aliases ocultos não surgem na raiz.
linux_getdents64:
    call fd_validar
    jc .ebadf
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],VFS_DIR
    jne .enotdir
    test rdx,rdx
    jz mem_einval
    mov r15,r12 ; índice FD
    mov r14,rsi ; buffer usuário
    mov r13,rdx
    mov eax,4096
    cmp r13,rax
    cmova r13,rax
    mov rdi,r14
    mov rsi,r13
    mov edx,7
    call linux_validar_buffer
    jc .efault
    xor r12d,r12d ; total emitido
.proximo:
    lea rbx,[rel fd_objeto]
    movzx esi,byte [rbx+r15]
    lea rbx,[rel fd_pos]
    mov rcx,[rbx+r15*8]
    mov edi,1
    xor edx,edx
    lea r9,[rel vfs_registro]
    call vfs_chamar
    test rax,rax
    js .fim_erro
    jz .fim
    movzx eax,byte [rel vfs_registro+17]
    lea r10,[rax+27] ; 19 header + NUL + 7 alinhamento
    and r10,-8
    lea rax,[r12+r10]
    cmp rax,r13
    ja .sem_espaco
    lea rdi,[r14+r12]
    mov rcx,r10
    xor eax,eax
    rep stosb
    lea rdi,[r14+r12]
    mov rax,[rel vfs_registro]
    mov [rdi],rax
    mov rax,[rel vfs_registro+8]
    mov [rdi+8],rax
    mov [rdi+16],r10w
    mov al,[rel vfs_registro+16]
    mov [rdi+18],al
    add rdi,19
    lea rsi,[rel vfs_registro+18]
    movzx ecx,byte [rel vfs_registro+17]
    inc ecx
    rep movsb
    mov rax,[rel vfs_registro+8]
    lea rbx,[rel fd_pos]
    mov [rbx+r15*8],rax
    add r12,r10
    jmp .proximo
.sem_espaco:
    test r12,r12
    jz mem_einval
.fim:
    mov rax,r12
.fim_erro:
    ret
.ebadf:
    mov rax,-9
    ret
.enotdir:
    mov rax,-20
    ret
.efault:
    mov rax,-14
    ret

; pread64: cópia de intervalo sem modificar posição de descritor.
linux_pread64:
    call fd_validar
    jc .ebadf
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],VFS_DIR
    je .eisdir
    cmp byte [rbx+r12],1
    jne .espipe
    test r10,r10
    js mem_einval
    mov r13,r10
    call ramfs_objeto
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
    mov rax,r14
    ret
.zero:
    xor eax,eax
    ret
.ebadf:
    mov rax,-9
    ret
.eisdir:
    mov rax,-21
    ret
.espipe:
    mov rax,-29
    ret
.efault:
    mov rax,-14
    ret

linux_read:
    ; Stdin é EOF neste ambiente sem entrada interativa.
    mov edi,edi
    test rdi,rdi
    jnz .arquivo
    test dword [rel std_ativos],1
    jz .ebadf
    jmp .zero
.arquivo:
    call fd_validar
    jc .ebadf
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],2
    je pipe_read
    cmp byte [rbx+r12],VFS_DIR
    je .eisdir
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
.eisdir:
    mov rax,-21
    ret
.ebadf:
    mov rax,-9
    ret
.efault:
    mov rax,-14
    ret

linux_lseek:
    mov edi,edi
    cmp edi,3
    jae .arquivo
    bt dword [rel std_ativos],edi
    jnc .ebadf
    jmp .espipe
.arquivo:
    call fd_validar
    jc .ebadf
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],VFS_DIR
    je .diretorio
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
.diretorio:
    test rsi,rsi
    jnz mem_einval
    test edx,edx
    jnz mem_einval
    lea rbx,[rel fd_pos]
    mov qword [rbx+r12*8],0
    xor eax,eax
    ret
.ebadf:
    mov rax,-9
    ret

.espipe:
    mov rax,-29
    ret

linux_close:
    mov edi,edi
    cmp edi,3
    jae .arquivo
    bt dword [rel std_ativos],edi
    jnc .ebadf
    btr dword [rel std_ativos],edi
    xor eax,eax
    ret
.arquivo:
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
    mov edi,edi
    cmp edi,3
    jae .arquivo
    bt dword [rel std_ativos],edi
    jnc .ebadf
    lea r13d,[rdi+0x10000] ; inodes privados sem colisão com VFS
    mov r14d,0x2092 ; S_IFCHR|0222
    test edi,edi
    jnz .stat_console
    mov r14d,0x2124 ; S_IFCHR|0444
.stat_console:
    xor r11d,r11d
    mov rdi,rsi
    jmp ramfs_stat_objeto
.arquivo:
    call fd_validar
    jc .ebadf
    lea rbx,[rel fd_objeto]
    movzx r13d,byte [rbx+r12]
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],VFS_DIR
    je .diretorio
    cmp byte [rbx+r12],VFS_REG
    jne .ebadf
    call ramfs_objeto
    mov r14d,0x8124
    mov rdi,rsi
    jmp ramfs_stat_objeto
.diretorio:
    xor r11d,r11d
    mov r14d,0x416d ; S_IFDIR | 0555
    mov rdi,rsi
    jmp ramfs_stat_objeto
.ebadf:
    mov rax,-9
    ret

linux_newfstatat:
    test r10d,~0x1100
    jnz mem_einval
    mov r15,rdx
    mov r14,rdi
    mov r13,rsi
    mov rdi,rsi
    mov esi,1
    mov edx,5
    call linux_validar_buffer
    jc ramfs_stat_objeto.efault
    cmp byte [r13],0
    jne .nome
    test r10d,0x1000
    jz .enoent
    mov rdi,r14
    mov rsi,r15
    jmp linux_fstat
.nome:
    mov rdi,r14
    mov rsi,r13
    call vfs_resolver_at
    test rax,rax
    js .fim
    mov r13,rax
    mov rsi,rax
    mov edi,2
    call vfs_chamar
    cmp eax,VFS_DIR
    je .diretorio
    cmp eax,VFS_REG
    jne falha64
    mov rax,r13
    call ramfs_objeto_id
    mov r14d,0x8124
    mov rdi,r15
    jmp ramfs_stat_objeto
.diretorio:
    xor r11d,r11d
    mov r14d,0x416d
    mov rdi,r15
    jmp ramfs_stat_objeto
.enoent:
    mov rax,-2
.fim:
    ret

linux_fcntl:
    mov edi,edi
    cmp edi,3
    jae .nao_std
    bt dword [rel std_ativos],edi
    jnc .ebadf
    cmp esi,1 ; F_GETFD, nenhuma flag close-on-exec nos std iniciais
    je .zero
    cmp esi,3 ; F_GETFL
    jne mem_einval
    xor eax,eax
    test edi,edi
    setnz al ; O_RDONLY stdin, O_WRONLY stdout/stderr
    ret
.nao_std:
    call fd_validar
    jc .ebadf
    mov rax,-38 ; não inventa flags de descritor sem implementação
    ret
.zero:
    xor eax,eax
    ret
.ebadf:
    mov rax,-9
    ret

linux_fadvise64:
    call fd_validar
    jc .ebadf
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],VFS_REG
    jne .espipe
    test rsi,rsi
    js mem_einval
    test rdx,rdx
    js mem_einval
    cmp r10d,5 ; POSIX_FADV_NORMAL..NOREUSE (dicas inertes para ramfs)
    ja mem_einval
    xor eax,eax
    ret
.ebadf:
    mov rax,-9
    ret
.espipe:
    mov rax,-29
    ret

ramfs_stat_objeto:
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
    mov dword [r12+24],r14d ; tipo e modo da VFS
    cmp r14d,0x416d
    jne .modo_ok
    mov qword [r12+16],2
.modo_ok:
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

align 16
vfs_c: incbin ARQUIVO_VFS64

; R12 índice validado de arquivo regular; R10 bytes, R11 comprimento.
ramfs_objeto:
    lea rbx,[rel fd_objeto]
    movzx eax,byte [rbx+r12]
ramfs_objeto_id:
%ifdef BRFS_LOCAL64
    cmp eax,32
    jb .ramfs
    cmp byte [rel brfs_montado],1
    jne falha64
    sub eax,32
    cmp eax,[rel brfs_plano+12]
    jae falha64
    imul rax,80
    lea rbx,[rel brfs_plano+24]
    add rbx,rax
    cmp dword [rbx],1
    jne falha64
    mov r11d,[rbx+4]
    mov r10d,[rbx+8]
    lea rax,[r10+r11]
    mov ebx,[rel brfs_plano+8]
    cmp rax,rbx
    ja falha64
    add r10,BRFS_BUFFER
    ret
.ramfs:
%endif
    cmp eax,1
    jne .biblioteca
    lea r10,[rel fixture_dados]
    mov r11,fixture_dados_fim-fixture_dados
    ret
.biblioteca:
    cmp eax,2
%ifdef MODULO_LIBC64
    je .biblioteca_ok
    cmp eax,3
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
fixture_dados: incbin ARQUIVO_FIXTURE64
fixture_dados_fim:
biblioteca_dados: incbin ARQUIVO_LIB64
biblioteca_dados_fim:
msg_fd db "FURYA64: OPENAT READ FSTAT LSEEK CLOSE RAMFS SEM FD VAZADO OK",10,0
section .data align=8
fd_pos: times FD_MAX dq 0
fd_ativos dd 0
std_ativos dd 7
fd_tipo: times FD_MAX db 0
fd_objeto: times FD_MAX db 0

section .bss align=8
vfs_caminho: resb 4096
vfs_registro: resb 88
