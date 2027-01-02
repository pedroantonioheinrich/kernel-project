; Ramfs/VFS de laboratório e temporários privados; 8 descritores (fd 3..10).
; Nenhum acesso a arquivos do host, dispositivos, rede ou disco físico.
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
    lea rbx,[rel fd_mapa]
    movzx r12d,byte [rbx+r12]
    cmp r12d,FD_MAX
    jae falha64
    lea rbx,[rel fd_desc_refs]
    cmp byte [rbx+r12],0
    je falha64
    clc
    ret
.erro:
    stc
    ret

%define VFS_ROOT 16
%define VFS_REG 1
%define VFS_DIR 4

; openat2(437): struct open_how {u64 flags, mode, resolve}.
; Recorte 24..64 bytes, extensão futura zerada; somente flags openat reais,
; modo privado0600 para criação e resolve NO_MAGICLINKS/NO_SYMLINKS.
; Valida toda a estrutura antes de resolver ou criar objeto.
linux_openat2:
    cmp r10,24
    jb mem_einval
    cmp r10,64
    ja .e2big
    mov r12,rdi
    mov r13,rsi
    mov r14,rdx
    mov r15,r10
    mov rdi,rdx
    mov rsi,r10
    mov edx,5
    call linux_validar_buffer
    jc .efault
    mov rcx,24
.extensao:
    cmp rcx,r15
    jae .flags
    cmp byte [r14+rcx],0
    jne .e2big
    inc rcx
    jmp .extensao
.flags:
    mov rax,[r14]
    test rax,~0xb8ec3
    jnz mem_einval
    mov edx,eax
    and eax,3
    cmp eax,3
    je mem_einval
    mov rax,[r14+16]
    test rax,~6
    jnz mem_einval
    test edx,0x40 ; O_CREAT
    jz .sem_criacao
    test edx,0x10000 ; O_DIRECTORY|O_CREAT não é suportado
    jnz mem_einval
    cmp qword [r14+8],0x180 ; 0600 privado do namespace
    jne mem_einval
    jmp .abrir
.sem_criacao:
    cmp qword [r14+8],0
    jne mem_einval
.abrir:
    mov rdi,r12
    mov rsi,r13
    jmp linux_openat
.e2big:
    mov rax,-7
    ret
.efault:
    mov rax,-14
    ret

linux_openat:
    mov r15d,edx
    test edx,0x6c3 ; escrita/criação/truncamento/append só em temporários
    jnz .temporario
    test edx,~0xb8800
    jnz mem_einval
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
    jmp .tipo
.temporario:
    test r15d,~0xb8ec3
    jnz mem_einval
    mov eax,[rel fd_ativos]
    and eax,0xff
    cmp eax,0xff ; não cria/trunca sem descritor disponível
    je .emfile
    call vfs_capturar_at
    test rax,rax
    js .fim
    mov edi,3 ; VFS_TMP_OPEN
    lea r9,[rel vfs_registro]
    mov [r9],r15
    call vfs_chamar
    test rax,rax
    js .fim
    cmp eax,TMP_ID
    jb falha64
    cmp eax,TMP_END
    jae falha64
    mov r14,rax
    mov eax,VFS_REG
.tipo:
    call fd_abrir_objeto
    test rax,rax
    js .fim
    lea rcx,[rax-3]
    lea rbx,[rel fd_cloexec]
    mov edx,r15d
    shr edx,19
    and edx,1
    mov [rbx+rcx],dl
    lea rbx,[rel fd_mapa]
    movzx ecx,byte [rbx+rcx]
    lea rbx,[rel fd_flags]
    mov edx,r15d
    and edx,~0x80000
    mov [rbx+rcx*4],edx
.fim:
    ret
.enotdir:
    mov rax,-20
    ret
.emfile:
    mov rax,-24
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
    xor edx,edx
.desc:
    lea rbx,[rel fd_desc_refs]
    cmp byte [rbx+rdx],0
    je .desc_pronta
    inc edx
    cmp edx,FD_MAX
    jb .desc
    jmp falha64 ; FD livre implica descrição livre
