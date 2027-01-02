; VirtualAlloc/VirtualFree: perfil Win64 restrito, oito slots de 64KiB.
; Usa VM com páginas privadas, sem W+X; release valida grupo original.
%define WIN_MEM_SLOTS 8
%define WIN_MEM_GRAN 65536
section .text
bits 64
win_virtual_alloc:
    cmp qword [rel modo_amplo],1
    jne win_file_nao_suportado
    cmp qword [rel amplo_passo],26
    jne win_file_nao_suportado
    test rdi,rdi ; apenas endereço escolhido pelo kernel
    jnz .falha
    test rsi,rsi
    jz .falha
    cmp rsi,WIN_MEM_GRAN
    ja .falha
    cmp edx,0x3000 ; MEM_RESERVE | MEM_COMMIT
    jne .falha
    cmp r10d,4 ; PAGE_READWRITE
    je .rw
    cmp r10d,2 ; PAGE_READONLY
    jne .falha
    mov edx,1
    jmp .protecao
.rw:
    mov edx,3
.protecao:
    lea rbx,[rel win_mem_sizes]
    xor ecx,ecx
.buscar:
    cmp qword [rbx+rcx*8],0
    je .livre
    inc ecx
    cmp ecx,WIN_MEM_SLOTS
    jb .buscar
    jmp .memoria
.livre:
    mov rdi,[rel linux_mmap_base]
    test rdi,WIN_MEM_GRAN-1
    jnz falha64
    mov eax,ecx
    shl rax,16
    add rdi,rax
    add rsi,4095
    and rsi,-4096
    push rcx
    push rsi
    mov r10d,0x100022 ; MAP_FIXED_NOREPLACE | PRIVATE | ANON
    mov r8,-1
    xor r9d,r9d
    call linux_mmap
    pop rsi
    pop rcx
    test rax,rax
    js .map_erro
    lea rbx,[rel win_mem_sizes]
    mov [rbx+rcx*8],rsi
    lea rbx,[rel win_mem_groups]
    mov rdx,[rel mmap_grupo_seq]
    mov [rbx+rcx*8],rdx
    jmp linux_syscall.retorno
.map_erro:
    cmp rax,-12
    jne .falha
.memoria:
    mov dword [rel win_last_error],8
    jmp .ret_erro
.falha:
    mov dword [rel win_last_error],87
.ret_erro:
    xor eax,eax
    jmp linux_syscall.retorno

win_virtual_free:
    cmp qword [rel modo_amplo],1
    jne win_file_nao_suportado
    cmp qword [rel amplo_passo],26
    jne win_file_nao_suportado
    test rsi,rsi
    jnz .falha
    cmp edx,0x8000 ; MEM_RELEASE
    jne .falha
    cmp rdi,[rel linux_mmap_base]
    jb .endereco
    mov rax,rdi
    sub rax,[rel linux_mmap_base]
    test rax,WIN_MEM_GRAN-1
    jnz .endereco
    shr rax,16
    cmp rax,WIN_MEM_SLOTS
    jae .endereco
    lea rbx,[rel win_mem_sizes]
    mov rsi,[rbx+rax*8]
    test rsi,rsi
    jz .endereco
    lea rbx,[rel win_mem_groups]
    mov rdx,[rbx+rax*8]
    test rdx,rdx
    jz falha64
    ; Não liberar grupo substituído por outra operação de memória.
    mov rcx,rax
    shl rcx,4 ; índice da página inicial
    mov r8,rsi
    shr r8,12
    lea rbx,[rel mmap_grupos]
.validar:
    cmp [rbx+rcx*8],rdx
    jne .endereco
    inc rcx
    dec r8
    jnz .validar
    push rax
    call linux_munmap
    pop rcx
    test rax,rax
    jnz .falha
    lea rbx,[rel win_mem_sizes]
    mov qword [rbx+rcx*8],0
    lea rbx,[rel win_mem_groups]
    mov qword [rbx+rcx*8],0
    mov eax,1
    jmp linux_syscall.retorno
.endereco:
    mov dword [rel win_last_error],487
    jmp .ret_erro
.falha:
    mov dword [rel win_last_error],87
.ret_erro:
    xor eax,eax
    jmp linux_syscall.retorno

