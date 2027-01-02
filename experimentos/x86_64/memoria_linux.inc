; Subconjunto mmap/mprotect/munmap, até 1024 páginas privadas de 4 KiB.
; MAP_PRIVATE ramfs e substituições FIXED estritamente no pool do processo.
%define U_MMAP 0x403000
%define MMAP_PAGINAS 16
%define MMAP_MAX_PAGINAS 1024
%define MMAP_BYTES (MMAP_PAGINAS*4096)
section .text
bits 64

; EDX prot -> RAX flags PTE, zero = PROT_NONE, -1 = inválido.
mem_protecao:
    xor eax,eax
    test edx,edx
    jz .fim
    cmp edx,1
    je .leitura
    cmp edx,3
    je .escrita
    cmp edx,5
    je .execucao
    mov rax,-1
    ret
.leitura:
    mov eax,5
    bts rax,63
    ret
.escrita:
    mov eax,7
    bts rax,63
    ret
.execucao:
    mov eax,5
.fim:
    ret

linux_mmap:
    test r10,0x10 ; MAP_FIXED pode substituir páginas em uso
    jz .sem_guard
    call thread_mem_proteger
    jc mem_ebusy
.sem_guard:
    test rsi,rsi
    jz mem_einval
    mov rax,[rel linux_mmap_paginas]
    shl rax,12
    cmp rsi,rax
    ja mem_enomem
    mov rax,rdx
    shr rax,32
    jnz mem_einval
    call mem_protecao
    cmp rax,-1
    je mem_einval
    mov r14,rax
    lea r13,[rsi+4095]
    shr r13,12
    ; Somente PRIVATE, ANONYMOUS, FIXED, FIXED_NOREPLACE, DENYWRITE e EXECUTABLE (dicas históricas).
    mov rax,r10
    and rax,~0x121832
    jnz mem_einval
    test r10,2
    jz mem_einval
    test r10,0x20000 ; MAP_STACK, dica somente para região anônima
    jz .flags_stack
    test r10,0x20
    jz mem_einval
.flags_stack:
    mov rax,r10
    and eax,0x100010
    cmp eax,0x100010
    je mem_einval
    mov [rel mmap_flags],r10
    mov [rel mmap_endereco],rdi
    mov qword [rel mmap_fonte],0
    mov qword [rel mmap_restante],0
    test r9,4095
    jnz mem_einval
    test r10,0x20
    jz .arquivo
    cmp r8d,-1
    jne mem_einval
    test r9,r9
    jnz mem_einval
    jmp .endereco
.arquivo:
    mov rdi,r8
    call fd_validar
    jc .ebadf
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],1
    jne .enodev
    lea rbx,[rel fd_flags]
    mov eax,[rbx+r12*4]
    and eax,3
    cmp eax,1
    je .eacces
    call ramfs_objeto
    ; Não simula SIGBUS: recusa páginas inteiramente além do EOF.
    cmp r9,r11
    jae mem_einval
    lea rax,[r11+4095]
    and rax,-4096
    sub rax,r9
    mov rcx,r13
    shl rcx,12
    cmp rcx,rax
    ja mem_einval
    add r10,r9
    sub r11,r9
    mov [rel mmap_fonte],r10
    mov [rel mmap_restante],r11
.endereco:
    mov rdi,[rel mmap_endereco]
    mov r10,[rel mmap_flags]
    test r10,0x100010
    jnz .fixo
    test rdi,rdi ; dica de endereço ainda não implementada
    jnz mem_einval
    xor edi,edi
    xor ecx,ecx
    lea rbx,[rel mmap_frames]
.buscar:
    cmp rdi,[rel linux_mmap_paginas]
    jae mem_enomem
    cmp qword [rbx+rdi*8],0
    jne .reiniciar
    inc rcx
    cmp rcx,r13
    je .reservar
    jmp .proxima
.reiniciar:
    xor ecx,ecx
.proxima:
    inc rdi
    jmp .buscar