.desc_pronta:
    call temporario_ref_abrir
    lea rbx,[rel fd_desc_refs]
    mov byte [rbx+rdx],1
    lea rbx,[rel fd_mapa]
    mov [rbx+rcx],dl
    lea rbx,[rel fd_cloexec]
    mov byte [rbx+rcx],0
    bts [rel fd_ativos],ecx
    lea rbx,[rel fd_pos]
    mov qword [rbx+rdx*8],0
    lea rbx,[rel fd_tipo]
    mov [rbx+rdx],r13b
    lea rbx,[rel fd_objeto]
    mov [rbx+rdx],r14b
    lea rbx,[rel fd_flags]
    mov dword [rbx+rdx*4],0
    lea eax,[ecx+3]
    ret

; RDI dirfd, RSI caminho usuário -> id de objeto ou errno negativo.
; Caminho absoluto ignora dirfd, relativo usa cwd (AT_FDCWD) ou diretório.
; Captura cópia limitada no supervisor antes de chamar C; execução sequencial.
vfs_resolver_at:
    call vfs_capturar_at
    test rax,rax
    js .fim
    xor edi,edi
    xor r9d,r9d
    jmp vfs_chamar
.fim:
    ret

vfs_capturar_at:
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
    jne .fd_base
    mov r12d,[rel linux_cwd64]
    jmp .base
.fd_base:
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
    mov rbx,VFS_SCRATCH64
    mov [rbx+r13],al
    test al,al
    jz .resolver
    inc r13
    cmp r13,4096
    jb .copiar
    mov rax,-36 ; ENAMETOOLONG
    ret
.resolver:
    mov rsi,r12
    mov rdx,VFS_SCRATCH64
    mov rcx,r13
    xor eax,eax
    ret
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
; R8 recursos, R9 saída supervisor, sétimo plano BRFS, oitavo estado temporário.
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
    mov eax,TMP_BASE
    mov [rsp+8],rax
%ifdef BRFS_LOCAL64
    cmp byte [rel brfs_montado],1
    jne .sem_brfs
    or r8d,2
    lea rax,[abs BRFS_PLANO64]
    mov [rsp],rax
.sem_brfs:
%endif
    call vfs_c
    mov rsp,rbp
    pop rbp
    ret

linux_access:
    mov edx,esi
    mov rsi,rdi
    mov edi,-100
linux_faccessat:
    xor r10d,r10d ; ABI bruto 269 não recebe flags
linux_faccessat2:
    cmp edx,7
    ja mem_einval
    test r10d,~0x1300 ; NOFOLLOW, EACCESS, EMPTY_PATH
    jnz mem_einval
    mov r15d,edx
    and r10d,0x1100 ; IDs efetivo/real equivalentes no perfil privado
    call linux_stat_meta_at
    test rax,rax
    js .fim
    ; Mesma política de permissões que stat: bits do dono, sem bypass
    ; de root. No VFS privado não existe proprietário externo.
    mov eax,r14d
    shr eax,6
    and eax,7
    not eax
    test eax,r15d
    jnz .negado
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
    lea rbx,[rel fd_flags]
    mov eax,[rbx+r12*4]
    and eax,3
    cmp eax,1
    je .ebadf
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
    cmp byte [rbx+r12],FD_SOCKET64
    je socket_read
%ifdef TCP64_LOCAL64
    cmp byte [rbx+r12],FD_TCP64
    je tcp64_read
%endif
    cmp byte [rbx+r12],2
    je pipe_read
    cmp byte [rbx+r12],FD_EVENT64
    je eventfd_read
    cmp byte [rbx+r12],FD_TIMER64
    je timerfd_read
    cmp byte [rbx+r12],VFS_DIR
    je .eisdir
    cmp byte [rbx+r12],1
    jne .ebadf
    lea rbx,[rel fd_flags]
    mov eax,[rbx+r12*4]
    and eax,3
    cmp eax,1
    je .ebadf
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
    lea ecx,[edi-3]
    btr [rel fd_ativos],ecx
    lea rbx,[rel fd_mapa]
    mov byte [rbx+rcx],0
    lea rbx,[rel fd_cloexec]
    mov byte [rbx+rcx],0
    lea rbx,[rel fd_desc_refs]
    dec byte [rbx+r12]
    jnz .alias_fechado ; outra referência mantém posição/inode/pipe
    call temporario_ref_fechar
    call epoll_fechar_ref
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],2
    jne .ver_escritor
    mov byte [rel pipe_leitor],0
    jmp .limpar_tipo
