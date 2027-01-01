; Primeiros serviços de runtime Linux: cópia validada, TLS FS base e brk.
%define U_BRK 0x420000
%define BRK_PAGINAS 8
%define BRK_BYTES (BRK_PAGINAS*4096)
section .text
bits 64

; RDI endereço, RSI tamanho, EDX bits PTE exigidos (5 leitura, 7 escrita).
; CF=1 se qualquer página não existir/não estiver acessível. Não desreferencia
; ponteiros antes de verificar todas as páginas. Preserva RDI, RSI, EDX.
linux_validar_buffer:
    test rsi,rsi
    jz .ok
    cmp rdi,U_CODIGO
    jb .erro
    mov rax,rdi
    add rax,rsi
    jc .erro
    cmp rax,U_BRK+BRK_BYTES
    ja .erro
    dec rax
    sub rax,U_CODIGO
    shr rax,12
    mov rcx,rdi
    sub rcx,U_CODIGO
    shr rcx,12
    lea rbx,[rel pt_b]
.pagina:
    mov r8d,[rbx+rcx*8]
    and r8d,edx
    cmp r8d,edx
    jne .erro
    cmp rcx,rax
    je .ok
    inc rcx
    jmp .pagina
.ok:
    clc
    ret
.erro:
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
    mov r8,[rel brk_atual]
    test rdi,rdi
    jz .atual
    cmp rdi,U_BRK
    jb .atual
    cmp rdi,U_BRK+BRK_BYTES
    ja .atual
    mov r9,rdi
    lea rsi,[r8+4095]
    sub rsi,U_BRK
    shr rsi,12 ; quantidade atual
    lea r10,[rdi+4095]
    sub r10,U_BRK
    shr r10,12 ; quantidade desejada
    cmp rsi,r10
    ja .diminuir
    je .guardar
.aumentar:
    mov rax,rsi
    shl rax,12
    lea rdi,[rel brk_pool]
    add rdi,rax
    xor eax,eax
    mov ecx,512
    rep stosq
    lea rax,[rdi-4096]
    or rax,7
    bts rax,63
    call .pte
    inc rsi
    cmp rsi,r10
    jb .aumentar
    jmp .guardar
.diminuir:
    dec rsi
    xor eax,eax
    call .pte
    cmp rsi,r10
    ja .diminuir
.guardar:
    mov [rel brk_atual],r9
    mov rax,r9
    ret
.atual:
    mov rax,r8
    ret
.pte:
    lea rbx,[rel pt_b+256] ; índice 32 (0x420000)
    mov [rbx+rsi*8],rax
    mov rax,rsi
    shl rax,12
    add rax,U_BRK
    invlpg [rax]
    ret

runtime_linux_final:
    cmp qword [rel brk_atual],U_BRK
    jne falha64
    lea rax,[rel pt_b+256]
    xor ecx,ecx
.verificar:
    cmp qword [rax+rcx*8],0
    jne falha64
    inc ecx
    cmp ecx,BRK_PAGINAS
    jb .verificar
    mov ecx,0xc0000100
    rdmsr
    or eax,edx
    jnz falha64
    lea rsi,[rel msg_runtime]
    call texto64
    ret

section .rodata
msg_runtime db "FURYA64: BRK LIBERADO E ARCH_PRCTL TLS FS REAL OK",10,0
section .data align=8
brk_atual dq U_BRK
section .bss align=4096
align 4096
brk_pool: resb BRK_BYTES
