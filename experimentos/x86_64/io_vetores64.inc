; I/O posicional e vetorial dos arquivos regulares da VFS.
; Limite: 16 vetores/4096 bytes, todos os descritores/buffers capturados
; e validados antes de copiar ou mudar a posição. Sem preempção em CPL0.
%define IOV_MAX64 16
%define IOV_CAP64 4096
section .text
bits 64
iov_reset:
    lea rdi,[rel iov_cache]
    xor eax,eax
    mov ecx,IOV_MAX64*2+1
    cld
    rep stosq
    mov byte [rel iov_direcao],0
    mov byte [rel iov_append],0
    ret

linux_pwrite64:
    call fd_validar
    jc .ebadf
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],VFS_REG
    jne .espipe
    test r10,r10
    js mem_einval
    ; Usa o mesmo motor write. A posição é privada nesta chamada
    ; atômica; O_APPEND mantém o comportamento Linux de append.
    lea rbx,[rel fd_pos]
    push qword [rbx+r12*8]
    mov [rbx+r12*8],r10
    call temporario_write
    lea rbx,[rel fd_pos]
    pop qword [rbx+r12*8]
    ret
.ebadf:
    mov rax,-9
    ret
.espipe:
    mov rax,-29
    ret

; preadv/pwritev Linux AMD64: R10 contém offset de64 bits (R8 alto
; ignorado nesta ABI, como kernel Linux host). Reutiliza motor vetorial,
; restaura posição original da descrição compartilhada em qualquer retorno.
; Não há preempção no CPL0; append conserva semântica pwrite do perfil.
linux_preadv:
    xor r11d,r11d
    jmp linux_iov_posicional
linux_pwritev:
    mov r11d,1
    jmp linux_iov_posicional
; v2 usa R9D para flags e R10 para offset completo. Offset -1 usa
; posição compartilhada; outros offsets preservam posição, inclusive erros.
; RWF_APPEND (0x10) / RWF_NOAPPEND (0x20) definem política da
; escrita por chamada sem mudar F_GETFL. Na leitura são no-op.
; Conflito 0x30 é EINVAL; demais flags EOPNOTSUPP.
linux_preadv2:
    xor r11d,r11d
    jmp linux_iov_v2
linux_pwritev2:
    mov r11d,1
linux_iov_v2:
    test r9d,r9d
    jz .offset
    cmp r9d,0x30
    je mem_einval
    cmp r9d,0x10
    je .append
    cmp r9d,0x20
    jne .eopnotsupp
    test r11b,1
    jz .offset ; flags de append não alteram leitura
    or r11d,8 ; noappend desta chamada
    jmp .offset
.append:
    test r11b,1
    jz .offset
    or r11d,4 ; append desta chamada
.offset:
    cmp r10,-1
    jne linux_iov_posicional
    or r11d,2 ; posição corrente, preservar bit de direção
    jmp linux_iov_posicional
.eopnotsupp:
    mov rax,-95
    ret
linux_iov_posicional:
    mov edi,edi
    cmp edi,3
    jae .fd
    bt dword [rel std_ativos],edi
    jnc iov_ebadf
    mov rax,-29
    ret
.fd:
    call fd_validar
    jc iov_ebadf
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],VFS_DIR
    jne .regular
    test r11b,1
    jz iov_eisdir
    jmp iov_ebadf
.regular:
    cmp byte [rbx+r12],VFS_REG
    jne .espipe
    mov byte [rel iov_append],0
    test r11b,4
    jnz .forcar_append
    test r11b,8
    jz .modo
    mov byte [rel iov_append],2
    jmp .modo
.forcar_append:
    mov byte [rel iov_append],1
.modo:
    test r11b,2
    jnz .corrente
    test r10,r10
    js mem_einval
    lea rbx,[rel fd_pos]
    push r12
    push qword [rbx+r12*8]
    mov [rbx+r12*8],r10
    test r11d,r11d
    jnz .escrever
    call linux_readv
    jmp .restaurar
.escrever:
    call linux_writev_selecionado
.restaurar:
    pop rcx
    pop r12
    lea rbx,[rel fd_pos]
    mov [rbx+r12*8],rcx
    ret
.corrente:
    test r11b,1
    jnz linux_writev_selecionado
    jmp linux_readv
.espipe:
    mov rax,-29
    ret

linux_readv:
    mov edi,edi
    test edi,edi
    jz .stdin
    call fd_validar
    jc iov_ebadf
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],VFS_DIR
    je iov_eisdir
    cmp byte [rbx+r12],VFS_REG
    jne iov_enosys
    lea rbx,[rel fd_flags]
    mov eax,[rbx+r12*4]
    and eax,3
    cmp eax,1
    je iov_ebadf
    mov byte [rel iov_direcao],0
    jmp iov_preparar
.stdin:
    test dword [rel std_ativos],1
    jz iov_ebadf
    cmp rdx,IOV_MAX64
    ja mem_einval
    xor eax,eax ; stdin deste laboratório permanece EOF
    ret

