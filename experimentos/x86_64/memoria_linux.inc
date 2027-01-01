; Subconjunto mmap/mprotect/munmap, 16 páginas privadas de 4 KiB.
; Pool fixo de laboratório; não implementa memória física geral nem MAP_FIXED.
%define U_MMAP 0x403000
%define MMAP_PAGINAS 16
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
    cmp rsi,MMAP_BYTES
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
    mov ecx,r9d
    mov ebx,1
    shl ebx,cl
    dec ebx
    xor edi,edi
.buscar:
    lea eax,[edi+r9d]
    cmp eax,MMAP_PAGINAS
    ja mem_enomem
    mov ecx,edi
    mov r8d,ebx
    shl r8d,cl
    test [rel mmap_ocupadas],r8d
    jz .reservar
    inc edi
    jmp .buscar
.reservar:
    or [rel mmap_ocupadas],r8d
    mov esi,edi
    mov r8,rsi
    shl r8,12
    add r8,U_MMAP
.pagina:
    mov rax,rsi
    shl rax,12
    lea rdi,[rel mmap_pool]
    add rdi,rax
    xor eax,eax
    mov ecx,512
    rep stosq
    lea rax,[rdi-4096]
    call mem_pte
    inc rsi
    dec r9
    jnz .pagina
    mov rax,r8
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
    lea rbx,[rel pt_b+24]
    mov [rbx+rsi*8],rax
    mov rax,rsi
    shl rax,12
    add rax,U_MMAP
    invlpg [rax]
    ret

; Valida intervalo em regiões do pool; RSI índice, R9 quantidade, R8 máscara.
; CF=1 erro, sem efeitos colaterais.
mem_intervalo:
    cmp rdi,U_MMAP
    jb .erro
    cmp rdi,U_MMAP+MMAP_BYTES
    jae .erro
    test edi,4095
    jnz .erro
    test rsi,rsi
    jz .erro
    cmp rsi,MMAP_BYTES
    ja .erro
    lea r9,[rsi+4095]
    shr r9,12
    mov rsi,rdi
    sub rsi,U_MMAP
    shr rsi,12
    lea eax,[esi+r9d]
    cmp eax,MMAP_PAGINAS
    ja .erro
    mov ecx,r9d
    mov r8d,1
    shl r8d,cl
    dec r8d
    mov ecx,esi
    shl r8d,cl
    mov eax,[rel mmap_ocupadas]
    and eax,r8d
    cmp eax,r8d
    jne .erro
    clc
    ret
.erro:
    stc
    ret

linux_mprotect:
    call mem_intervalo
    jc mem_einval
    call mem_protecao
    cmp rax,-1
    je mem_einval
    mov r10,rax
.aplicar:
    mov rax,rsi
    shl rax,12
    lea rbx,[rel mmap_pool]
    add rax,rbx
    call mem_pte
    inc rsi
    dec r9
    jnz .aplicar
    xor eax,eax
    ret

linux_munmap:
    call mem_intervalo
    jc mem_einval
    not r8d
    and [rel mmap_ocupadas],r8d
    xor r10d,r10d
.limpar:
    xor eax,eax
    call mem_pte
    inc rsi
    dec r9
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
    lea rax,[rel pt_b+24]
    xor ecx,ecx
.verificar:
    cmp qword [rax+rcx*8],0
    jne falha64
    inc ecx
    cmp ecx,MMAP_PAGINAS
    jb .verificar
    lea rsi,[rel msg_mmap]
    call texto64
    ret

section .rodata
msg_mmap db "FURYA64: MMAP MPROTECT MUNMAP SEM PAGINAS VAZADAS OK",10,0
section .data align=4
mmap_ocupadas dd 0
section .bss align=4096
align 4096
mmap_pool: resb MMAP_BYTES