.ver_escritor:
    cmp byte [rbx+r12],3
    jne .ver_evento
    mov byte [rel pipe_escritor],0
    jmp .limpar_tipo
.ver_evento:
    cmp byte [rbx+r12],FD_EVENT64
    jne .ver_timer
    call eventfd_fechar
    jmp .tipo_restaurar
.ver_timer:
    cmp byte [rbx+r12],FD_TIMER64
    jne .ver_socket
    call timerfd_fechar
    jmp .tipo_restaurar
.ver_socket:
    cmp byte [rbx+r12],FD_SOCKET64
    jne .ver_udp
    call socket_fechar
    jmp .tipo_restaurar
.ver_udp:
%ifdef NET64_LOCAL64
    cmp byte [rbx+r12],FD_UDP64
    jne .ver_tcp
    call udp64_fechar
    jmp .tipo_restaurar
.ver_tcp:
%ifdef TCP64_LOCAL64
    cmp byte [rbx+r12],FD_TCP64
    jne .limpar_tipo
    call tcp64_fechar
%else
    jmp .limpar_tipo
%endif
%else
    jmp .limpar_tipo
%endif
.tipo_restaurar:
    lea rbx,[rel fd_tipo]
.limpar_tipo:
    mov byte [rbx+r12],0
    cmp byte [rel pipe_leitor],0
    jne .limpar_pos
    cmp byte [rel pipe_escritor],0
    jne .limpar_pos
    mov qword [rel pipe_tamanho],0
    mov qword [rel pipe_inicio],0
    mov edi,PIPE_BUFFER64
    mov ecx,PIPE_CAP/8
    xor eax,eax
    cld
    rep stosq
.limpar_pos:
    lea rbx,[rel fd_objeto]
    mov byte [rbx+r12],0
    lea rbx,[rel fd_pos]
    mov qword [rbx+r12*8],0
    lea rbx,[rel fd_flags]
    mov dword [rbx+r12*4],0
.alias_fechado:
    xor eax,eax
    ret
.ebadf:
    mov rax,-9
    ret

linux_fstat:
    call linux_stat_meta_fd
    test rax,rax
    js .fim
    mov rdi,rsi
    jmp ramfs_stat_objeto
.fim:
    ret

; Metadados comuns ao stat legado e statx: R13 inode, R14 modo, R11 tamanho.
; RAX=0 ou errno; não escreve memória de usuário.
linux_stat_meta_fd:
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
    xor eax,eax
    ret
.arquivo:
    call fd_validar
    jc .ebadf
    lea rbx,[rel fd_objeto]
    movzx r13d,byte [rbx+r12]
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],VFS_DIR
    je .diretorio
    cmp byte [rbx+r12],FD_EVENT64
    je .evento
    cmp byte [rbx+r12],FD_EPOLL64
    je .evento
    cmp byte [rbx+r12],FD_TIMER64
    je .evento
    cmp byte [rbx+r12],FD_SOCKET64
    je .socket
    cmp byte [rbx+r12],FD_UDP64
    je .socket
    cmp byte [rbx+r12],FD_TCP64
    je .socket
    cmp byte [rbx+r12],VFS_REG
    jne .ebadf
    call ramfs_objeto
    mov r14d,0x8124
    cmp r13d,TMP_ID
    jb .modo_reg
    cmp r13d,TMP_END
    jae .modo_reg
    mov r14d,0x8180 ; S_IFREG | 0600
.modo_reg:
    xor eax,eax
    ret