.reservar:
    lea r12,[rdi+1]
    sub r12,r13
    jmp .preparar
.fixo:
    test rdi,4095
    jnz mem_einval
    cmp rdi,[rel linux_mmap_base]
    jb mem_einval
    sub rdi,[rel linux_mmap_base]
    shr rdi,12
    mov r12,rdi
    cmp r12,[rel linux_mmap_paginas]
    jae mem_einval
    lea rax,[r12+r13]
    cmp rax,[rel linux_mmap_paginas]
    ja mem_einval
    lea rbx,[rel mmap_frames]
.validar_fixo:
    cmp qword [rbx+rdi*8],0
    je .vaga
    test r10,0x100000
    jnz .eexist
    jmp .proximo_fixo
.vaga:
    test r10,0x10 ; FIXED só substitui páginas já reservadas
    jnz mem_einval
.proximo_fixo:
    inc rdi
    cmp rdi,rax
    jb .validar_fixo
.preparar:
    ; Mantém reserva e PTEs originais até que todos os quadros novos
    ; estejam prontos, incluindo cópia privada e cauda EOF zerada.
    xor r15d,r15d
.alocar:
    call quadros_alocar
    test rax,rax
    jz .rollback
    lea rbx,[rel mmap_novos]
    mov [rbx+r15*8],rax
    mov rsi,[rel mmap_fonte]
    mov rcx,[rel mmap_restante]
    test rcx,rcx
    jz .copiado
    mov edx,4096
    cmp rcx,rdx
    cmova rcx,rdx
    sub [rel mmap_restante],rcx
    add [rel mmap_fonte],rcx
    mov rdi,rax
    cld
    rep movsb
.copiado:
    inc r15
    cmp r15,r13
    jb .alocar
    inc qword [rel mmap_grupo_seq]
    jz falha64
    xor r15d,r15d
.mapear:
    lea rsi,[r12+r15]
    lea rbx,[rel mmap_frames]
    mov rdx,[rbx+rsi*8]
    push rdx
    lea rcx,[rel mmap_novos]
    mov rax,[rcx+r15*8]
    mov qword [rcx+r15*8],0
    mov [rbx+rsi*8],rax
    lea rbx,[rel mmap_grupos]
    mov rdx,[rel mmap_grupo_seq]
    mov [rbx+rsi*8],rdx
    btr dword [rel mmap_anon],esi
    test qword [rel mmap_flags],0x20
    jz .tipo_mapeado
    bts dword [rel mmap_anon],esi
.tipo_mapeado:
    mov r10,r14
    call mem_pte
    cmp rsi,32
    jae .liberar_antigo
    bts dword [rel mmap_ocupadas],esi
.liberar_antigo:
    pop rdx
    test rdx,rdx
    jz .mapear_proximo
    call quadros_liberar
    cmp rax,1
    jne falha64
.mapear_proximo:
    inc r15
    cmp r15,r13
    jb .mapear
    mov rax,r12
    shl rax,12
    add rax,[rel linux_mmap_base]
    ret
.rollback:
    test r15,r15
    jz mem_enomem
    dec r15
    lea rbx,[rel mmap_novos]
    mov rdx,[rbx+r15*8]
    mov qword [rbx+r15*8],0
    call quadros_liberar
    cmp rax,1
    jne falha64
    jmp .rollback
.ebadf:
    mov rax,-9
    ret
.eacces:
    mov rax,-13
    ret
.enodev:
    mov rax,-19
    ret
.eexist:
    mov rax,-17
    ret

; RSI índice, RAX físico, R10 flags. Invalida TLB no espaço corrente.
mem_pte:
    test r10,r10
    jz .nao_presente
    or rax,r10
    jmp .gravar
.nao_presente:
    xor eax,eax
.gravar:
    mov rdx,[rel linux_mmap_base]
    jmp linux_pte_gravar

