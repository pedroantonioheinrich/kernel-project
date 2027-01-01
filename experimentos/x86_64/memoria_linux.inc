; Subconjunto mmap/mprotect/munmap, até 1024 páginas privadas de 4 KiB.
; Usa quadros do mapa físico validado; não implementa MAP_FIXED.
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
    test rdi,rdi ; somente endereços escolhidos pelo kernel
    jnz mem_einval
    test rsi,rsi
    jz mem_einval
    mov rax,[rel linux_mmap_paginas]
    shl rax,12
    cmp rsi,rax
    ja mem_enomem
    cmp r10,0x22 ; MAP_PRIVATE | MAP_ANONYMOUS
    jne mem_einval
    cmp r8,-1
    jne mem_einval
    test r9,r9
    jnz mem_einval
    call mem_protecao
    cmp rax,-1
    je mem_einval
    mov r10,rax
    lea r9,[rsi+4095]
    shr r9,12
    ; Busca sequência livre pelo quadro real, inclusive PROT_NONE reservado.
    xor edi,edi
    xor ecx,ecx
    lea rbx,[rel mmap_frames]
.buscar:
    cmp rdi,[rel linux_mmap_paginas]
    jae mem_enomem
    cmp qword [rbx+rdi*8],0
    jne .reiniciar
    inc rcx
    cmp rcx,r9
    je .reservar
    jmp .proxima
.reiniciar:
    xor ecx,ecx
.proxima:
    inc rdi
    jmp .buscar
.reservar:
    ; Reserva física transacional: só publica PTEs depois de alocar tudo.
    mov r12,rdi
    sub r12,r9
    inc r12             ; início virtual da sequência
    mov r13,r9          ; quantidade
    mov r14,r10         ; proteção
    xor r15d,r15d       ; quadros obtidos
.alocar:
    call quadros_alocar
    test rax,rax
    jz .rollback
    lea rbx,[rel mmap_frames]
    lea rcx,[r12+r15]
    mov [rbx+rcx*8],rax
    inc r15
    cmp r15,r13
    jb .alocar
    mov rsi,r12
    mov r9,r13
    mov r10,r14
.mapear:
    lea rbx,[rel mmap_frames]
    mov rax,[rbx+rsi*8]
    call mem_pte
    cmp rsi,32
    jae .mapear_proximo
    bts dword [rel mmap_ocupadas],esi ; espelho legado, 32 primeiros
.mapear_proximo:
    inc rsi
    dec r9
    jnz .mapear
    mov rax,r12
    shl rax,12
    add rax,[rel linux_mmap_base]
    ret
.rollback:
    test r15,r15
    jz mem_enomem
    dec r15
    lea rbx,[rel mmap_frames]
    lea rcx,[r12+r15]
    mov rdx,[rbx+rcx*8]
    mov qword [rbx+rcx*8],0
    call quadros_liberar
    cmp rax,1
    jne falha64
    jmp .rollback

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
    ; Programa com PT_INTERP: a unica alteração fora de mmap é tornar
    ; exatamente seu RELRO previamente validado somente leitura/NX.
    cmp qword [rel linux_relro_inicio],0
    je .anonimo
    cmp rdi,[rel linux_relro_inicio]
    jne .anonimo
    cmp rdx,1
    jne mem_einval
    mov rax,[rel linux_relro_fim]
    sub rax,rdi
    cmp rsi,rax
    jne mem_einval
    cmp qword [rel linux_relro_feito],0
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
    mov qword [rel linux_relro_feito],1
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
    call quadros_liberar
    cmp rax,1
    jne falha64
    inc r12
    dec r13
    jnz .limpar
    xor eax,eax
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
    inc ecx
    cmp ecx,MMAP_MAX_PAGINAS
    jb .verificar_todos
    lea rsi,[rel msg_mmap]
    call texto64
    ret

section .rodata
msg_mmap db "FURYA64: MMAP MPROTECT MUNMAP SEM PAGINAS VAZADAS OK",10,0
section .data align=4
mmap_ocupadas dd 0
section .bss align=8
mmap_frames: resq MMAP_MAX_PAGINAS