.socket:
    lea r13d,[r12+0x30000]
    mov r14d,0xc180 ; S_IFSOCK | 0600
    xor r11d,r11d
    xor eax,eax
    ret
.evento:
    lea r13d,[r12+0x20000] ; inode anônimo, sem tipo de VFS.
    mov r14d,0x180 ; permissões 0600
    xor r11d,r11d
    xor eax,eax
    ret
.diretorio:
    xor r11d,r11d
    mov r14d,0x416d ; S_IFDIR | 0555
    cmp r13d,TMP_DIR
    jne .modo_dir
    mov r14d,0x41c0 ; S_IFDIR | 0700
.modo_dir:
    xor eax,eax
    ret
.ebadf:
    mov rax,-9
    ret

linux_newfstatat:
    mov r15,rdx
    call linux_stat_meta_at
    test rax,rax
    js .fim
    mov rdi,r15
    jmp ramfs_stat_objeto
.fim:
    ret
linux_stat_meta_at:
    test r10d,~0x1100
    jnz mem_einval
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
    cmp r14d,-100
    jne .descritor
    mov eax,[rel linux_cwd64]
    jmp .objeto
.descritor:
    mov rdi,r14
    jmp linux_stat_meta_fd
.nome:
    mov rdi,r14
    mov rsi,r13
    call vfs_resolver_at
    test rax,rax
    js .fim
.objeto:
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
    cmp r13d,TMP_ID
    jb .modo_reg
    cmp r13d,TMP_END
    jae .modo_reg
    mov r14d,0x8180
.modo_reg:
    xor eax,eax
    ret
.diretorio:
    xor r11d,r11d
    mov r14d,0x416d
    cmp r13d,TMP_DIR
    jne .modo_dir
    mov r14d,0x41c0
.modo_dir:
    xor eax,eax
    ret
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
    cmp esi,1
    je .zero
    cmp esi,3
    jne mem_einval
    xor eax,eax
    test edi,edi
    setnz al
    ret
.nao_std:
    call fd_validar
    jc .ebadf
    cmp esi,0 ; F_DUPFD
    je .dup
    cmp esi,1030 ; F_DUPFD_CLOEXEC
    je .dup_cloexec
    cmp esi,1 ; F_GETFD
    je .getfd
    cmp esi,2 ; F_SETFD
    je .setfd
    cmp esi,3 ; F_GETFL
    je .getfl
    cmp esi,4 ; F_SETFL
    je .setfl
    jmp .nao_suportado
.dup:
    mov esi,edx
    xor edx,edx
    jmp fd_duplicar_desde
.dup_cloexec:
    mov esi,edx
    mov edx,1
    jmp fd_duplicar_desde
.getfd:
    lea ecx,[edi-3]
    lea rbx,[rel fd_cloexec]
    movzx eax,byte [rbx+rcx]
    ret
.setfd:
    test edx,~1
    jnz mem_einval
    lea ecx,[edi-3]
    lea rbx,[rel fd_cloexec]
    mov [rbx+rcx],dl
    xor eax,eax
    ret
.getfl:
    lea rbx,[rel fd_flags]
    mov eax,[rbx+r12*4]
    and eax,0x8c03 ; modo/status, exclui flags transitórias de open
    ret
.setfl:
    test edx,~0x8c03
    jnz mem_einval
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],2
    je .pipe
    cmp byte [rbx+r12],3
    je .pipe
    cmp byte [rbx+r12],FD_EVENT64
    je .pipe
    cmp byte [rbx+r12],FD_SOCKET64
    je .pipe
    cmp byte [rbx+r12],FD_UDP64
    je .pipe
    cmp byte [rbx+r12],FD_TCP64
    je .pipe
    cmp byte [rbx+r12],FD_TIMER64
    jne .mudar_status
.pipe:
    test edx,0x800 ; pipe só não bloqueante por enquanto
    jz .nao_suportado
.mudar_status:
    lea rbx,[rel fd_flags]
    mov eax,[rbx+r12*4]
    and eax,~0xc00
    and edx,0xc00
    or eax,edx
    mov [rbx+r12*4],eax
    xor eax,eax
    ret