; Valida intervalo ocupado no pool; RSI índice, R9 quantidade.
; CF=1 erro, sem efeitos colaterais.
mem_intervalo:
    cmp rdi,[rel linux_mmap_base]
    jb .erro
    mov rax,[rel linux_mmap_base]
    mov rcx,[rel linux_mmap_paginas]
    shl rcx,12
    add rax,rcx
    cmp rdi,rax
    jae .erro
    test edi,4095
    jnz .erro
    test rsi,rsi
    jz .erro
    cmp rsi,rcx
    ja .erro
    lea r9,[rsi+4095]
    shr r9,12
    mov rsi,rdi
    sub rsi,[rel linux_mmap_base]
    shr rsi,12
    lea rax,[rsi+r9]
    cmp rax,[rel linux_mmap_paginas]
    ja .erro
    lea rbx,[rel mmap_frames]
    mov rcx,rsi
.validar:
    cmp qword [rbx+rcx*8],0
    je .erro
    inc rcx
    cmp rcx,rax
    jb .validar
    clc
    ret
.erro:
    stc
    ret

linux_mprotect:
    call thread_mem_proteger
    jc mem_ebusy
    ; Programa com PT_INTERP: a unica alteração fora de mmap é tornar
    ; exatamente seu RELRO previamente validado somente leitura/NX.
    lea r12,[rel linux_relro_inicio]
    cmp qword [r12],0
    je .relro2
    cmp rdi,[r12]
    je .relro_validar
.relro2:
    lea r12,[rel linux_relro2_inicio]
    cmp qword [r12],0
    je .anonimo
    cmp rdi,[r12]
    jne .anonimo
.relro_validar:
    cmp rdx,1
    jne mem_einval
    mov rax,[r12+8]
    sub rax,rdi
    cmp rsi,rax
    jne mem_einval
    cmp qword [r12+16],0
    jne mem_einval
    mov rcx,rsi
    shr rcx,12
    mov r11,[rel linux_pd_ativo]
    ; Validação integral antes de alterar qualquer PTE.
    mov r8,rdi
    mov r9,rcx
.validar_relro:
    mov rax,r8
    call linux_pte_buscar
    test rax,rax
    jz mem_einval
    mov rdx,[rax]
    test rdx,rdx
    jns mem_einval
    and edx,7
    cmp edx,7
    jne mem_einval
    add r8,4096
    dec r9
    jnz .validar_relro
.relro:
    mov rax,rdi
    call linux_pte_buscar
    test rax,rax
    jz falha64
    and qword [rax],-3
    invlpg [rdi]
    add rdi,4096
    dec rcx
    jnz .relro
    mov qword [r12+16],1
    xor eax,eax
    ret
.anonimo:
    call mem_intervalo
    jc mem_einval
    call mem_protecao
    cmp rax,-1
    je mem_einval
    mov r10,rax
.aplicar:
    lea rbx,[rel mmap_frames]
    mov rax,[rbx+rsi*8]
    call mem_pte
    inc rsi
    dec r9
    jnz .aplicar
    xor eax,eax
    ret

linux_munmap:
    call thread_mem_proteger
    jc mem_ebusy
    call mem_intervalo
    jc mem_einval
    mov r12,rsi
    mov r13,r9
.limpar:
    mov rsi,r12
    xor r10d,r10d
    xor eax,eax
    call mem_pte
    cmp r12,32
    jae .limpar_quadro
    btr dword [rel mmap_ocupadas],r12d
.limpar_quadro:
    lea rbx,[rel mmap_frames]
    mov rdx,[rbx+r12*8]
    mov qword [rbx+r12*8],0
    lea rbx,[rel mmap_grupos]
    mov qword [rbx+r12*8],0
    btr dword [rel mmap_anon],r12d
    call quadros_liberar
    cmp rax,1
    jne falha64
    inc r12
    dec r13
    jnz .limpar
    xor eax,eax
    ret

