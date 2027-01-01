; Contexto ativo da VM Linux sequencial: a tabela e as reservas nao sao
; constantes da ABI. Os dois perfis usam a mesma rotina de paginação.
section .text
bits 64

linux_configurar_padrao:
    lea rdi,[rel pt_b]
    mov esi,U_MMAP
    mov edx,U_BRK
    mov ecx,U_PILHA
    mov r8d,U_PILHA+4096
    mov r9d,U_BRK+BRK_BYTES
    jmp linux_configurar_vm

; RDI PT fisica identitária, RSI mmap, RDX brk, RCX/R8 pilha, R9 fim.
; Configuracao so após liberar as reservas anteriores. Valida páginas
; antes de publicar estado. A janela ainda é uma única PDE de 2 MiB.
linux_configurar_vm:
    test rdi,rdi
    jz falha64
    mov rax,rdi
    or rax,rsi
    or rax,rdx
    or rax,rcx
    or rax,r8
    or rax,r9
    test eax,4095
    jnz falha64
    cmp rdi,0x40000000
    jae falha64
    cmp r9,U_CODIGO
    jbe falha64
    cmp r9,U_CODIGO+0x200000
    ja falha64
    cmp rsi,U_CODIGO
    jb falha64
    cmp rdx,U_CODIGO
    jb falha64
    cmp rcx,U_CODIGO
    jb falha64
    cmp rcx,r8
    jae falha64
    cmp r8,r9
    ja falha64
    lea rax,[rsi+MMAP_BYTES]
    cmp rax,r9
    ja falha64
    lea r10,[rdx+BRK_BYTES]
    cmp r10,r9
    ja falha64
    cmp rax,rdx
    jbe .reservas_separadas
    cmp r10,rsi
    ja falha64
.reservas_separadas:
    cmp dword [rel mmap_ocupadas],0
    jne falha64
    mov rax,[rel brk_atual]
    cmp rax,[rel linux_brk_base]
    jne falha64
    ; Toda reserva deve estar vazia, inclusive brk. Pilha já mapeada
    ; torna impossível sobreposição com ela ou com a imagem ELF.
    mov rax,rsi
    sub rax,U_CODIGO
    shr rax,12
    mov r10d,MMAP_PAGINAS
.mmap:
    cmp qword [rdi+rax*8],0
    jne falha64
    inc rax
    dec r10d
    jnz .mmap
    mov rax,rdx
    sub rax,U_CODIGO
    shr rax,12
    mov r10d,BRK_PAGINAS
.brk:
    cmp qword [rdi+rax*8],0
    jne falha64
    inc rax
    dec r10d
    jnz .brk
    mov rax,rcx
    sub rax,U_CODIGO
    shr rax,12
    mov r10,r8
    sub r10,rcx
    shr r10,12
.pilha:
    mov r11,[rdi+rax*8]
    and r11d,7
    cmp r11d,7
    jne falha64
    bt qword [rdi+rax*8],63
    jnc falha64
    inc rax
    dec r10
    jnz .pilha
    mov [rel linux_pt_ativo],rdi
    mov [rel linux_mmap_base],rsi
    mov [rel linux_brk_base],rdx
    mov [rel brk_atual],rdx
    mov [rel linux_stack_inf],rcx
    mov [rel linux_stack_sup],r8
    mov [rel linux_user_fim],r9
    ret

; RAX PTE, RSI índice local, RDX base virtual. Invalida VA correta.
linux_pte_gravar:
    mov rbx,rsi
    shl rbx,12
    add rdx,rbx
    cmp rdx,U_CODIGO
    jb falha64
    cmp rdx,[rel linux_user_fim]
    jae falha64
    mov rbx,rdx
    sub rbx,U_CODIGO
    shr rbx,12
    mov r8,[rel linux_pt_ativo]
    mov [r8+rbx*8],rax
    invlpg [rdx]
    ret

; RDI topo físico da última página da pilha, RSI topo virtual, RDX entry,
; RCX PHDR virtual, R8 PHNUM, R9 PHENT. Retorna RAX = RSP virtual.
; Escreve argc=1, argv[0], envp vazio e auxv na página RW/NX já validada.
linux_pilha_inicial:
    mov r11,rdi
    sub rdi,256
    mov qword [rdi],1
    lea rax,[rsi-32]
    mov [rdi+8],rax
    cmp qword [rel linux_arg_extra],0
    je .argumento_pronto
    mov qword [rdi],2
    lea rax,[rsi-48]
    mov [rdi+16],rax
    add rdi,8
.argumento_pronto:
    mov qword [rdi+16],0
    mov qword [rdi+24],0
    mov qword [rdi+32],3
    mov [rdi+40],rcx
    mov qword [rdi+48],4
    mov [rdi+56],r9
    mov qword [rdi+64],5
    mov [rdi+72],r8
    mov qword [rdi+80],6
    mov qword [rdi+88],4096
    mov qword [rdi+96],9
    mov [rdi+104],rdx
    mov qword [rdi+112],7 ; AT_BASE do interpretador ou zero
    mov rcx,[rel linux_at_base]
    mov [rdi+120],rcx
    mov qword [rdi+128],0
    mov qword [rdi+136],0
    lea rax,[rsi-256]
    cmp qword [rel linux_arg_extra],0
    je .nome
    cmp qword [rel linux_arg_extra],1
    jne .arg_pf
    mov dword [r11-48],0x6b61656c ; "leak"
    mov byte [r11-44],0
    jmp .nome
.arg_pf:
    cmp qword [rel linux_arg_extra],2
    jne .arg_gp
    mov word [r11-48],0x6670 ; "pf"
    jmp .arg_curto
.arg_gp:
    cmp qword [rel linux_arg_extra],3
    jne .arg_ud
    mov word [r11-48],0x7067 ; "gp"
    jmp .arg_curto
.arg_ud:
    mov word [r11-48],0x6475 ; "ud"
.arg_curto:
    mov byte [r11-46],0
.nome:
    lea rdi,[r11-32]
    lea rsi,[rel linux_argv0]
    mov ecx,linux_argv0_fim-linux_argv0
    cld
    rep movsb
    ret

; Recolhe recursos de um contexto já suspenso, mas ainda selecionado como
; VM Linux ativa. Não depende de o aplicativo cooperar com munmap/close.
linux_recolher_recursos:
    xor r15d,r15d
.mmap:
    lea rbx,[rel mmap_frames]
    cmp qword [rbx+r15*8],0
    je .mmap_proximo
    mov rdi,r15
    shl rdi,12
    add rdi,[rel linux_mmap_base]
    mov esi,4096
    push r15
    call linux_munmap
    pop r15
    test rax,rax
    jnz falha64
.mmap_proximo:
    inc r15
    cmp r15,MMAP_PAGINAS
    jb .mmap
    mov rdi,[rel linux_brk_base]
    call linux_brk
    cmp rax,[rel linux_brk_base]
    jne falha64
    xor r15d,r15d
.fd:
    bt dword [rel fd_ativos],r15d
    jnc .fd_proximo
    lea rdi,[r15+3]
    call linux_close
    test rax,rax
    jnz falha64
.fd_proximo:
    inc r15
    cmp r15,8
    jb .fd
    mov ecx,0xc0000100
    xor eax,eax
    xor edx,edx
    wrmsr
    ret
section .data align=8
linux_arg_extra dq 0
linux_at_base dq 0
linux_relro_inicio dq 0
linux_relro_fim dq 0
linux_relro_feito dq 0