.nao_suportado:
    mov rax,-38
    ret
.zero:
    xor eax,eax
    ret
.ebadf:
    mov rax,-9
    ret

; ioctl restrito: FIONREAD (0x541b) e FIONBIO (0x5421).
; Nunca encaminha ioctl ao host; ponteiro int validado antes de I/O.
linux_ioctl:
    mov r13d,edi
    mov r14,rsi
    mov r15,rdx
    cmp edi,3
    jae .fd
    bt dword [rel std_ativos],edi
    jnc .ebadf
    jmp .enotty
.fd:
    call fd_validar
    jc .ebadf
    cmp r14,0x5421
    je .nonblock
    cmp r14,0x541b
    jne .enotty
    lea rbx,[rel fd_tipo]
    movzx r14d,byte [rbx+r12]
    cmp r14d,2
    je .validar
    cmp r14d,3
    je .validar
    cmp r14d,VFS_REG
    je .validar
    cmp r14d,FD_SOCKET64
    je .validar
%ifdef NET64_LOCAL64
    cmp r14d,FD_UDP64
    je .validar
%ifdef TCP64_LOCAL64
    cmp r14d,FD_TCP64
    je .validar
%endif
%endif
    jmp .enotty
.validar:
    mov rdi,r15
    mov esi,4
    mov edx,7
    call linux_validar_buffer
    jc .efault
    cmp r14d,VFS_REG
    je .arquivo
    cmp r14d,FD_SOCKET64
    je .socket
%ifdef NET64_LOCAL64
    cmp r14d,FD_UDP64
    je .udp
%ifdef TCP64_LOCAL64
    cmp r14d,FD_TCP64
    je .tcp
%endif
%endif
    mov rax,[rel pipe_tamanho]
    jmp .publicar
.arquivo:
    call ramfs_objeto
    lea rbx,[rel fd_pos]
    xor eax,eax
    sub r11,[rbx+r12*8]
    cmovae rax,r11
    jmp .publicar
.socket:
    call socket_lado
    lea rbx,[rel sock_tamanho]
    mov rax,[rbx+rcx*8]
    jmp .publicar
%ifdef NET64_LOCAL64
.udp:
    call udp64_slot
    mov edi,eax
    call udp64_carregar
    cmp rax,-11
    jne .resultado
    xor eax,eax
    jmp .publicar
%ifdef TCP64_LOCAL64
.tcp:
    mov edi,21
    call rtl64_chamar
    cdqe
%endif
.resultado:
    test rax,rax
    js .ret
%endif
.publicar:
    mov [r15],eax
    xor eax,eax
.ret:
    ret
.nonblock:
    mov rdi,r15
    mov esi,4
    mov edx,5
    call linux_validar_buffer
    jc .efault
    lea rbx,[rel fd_flags]
    mov edx,[rbx+r12*4]
    and edx,0x8403 ; mantém modo/append, retira O_NONBLOCK
    cmp dword [r15],0
    je .atualizar
    or edx,0x800
.atualizar:
    mov edi,r13d
    mov esi,4 ; F_SETFL preserva as restrições e flags compartilhadas
    jmp linux_fcntl
.enotty:
    mov rax,-25
    ret
.ebadf:
    mov rax,-9
    ret
.efault:
    mov rax,-14
    ret

; statfs(137) e fstatfs(138): estatística do VFS real, sem abrir host.
linux_statfs:
    mov r15,rsi
    mov rsi,rdi
    mov edi,-100
    call vfs_resolver_at
    test rax,rax
    js .ret
    jmp .objeto
.ret:
    ret
.objeto:
    mov r14,rax
    mov rdi,r15
    mov esi,120
    mov edx,7
    call linux_validar_buffer
    jc .efault
    mov edi,9
    mov rsi,r14
    xor edx,edx
    xor ecx,ecx
    mov r9d,VFS_RENAME64 ; buffer supervisor separado da fonte
    call vfs_chamar
    test rax,rax
    js .ret
    mov rsi,VFS_RENAME64
    mov rdi,r15
    mov ecx,15
    cld
    rep movsq
    xor eax,eax
    ret
