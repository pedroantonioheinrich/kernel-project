; Ciclo de vida de inode temporário: nome e descritor são independentes.
; Ativo=1 ligado à árvore, ativo=2 desvinculado ainda referenciado.
; R14 id de objeto, RCX índice FD a preservar.
section .text
bits 64
temporario_ref_abrir:
    cmp r14d,TMP_ID
    jb .fim
    cmp r14d,TMP_END
    jae falha64
    mov rax,r14
    sub rax,TMP_ID
    imul rax,TMP_ITEM
    mov ebx,TMP_BASE
    add rbx,rax
    cmp byte [rbx+8],1
    jne falha64
    cmp byte [rbx+9],FD_MAX
    jae falha64
    inc byte [rbx+9]
.fim:
    ret

; R12 índice FD (ainda contém objeto), preserva R12.
temporario_ref_fechar:
    lea rbx,[rel fd_objeto]
    movzx eax,byte [rbx+r12]
    cmp eax,TMP_ID
    jb .fim
    cmp eax,TMP_END
    jae falha64
    sub eax,TMP_ID
    imul rax,TMP_ITEM
    mov ebx,TMP_BASE
    add rbx,rax
    cmp byte [rbx+8],1
    je .ref
    cmp byte [rbx+8],2
    jne falha64
.ref:
    cmp byte [rbx+9],0
    je falha64
    dec byte [rbx+9]
    jnz .fim
    cmp byte [rbx+8],2
    jne .fim
    mov rdi,rbx
    mov ecx,TMP_ITEM/8
    xor eax,eax
    cld
    rep stosq
.fim:
    ret

; R13 inode; EAX=1 se temporário removido mas ainda aberto, senão0.
; Não escreve struct: stat.nlink é QWORD, statx.nlink é DWORD.
temporario_sem_links:
    cmp r13d,TMP_ID
    jb .vivo
    cmp r13d,TMP_END
    jae .vivo
    mov rax,r13
    sub rax,TMP_ID
    imul rax,TMP_ITEM
    mov ebx,TMP_BASE
    cmp byte [rbx+rax+8],2
    jne .vivo
    mov eax,1
    ret
.vivo:
    xor eax,eax
    ret

linux_unlinkat:
    test edx,edx ; sem remoção de diretório neste marco
    jnz mem_einval
    call vfs_capturar_at
    test rax,rax
    js .fim
    mov edi,4 ; unlink de temporário
    xor r9d,r9d
    jmp vfs_chamar
.fim:
    ret

; renameat2(olddirfd,oldpath,newdirfd,newpath,flags).
; Captura os dois caminhos inteiramente antes de publicar mudança.
linux_renameat:
    cmp r8d,1
    ja mem_einval
    mov r15d,edx
    mov r8d,r8d
    mov [rel vfs_rename_req+16],r8
    call vfs_capturar_at
    test rax,rax
    js .fim
    mov [rel vfs_rename_base],rsi
    mov [rel vfs_rename_len],rcx
    inc rcx
    mov rsi,rdx
    mov rdi,VFS_RENAME64
    cld
    rep movsb
    mov edi,r15d
    mov rsi,r10
    call vfs_capturar_at
    test rax,rax
    js .fim
    mov [rel vfs_rename_req],rsi
    mov [rel vfs_rename_req+8],rcx
    mov [rel vfs_rename_req+24],rdx
    mov edi,5 ; rename temporário
    mov rsi,[rel vfs_rename_base]
    mov rdx,VFS_RENAME64
    mov rcx,[rel vfs_rename_len]
    lea r9,[rel vfs_rename_req]
    jmp vfs_chamar
.fim:
    ret

linux_ftruncate:
    call fd_validar
    jc .ebadf
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],VFS_REG
    jne mem_einval
    lea rbx,[rel fd_objeto]
    movzx eax,byte [rbx+r12]
    cmp eax,TMP_ID
    jb .erofs
    cmp eax,TMP_END
    jae .erofs
    lea rbx,[rel fd_flags]
    test dword [rbx+r12*4],3
    jz .ebadf
    mov rcx,rsi ; tamanho
    mov esi,eax ; inode, inclusive desvinculado com FD vivo
    mov edi,6
    xor edx,edx
    xor r9d,r9d
    jmp vfs_chamar
.ebadf:
    mov rax,-9
    ret
.erofs:
    mov rax,-30
    ret

linux_truncate:
    mov r15,rsi
    mov rsi,rdi
    mov edi,-100
    call vfs_capturar_at
    test rax,rax
    js .fim
    mov edi,7
    lea r9,[rel vfs_registro]
    mov [r9],r15
    jmp vfs_chamar
.fim:
    ret

section .bss align=8
alignb 8
vfs_rename_req: resq 4
vfs_rename_base: resq 1
vfs_rename_len: resq 1
