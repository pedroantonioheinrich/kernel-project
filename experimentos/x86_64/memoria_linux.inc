; Subconjunto mmap/mprotect/munmap, 16 páginas privadas de 4 KiB.
; Usa quadros do mapa físico validado; não implementa MAP_FIXED.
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
    ; Reserva física transacional: só publica bitmap/PTEs depois de alocar tudo.
    mov r12d,edi        ; início virtual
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
    mov ecx,r13d
    mov eax,1
    shl eax,cl
    dec eax
    mov ecx,r12d
    shl eax,cl
    or [rel mmap_ocupadas],eax
    mov rsi,r12
    mov r9,r13
    mov r10,r14
.mapear:
    lea rbx,[rel mmap_frames]
    mov rax,[rbx+rsi*8]
    call mem_pte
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

; Valida intervalo em regiões do pool; RSI índice, R9 quantidade, R8 máscara.
; CF=1 erro, sem efeitos colaterais.
mem_intervalo:
    cmp rdi,[rel linux_mmap_base]
    jb .erro
    mov rax,[rel linux_mmap_base]
    add rax,MMAP_BYTES
    cmp rdi,rax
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
    sub rsi,[rel linux_mmap_base]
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
    mov rax,rdi
    sub rax,U_CODIGO
    shr rax,12
    mov rcx,rsi
    shr rcx,12
    mov rbx,[rel linux_pt_ativo]
    ; Validação integral antes de alterar qualquer PTE.
    mov r8,rax
    mov r9,rcx
.validar_relro:
    mov rdx,[rbx+r8*8]
    test rdx,rdx
    jns mem_einval
    and edx,7
    cmp edx,7
    jne mem_einval
    inc r8
    dec r9
    jnz .validar_relro
.relro:
    and qword [rbx+rax*8],-3
    invlpg [rdi]
    add rdi,4096
    inc rax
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
    not r8d
    and [rel mmap_ocupadas],r8d
    mov r12,rsi
    mov r13,r9
.limpar:
    mov rsi,r12
    xor r10d,r10d
    xor eax,eax
    call mem_pte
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
    mov rax,[rel linux_mmap_base]
    sub rax,U_CODIGO
    shr rax,9
    add rax,[rel linux_pt_ativo]
    xor ecx,ecx
.verificar:
    cmp qword [rax+rcx*8],0
    jne falha64
    lea rdx,[rel mmap_frames]
    cmp qword [rdx+rcx*8],0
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
section .bss align=8
mmap_frames: resq MMAP_PAGINAS