.efault:
    mov rax,-14
    ret
linux_fstatfs:
    mov r15,rsi
    mov edi,edi
    cmp edi,3
    jae .arquivo
    bt dword [rel std_ativos],edi
    jnc .ebadf
    jmp .nao
.arquivo:
    call fd_validar
    jc .ebadf
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],VFS_REG
    je .id
    cmp byte [rbx+r12],VFS_DIR
    jne .nao
.id:
    lea rbx,[rel fd_objeto]
    movzx eax,byte [rbx+r12]
    jmp linux_statfs.objeto
.ebadf:
    mov rax,-9
    ret
.nao:
    mov rax,-95
    ret

; fsync(74)/fdatasync(75)/syncfs(306): VFS privado em RAM/snapshot RO.
; Escritas temporárias já são síncronas na RAM. Não prometem durabilidade,
; não acionam ATA, não publicam snapshot, não propagam nada ao host.
linux_fsync:
    call linux_syncfs
    cmp rax,-95
    jne .fim
    mov rax,-22 ; descritor existente sem método fsync (pipe/console/socket)
.fim:
    ret

linux_syncfs:
    mov edi,edi
    cmp edi,3
    jae .arquivo
    bt dword [rel std_ativos],edi
    jnc .ebadf
    jmp .nao
.arquivo:
    call fd_validar
    jc .ebadf
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],VFS_REG
    je .id
    cmp byte [rbx+r12],VFS_DIR
    jne .nao
.id:
    lea rbx,[rel fd_objeto]
    movzx esi,byte [rbx+r12]
    mov edi,9 ; VFS_STATFS valida objeto vivo, inclusive unlink + FD aberto
    xor edx,edx
    xor ecx,ecx
    mov r9d,VFS_RENAME64
    jmp vfs_chamar ; retorna estado real do namespace, sem I/O
.ebadf:
    mov rax,-9
    ret
.nao:
    mov rax,-95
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

; statx(dirfd,path,flags,mask,buf), estrutura Linux de 256 bytes.
; Atributos sem suporte (timestamps reais, mount id, btime etc.) ficam
; zerados e máscara não os anuncia. Nlink de temporário removido=0.
linux_statx:
    test r10d,0x80000000
    jnz mem_einval
    test edx,~0x7900 ; NOFOLLOW, NO_AUTOMOUNT, EMPTY_PATH e sync
    jnz mem_einval
    mov eax,edx
    and eax,0x6000
    cmp eax,0x6000
    je mem_einval
    mov r15,r8
    mov r10d,edx
    and r10d,0x1100
    call linux_stat_meta_at
    test rax,rax
    js .fim
    mov rdi,r15
    mov esi,256
    mov edx,7
    call linux_validar_buffer
    jc .efault
    mov r12,rdi
    xor eax,eax
    mov ecx,32
    cld
    rep stosq
    mov dword [r12],0x71f ; TYPE MODE NLINK UID GID INO SIZE BLOCKS
    mov dword [r12+4],4096
    mov dword [r12+16],1
    mov [r12+28],r14w
    mov eax,r14d
    and eax,0xf000
    cmp eax,0x4000
    jne .nlink
    mov dword [r12+16],2
.nlink:
    call temporario_sem_links
    test eax,eax
    jz .links_ok
    mov dword [r12+16],0
.links_ok:
    call linux_stat_dono
    mov [r12+20],eax ; statx uid
    mov [r12+24],eax ; statx gid
    mov [r12+32],r13
    mov [r12+40],r11
    lea rax,[r11+511]
    shr rax,9
    mov [r12+48],rax
    xor eax,eax
.fim:
    ret
.efault:
    mov rax,-14
    ret

; cwd por objeto canônico, compartilhado pelas threads do perfil atual.
linux_chdir:
    mov rsi,rdi
    mov edi,-100
    call vfs_resolver_at
    test rax,rax
    js .fim
    mov r12,rax
    mov edi,2 ; VFS_TIPO
    mov rsi,rax
    xor edx,edx
    xor ecx,ecx
    xor r9d,r9d
    call vfs_chamar
    cmp eax,VFS_DIR
    jne .enotdir
    mov [rel linux_cwd64],r12d
    xor eax,eax