linux_writev_arquivo:
    mov byte [rel iov_append],0
linux_writev_selecionado:
    call fd_validar
    jc iov_ebadf
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],VFS_REG
    jne iov_ebadf
    lea rbx,[rel fd_objeto]
    movzx eax,byte [rbx+r12]
    cmp eax,TMP_ID
    jb iov_ebadf
    cmp eax,TMP_END
    jae iov_ebadf
    lea rbx,[rel fd_flags]
    test dword [rbx+r12*4],3
    jz iov_ebadf
    mov byte [rel iov_direcao],1

iov_preparar:
    test rdx,rdx
    jz iov_zero
    cmp rdx,IOV_MAX64
    ja mem_einval
    mov r13,rdx
    mov rdi,rsi
    mov rsi,rdx
    shl rsi,4
    mov [rel iov_limite],rsi
    mov edx,5
    call linux_validar_buffer
    jc iov_efault
    mov rsi,rdi
    lea rdi,[rel iov_cache]
    lea rcx,[r13*2]
    cld
    rep movsq
    lea r14,[rel iov_cache]
    xor r15d,r15d ; total
    xor r13d,r13d ; offset
.validar:
    mov rdi,[r14+r13]
    mov rsi,[r14+r13+8]
    cmp rsi,IOV_CAP64
    ja mem_einval
    add r15,rsi
    cmp r15,IOV_CAP64
    ja mem_einval
    mov edx,7 ; readv escreve ao usuário
    cmp byte [rel iov_direcao],0
    je .permissao
    mov edx,5 ; writev lê usuário
.permissao:
    call linux_validar_buffer
    jc iov_efault
    add r13,16
    ; Quantidade original em bytes: R14 aponta cache, terminador
    ; é o tamanho da tabela capturada, guardado antes do loop.
    cmp r13,[rel iov_limite]
    jb .validar
    test r15,r15
    jz iov_zero
    cmp byte [rel iov_direcao],1
    je iov_escrever
    ; Leitura de qualquer arquivo regular, inclusive BRFS read-only.
    call ramfs_objeto
    lea rbx,[rel fd_pos]
    mov rax,[rbx+r12*8]
    cmp rax,r11
    jae iov_zero
    sub r11,rax
    add r10,rax ; fonte
    cmp r15,r11
    cmova r15,r11
    ; R15 = quantidade transferível, R10 fonte.
    mov r11,r15
    xor r13d,r13d
.ler:
    test r11,r11
    jz .ler_fim
    mov rdi,[r14+r13]
    mov rcx,[r14+r13+8]
    add r13,16
    cmp rcx,r11
    cmova rcx,r11
    mov rsi,r10
    add r10,rcx
    sub r11,rcx
    rep movsb
    jmp .ler
.ler_fim:
    lea rbx,[rel fd_pos]
    add [rbx+r12*8],r15
    mov rax,r15
    ret

iov_escrever:
    lea rbx,[rel fd_objeto]
    movzx eax,byte [rbx+r12]
    sub eax,TMP_ID
    imul rax,TMP_ITEM
    mov ebx,TMP_BASE
    add rbx,rax
    cmp byte [rbx+8],1
    je .vivo
    cmp byte [rbx+8],2
    jne falha64
.vivo:
    cmp qword [rbx],TMP_CAP
    ja falha64
    mov r8,rbx ; inode supervisor
    lea rbx,[rel fd_pos]
    mov r9,[rbx+r12*8]
    lea rbx,[rel fd_flags]
    cmp byte [rel iov_append],2
    je .pos
    cmp byte [rel iov_append],1
    je .append
    test dword [rbx+r12*4],0x400
    jz .pos
.append:
    mov r9,[r8]
.pos:
    cmp r9,TMP_CAP
    jae .enospc
    mov eax,TMP_CAP
    sub rax,r9
    cmp r15,rax
    cmova r15,rax
    lea r10,[r8+r9+TMP_DADOS]
    mov r11,r15
    xor r13d,r13d
.escrever:
    test r11,r11
    jz .fim
    mov rsi,[r14+r13]
    mov rcx,[r14+r13+8]
    add r13,16
    cmp rcx,r11
    cmova rcx,r11
    mov rdi,r10
    add r10,rcx
    sub r11,rcx
    rep movsb
    jmp .escrever
.fim:
    add r9,r15
    lea rbx,[rel fd_pos]
    mov [rbx+r12*8],r9
    cmp r9,[r8]
    jbe .ret
    mov [r8],r9
.ret:
    mov rax,r15
    ret
.enospc:
    mov rax,-28
    ret

iov_zero:
    xor eax,eax
    ret
iov_ebadf:
    mov rax,-9
    ret
iov_eisdir:
    mov rax,-21
    ret
iov_enosys:
    mov rax,-38
    ret
iov_efault:
    mov rax,-14
    ret

section .bss align=8
alignb 8
iov_cache: resq IOV_MAX64*2
iov_limite: resq 1
iov_direcao: resb 1
iov_append: resb 1