; mincore(27): reservas do pool mmap são residentes mesmo PROT_NONE.
; Valida toda a extensão e o vetor RW antes de publicar qualquer byte.
linux_mincore:
    test edi,4095
    jnz mem_einval
    test rsi,rsi
    jz .ok
    mov r14,rdx
    call mem_intervalo
    jc mem_enomem
    mov r15,r9
    mov rdi,r14
    mov rsi,r15
    mov edx,7
    call linux_validar_buffer
    jc .efault
    mov rcx,r15
    mov al,1
    cld
    rep stosb
.ok:
    xor eax,eax
    ret
.efault:
    mov rax,-14
    ret

; madvise(28): NORMAL/RANDOM/SEQUENTIAL/WILLNEED são dicas sobre
; memória já residente. DONTNEED zera somente quadros anônimos privados.
; Nunca descarta cópia de arquivo ou áreas de threads vivas.
linux_madvise:
    test edi,4095
    jnz mem_einval
    cmp edx,4
    ja mem_einval
    test rsi,rsi
    jz .ok
    cmp edx,4
    jne .intervalo
    call thread_mem_proteger
    jc mem_ebusy
.intervalo:
    mov r14d,edx
    call mem_intervalo
    jc mem_enomem
    cmp r14d,4
    jne .ok
    mov rcx,rsi
    lea r15,[rsi+r9]
.validar_anon:
    bt dword [rel mmap_anon],ecx
    jnc mem_einval
    inc rcx
    cmp rcx,r15
    jb .validar_anon
    ; Todo intervalo validado; mantém quadros, grupos e PTEs inalterados.
.zerar:
    lea rbx,[rel mmap_frames]
    mov rdi,[rbx+rsi*8]
    xor eax,eax
    mov ecx,512
    cld
    rep stosq
    inc rsi
    cmp rsi,r15
    jb .zerar
.ok:
    xor eax,eax
    ret

mem_ebusy:
    mov rax,-16
    ret
mem_einval:
    mov rax,-22
    ret
mem_enomem:
    mov rax,-12
    ret

memoria_linux_final:
    cmp dword [rel mmap_ocupadas],0
    jne falha64
    mov rdx,[rel linux_mmap_base]
    xor ecx,ecx
    mov r11,[rel linux_pd_ativo]
.verificar:
    mov rax,rcx
    shl rax,12
    add rax,rdx
    call linux_pte_buscar
    test rax,rax
    jz falha64
    cmp qword [rax],0
    jne falha64
    lea r8,[rel mmap_frames]
    cmp qword [r8+rcx*8],0
    jne falha64
    inc ecx
    cmp rcx,[rel linux_mmap_paginas]
    jb .verificar
    ; Nenhum quadro pode sobreviver fora da capacidade ativa.
    lea r8,[rel mmap_frames]
    xor ecx,ecx
.verificar_todos:
    cmp qword [r8+rcx*8],0
    jne falha64
    lea r9,[rel mmap_novos]
    cmp qword [r9+rcx*8],0
    jne falha64
    lea r9,[rel mmap_grupos]
    cmp qword [r9+rcx*8],0
    jne falha64
    bt dword [rel mmap_anon],ecx
    jc falha64
    inc ecx
    cmp ecx,MMAP_MAX_PAGINAS
    jb .verificar_todos
    mov qword [rel mmap_grupo_seq],0
    lea rsi,[rel msg_mmap]
    call texto64
    ret

section .rodata
msg_mmap db "FURYA64: MMAP MPROTECT MUNMAP SEM PAGINAS VAZADAS OK",10,0
section .data align=4
mmap_ocupadas dd 0
section .bss align=8
mmap_grupo_seq: resq 1
mmap_grupos: resq MMAP_MAX_PAGINAS
mmap_frames: resq MMAP_MAX_PAGINAS
mmap_anon: resd MMAP_MAX_PAGINAS/32
mmap_novos: resq MMAP_MAX_PAGINAS
mmap_flags: resq 1
mmap_endereco: resq 1
mmap_fonte: resq 1
mmap_restante: resq 1