.fim:
    ret
.enotdir:
    mov rax,-20
    ret

linux_fchdir:
    call fd_validar
    jc .ebadf
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],VFS_DIR
    jne .enotdir
    lea rbx,[rel fd_objeto]
    movzx eax,byte [rbx+r12]
    mov [rel linux_cwd64],eax
    xor eax,eax
    ret
.ebadf:
    mov rax,-9
    ret
.enotdir:
    mov rax,-20
    ret

; getcwd devolve comprimento inclusive NUL, sem escrever em buffer insuficiente.
linux_getcwd:
    mov r12,rdi
    mov r13,rsi
    mov edi,8 ; VFS_CWD_PATH
    mov esi,[rel linux_cwd64]
    xor edx,edx
    mov ecx,4096
    mov r9d,VFS_SCRATCH64
    call vfs_chamar
    test rax,rax
    js .fim
    cmp rax,r13
    ja .range
    mov r14,rax
    mov rdi,r12
    mov rsi,rax
    mov edx,7
    call linux_validar_buffer
    jc .efault
    mov esi,VFS_SCRATCH64
    mov rcx,r14
    cld
    rep movsb
    mov rax,r14
.fim:
    ret
.range:
    mov rax,-34
    ret
.efault:
    mov rax,-14
    ret

; UID/GID do namespace virtual: arquivos de sistema RO pertencem a 0;
; temporários privados e handles de sessão pertencem à identidade1000.
; R13=inode, retorna EAX; não consulta nem altera credenciais do host.
linux_stat_dono:
    xor eax,eax
    cmp r13d,TMP_DIR
    je .sessao
    cmp r13d,0x10000
    jae .sessao
    cmp r13d,TMP_ID
    jb .fim
    cmp r13d,TMP_END
    jae .fim
.sessao:
    mov eax,1000
.fim:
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
    mov eax,r14d
    and eax,0xf000
    cmp eax,0x4000
    jne .modo_ok
    mov qword [r12+16],2
.modo_ok:
    call temporario_sem_links
    test eax,eax
    jz .links_ok
    mov qword [r12+16],0
.links_ok:
    call linux_stat_dono
    mov [r12+28],eax ; stat uid
    mov [r12+32],eax ; stat gid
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
    lea rdx,[rel fd_flags]
    cmp dword [rdx+rcx*4],0
    jne falha64
    lea rdx,[rel fd_desc_refs]
    cmp byte [rdx+rcx],0
    jne falha64
    lea rdx,[rel fd_mapa]
    cmp byte [rdx+rcx],0
    jne falha64
    lea rdx,[rel fd_cloexec]
    cmp byte [rdx+rcx],0
    jne falha64
    inc ecx
    cmp ecx,FD_MAX
    jb .loop
    mov edi,TMP_BASE
    mov ecx,TMP_BYTES/8
    xor eax,eax
    cld
    repe scasq
    jne falha64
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
    cmp eax,TMP_ID
    jae temporario_objeto_id
%ifdef BRFS_LOCAL64
    cmp eax,32
    jb .ramfs
    cmp byte [rel brfs_montado],1
    jne falha64
    sub eax,32
    cmp eax,[abs BRFS_PLANO64+12]
    jae falha64
    imul rax,80
    lea rbx,[abs BRFS_PLANO64+24]
    add rbx,rax
    cmp dword [rbx],1
    jne falha64
    mov r11d,[rbx+4]
    mov r10d,[rbx+8]
    lea rax,[r10+r11]
    mov ebx,[abs BRFS_PLANO64+8]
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
align 4
fd_flags: times FD_MAX dd 0
fd_desc_refs: times FD_MAX db 0
fd_mapa: times FD_MAX db 0
fd_cloexec: times FD_MAX db 0

section .bss align=8
linux_cwd64: resd 1
vfs_registro: resb 88
