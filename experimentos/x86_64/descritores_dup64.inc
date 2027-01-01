; Duplica descritores 3..10, compartilhando descrição aberta (posição,
; flags de status e referência do inode), mas CLOEXEC é por descritor.
; Descritores de console 0..2 ainda têm representação particular.
section .text
bits 64

; R12 descrição válida, ESI menor FD permitido, EDX CLOEXEC 0/1.
fd_duplicar_desde:
    cmp esi,3
    jae .inicio
    mov esi,3
.inicio:
    cmp esi,3+FD_MAX
    jae mem_einval
    lea ecx,[esi-3]
.buscar:
    bt dword [rel fd_ativos],ecx
    jnc .publicar
    inc ecx
    cmp ecx,FD_MAX
    jb .buscar
    mov rax,-24
    ret
.publicar:
    jmp fd_duplicar_slot

; R12 descrição válida, ECX slot externo livre, EDX CLOEXEC.
fd_duplicar_slot:
    cmp ecx,FD_MAX
    jae falha64
    bt dword [rel fd_ativos],ecx
    jc falha64
    lea rbx,[rel fd_desc_refs]
    cmp byte [rbx+r12],0
    je falha64
    cmp byte [rbx+r12],FD_MAX
    jae falha64
    inc byte [rbx+r12]
    lea rbx,[rel fd_mapa]
    mov [rbx+rcx],r12b
    lea rbx,[rel fd_cloexec]
    mov [rbx+rcx],dl
    bts dword [rel fd_ativos],ecx
    lea eax,[ecx+3]
    ret

linux_dup:
    call fd_validar
    jc fd_dup_erro_origem
    mov esi,3
    xor edx,edx
    jmp fd_duplicar_desde

; dup2(oldfd,newfd): permite identidade; flags zerados no novo FD.
linux_dup2:
    mov edi,edi
    mov esi,esi
    cmp edi,esi
    jne .duplicar
    call fd_validar
    jc fd_dup_erro_origem
    mov eax,edi
    ret
.duplicar:
    xor edx,edx
    jmp linux_dup_alvo

; dup3(oldfd,newfd,flags): somente O_CLOEXEC, identidade inválida.
linux_dup3:
    cmp edx,0
    je .flags
    cmp edx,0x80000
    jne mem_einval
    mov edx,1
.flags:
    cmp edi,esi
    je mem_einval

linux_dup_alvo:
    mov r14d,esi
    mov r15d,edx
    call fd_validar
    jc fd_dup_erro_origem
    cmp r14d,3
    jb .console
    cmp r14d,3+FD_MAX
    jae fd_dup_ebadf
    mov r13,r12 ; descrição original permanece referenciada por oldfd
    lea ecx,[r14d-3]
    bt dword [rel fd_ativos],ecx
    jnc .livre
    mov edi,r14d
    call linux_close
    test rax,rax
    jnz falha64
.livre:
    mov r12,r13
    lea ecx,[r14d-3]
    mov edx,r15d
    jmp fd_duplicar_slot
.console:
    jmp fd_dup_enosys

fd_dup_erro_origem:
    cmp edi,3
    jae fd_dup_ebadf
    bt dword [rel std_ativos],edi
    jnc fd_dup_ebadf
fd_dup_enosys:
    mov rax,-38
    ret
fd_dup_ebadf:
    mov rax,-9
    ret