; VirtualProtect(lpAddress, dwSize, flNewProtect, lpflOldProtect).
; Intervalo arredondado deve pertencer a um único grupo VirtualAlloc.
; Só PAGE_READONLY/READWRITE (NX); saída validada e disjunta das páginas
; alteradas, inclusive quando o buffer de saída está em outra alocação.
win_virtual_protect:
    cmp qword [rel modo_amplo],1
    jne win_file_nao_suportado
    cmp qword [rel amplo_passo],26
    jne win_file_nao_suportado
    test rsi,rsi
    jz .falha
    cmp edx,2
    je .ro
    cmp edx,4
    jne .falha
    mov r14d,3
    jmp .limites
.ro:
    mov r14d,1
.limites:
    mov r15,r10
    mov r12,rdi
    and r12,-4096
    mov r13,rdi
    add r13,rsi
    jc .falha
    add r13,4095
    jc .falha
    and r13,-4096
    cmp r13,r12
    jbe .falha
    sub r13,r12 ; tamanho arredondado
    cmp r12,[rel linux_mmap_base]
    jb .endereco
    mov rax,r12
    sub rax,[rel linux_mmap_base]
    mov r8,rax
    shr r8,16
    cmp r8,WIN_MEM_SLOTS
    jae .endereco
    and eax,WIN_MEM_GRAN-1
    lea rbx,[rel win_mem_sizes]
    mov rcx,[rbx+r8*8]
    test rcx,rcx
    jz .endereco
    add rax,r13
    jc .falha
    cmp rax,rcx
    ja .endereco
    ; Validar a saída integralmente antes das PTEs, e impedir sobreposição.
    mov rdi,r15
    mov esi,4
    mov edx,7
    call linux_validar_buffer
    jc .ponteiro
    lea rax,[r12+r13]
    cmp r15,rax
    jae .saida_ok
    lea rax,[r15+4]
    cmp rax,r12
    ja .falha
.saida_ok:
    mov r8,r12
    sub r8,[rel linux_mmap_base]
    shr r8,16
    lea rbx,[rel win_mem_groups]
    mov r9,[rbx+r8*8]
    test r9,r9
    jz .falha
    mov r8,r12
    sub r8,[rel linux_mmap_base]
    shr r8,12
    mov rcx,r13
    shr rcx,12
    mov rdi,r12
    mov r11,[rel linux_pd_ativo]
    xor esi,esi ; proteção antiga da primeira página
.validar:
    lea rbx,[rel mmap_grupos]
    cmp [rbx+r8*8],r9
    jne .falha
    mov rax,rdi
    call linux_pte_buscar
    test rax,rax
    jz .falha
    mov rax,[rax]
    test rax,rax ; NX deve estar marcado
    jns .falha
    mov edx,eax
    and edx,5
    cmp edx,5 ; PRESENTE e USUÁRIO
    jne .falha
    mov rdx,rax
    and edx,0xfffff000
    lea rbx,[rel mmap_frames]
    cmp rdx,[rbx+r8*8]
    jne .falha
    test esi,esi
    jnz .proxima
    mov esi,2
    test eax,2
    jz .proxima
    mov esi,4
.proxima:
    inc r8
    add rdi,4096
    dec rcx
    jnz .validar
    push rsi
    push r15
    mov rdi,r12
    mov rsi,r13
    mov edx,r14d
    call linux_mprotect
    pop r15
    pop r8
    test rax,rax
    jnz .falha
    mov [r15],r8d
    mov eax,1
    jmp linux_syscall.retorno
.endereco:
    mov dword [rel win_last_error],487
    jmp .ret_erro
.ponteiro:
    mov dword [rel win_last_error],998
    jmp .ret_erro
.falha:
    mov dword [rel win_last_error],87
.ret_erro:
    xor eax,eax
    jmp linux_syscall.retorno

; Após recolhimento genérico dos quadros do processo já suspenso.
win_mem_final:
    lea rdi,[rel win_mem_sizes]
    mov ecx,WIN_MEM_SLOTS*2
    xor eax,eax
    cld
    rep stosq
    mov dword [rel win_last_error],0
    ret

section .bss align=8
win_mem_sizes: resq WIN_MEM_SLOTS
win_mem_groups: resq WIN_MEM_SLOTS
