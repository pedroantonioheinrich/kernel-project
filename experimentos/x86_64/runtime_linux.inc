; Primeiros serviços de runtime Linux: cópia validada, TLS FS base e brk.
%define U_BRK 0x420000
%define BRK_PAGINAS 8
%define BRK_BYTES (BRK_PAGINAS*4096)
%define BRK_MAX_PAGINAS 256
%define BRK_GLIBC_PAGINAS 256
%define BRK_GLIBC_BYTES (BRK_GLIBC_PAGINAS*4096)
section .text
bits 64

; RDI endereço, RSI tamanho, EDX bits PTE exigidos (5 leitura, 7 escrita).
; CF=1 se qualquer página não existir/não estiver acessível. Não desreferencia
; ponteiros antes de verificar todas as páginas. Preserva RDI, RSI, EDX.
linux_validar_buffer:
    push r11
    test rsi,rsi
    jz .ok
    cmp rdi,U_CODIGO
    jb .erro
    mov rax,rdi
    add rax,rsi
    jc .erro
    cmp rax,[rel linux_user_fim]
    ja .erro
    dec rax
    and rax,-4096
    mov r8,rax
    mov rcx,rdi
    and rcx,-4096
    mov r11,[rel linux_pd_ativo]
.pagina:
    mov rax,rcx
    call linux_pte_buscar
    test rax,rax
    jz .erro
    mov ebx,[rax]
    and ebx,edx
    cmp ebx,edx
    jne .erro
    cmp rcx,r8
    je .ok
    add rcx,4096
    jmp .pagina
.ok:
    pop r11
    clc
    ret
.erro:
    pop r11
    stc
    ret

linux_arch_prctl:
    cmp rdi,0x1002 ; ARCH_SET_FS
    je .set
    cmp rdi,0x1003 ; ARCH_GET_FS
    je .get
    jmp mem_einval
.set:
    mov rdi,rsi
    test rdi,rdi
    jz .escrever
    mov esi,1
    mov edx,5
    call linux_validar_buffer
    jc .efault
.escrever:
    mov rax,rdi
    mov rdx,rax
    shr rdx,32
    mov ecx,0xc0000100
    wrmsr
    xor eax,eax
    ret
.get:
    mov rdi,rsi
    mov esi,8
    mov edx,7
    call linux_validar_buffer
    jc .efault
    mov ecx,0xc0000100
    rdmsr
    shl rdx,32
    or rax,rdx
    mov [rdi],rax
    xor eax,eax
    ret
.efault:
    mov rax,-14
    ret

; brk mantém o limite em bytes, páginas físicas são mapeadas sob demanda.
; Sem heap fora da reserva do laboratório; erro retorna limite atual (Linux).
linux_brk:
    mov rax,[rel brk_atual]
    test rdi,rdi
    jz .atual
    mov rbx,[rel linux_brk_base]
    cmp rdi,rbx
    jb .atual
    mov rcx,[rel linux_brk_paginas]
    shl rcx,12
    add rbx,rcx
    jc .atual
    cmp rdi,rbx
    ja .atual
    mov r14,rdi
    lea r12,[rax+4095]
    sub r12,[rel linux_brk_base]
    shr r12,12 ; quantidade atual
    lea r13,[rdi+4095]
    sub r13,[rel linux_brk_base]
    shr r13,12 ; quantidade desejada
    cmp r12,r13
    ja .diminuir
    je .guardar
    mov r15,r12
.alocar:
    call quadros_alocar
    test rax,rax
    jz .rollback
    lea rbx,[rel brk_frames]
    mov [rbx+r15*8],rax
    inc r15
    cmp r15,r13
    jb .alocar
    mov rsi,r12
.mapear:
    lea rbx,[rel brk_frames]
    mov rax,[rbx+rsi*8]
    or rax,7
    bts rax,63
    call .pte
    inc rsi
    cmp rsi,r13
    jb .mapear
    jmp .guardar
.rollback:
    cmp r15,r12
    je .falha
    dec r15
    lea rbx,[rel brk_frames]
    mov rdx,[rbx+r15*8]
    mov qword [rbx+r15*8],0
    call quadros_liberar
    cmp rax,1
    jne falha64
    jmp .rollback
.falha:
    mov rax,[rel brk_atual]
    ret
.diminuir:
    dec r12
    mov rsi,r12
    xor eax,eax
    call .pte
    lea rbx,[rel brk_frames]
    mov rdx,[rbx+r12*8]
    mov qword [rbx+r12*8],0
    call quadros_liberar
    cmp rax,1
    jne falha64
    cmp r12,r13
    ja .diminuir
.guardar:
    mov [rel brk_atual],r14
    mov rax,r14
.atual:
    ret
.pte:
    mov rdx,[rel linux_brk_base]
    jmp linux_pte_gravar

runtime_linux_final:
    mov rax,[rel linux_brk_base]
    cmp qword [rel brk_atual],rax
    jne falha64
    mov rdx,rax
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
    lea r8,[rel brk_frames]
    cmp qword [r8+rcx*8],0
    jne falha64
    inc ecx
    cmp rcx,[rel linux_brk_paginas]
    jb .verificar
    ; Verifica também a capacidade máxima, sem quadros de perfis anteriores.
    lea r8,[rel brk_frames]
    xor ecx,ecx
.verificar_todos:
    cmp qword [r8+rcx*8],0
    jne falha64
    inc ecx
    cmp ecx,BRK_MAX_PAGINAS
    jb .verificar_todos
    mov ecx,0xc0000100
    rdmsr
    or eax,edx
    jnz falha64
    lea rbx,[rel sinais_mascaras]
    xor ecx,ecx
.verificar_sinais:
    cmp qword [rbx+rcx*8],0
    jne falha64
    inc ecx
    cmp ecx,THREAD_MAX
    jb .verificar_sinais
    lea rdi,[rel sinais_acoes]
    mov ecx,(sinais_entrega_fim-sinais_acoes)/8
    xor eax,eax
    cld
    repe scasq
    jne falha64
    lea rsi,[rel msg_runtime]
    call texto64
    ret

section .rodata
msg_runtime db "FURYA64: BRK LIBERADO E ARCH_PRCTL TLS FS REAL OK",10,0
section .data align=8
brk_atual dq U_BRK
section .bss align=8
brk_frames: resq BRK_MAX_PAGINAS
