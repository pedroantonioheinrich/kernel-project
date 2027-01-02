; Contexto ativo da VM Linux sequencial: a tabela e as reservas nao sao
; constantes da ABI. Os dois perfis usam a mesma rotina de paginação.
section .text
bits 64

linux_configurar_padrao:
    lea rdi,[rel pd_b]
    mov esi,U_MMAP
    mov edx,U_BRK
    mov ecx,U_PILHA
    mov r8d,U_PILHA+4096
    mov r9d,U_BRK+BRK_BYTES
    mov qword [rel linux_mmap_solicitado],MMAP_PAGINAS
    mov qword [rel linux_brk_solicitado],BRK_PAGINAS
    jmp linux_configurar_vm

; RDI PD física identitária, RSI mmap, RDX brk, RCX/R8 pilha, R9 fim.
; Configuracao so após liberar as reservas anteriores. Valida páginas
; antes de publicar estado. Janela de baixo endereço, até 12 MiB de usuário.
linux_configurar_vm:
    cmp qword [rel linux_child_tid],0
    jne falha64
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
    cmp r9,0x1000000
    ja falha64
    cmp rsi,U_CODIGO
    jb falha64
    cmp rsi,r9
    jae falha64
    cmp rdx,U_CODIGO
    jb falha64
    cmp rdx,r9
    jae falha64
    cmp rcx,U_CODIGO
    jb falha64
    cmp rcx,r8
    jae falha64
    cmp r8,r9
    ja falha64
    mov rax,[rel linux_mmap_solicitado]
    test rax,rax
    jz falha64
    cmp rax,MMAP_MAX_PAGINAS
    ja falha64
    shl rax,12
    add rax,rsi
    jc falha64
    cmp rax,r9
    ja falha64
    mov r10,[rel linux_brk_solicitado]
    test r10,r10
    jz falha64
    cmp r10,BRK_MAX_PAGINAS
    ja falha64
    shl r10,12
    add r10,rdx
    jc falha64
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
    mov r11,rdi
    mov r12,rsi
    mov r10,[rel linux_mmap_solicitado]
.mmap:
    mov rax,r12
    call linux_pte_buscar
    test rax,rax
    jz falha64
    cmp qword [rax],0
    jne falha64
    add r12,4096
    dec r10
    jnz .mmap
    mov r12,rdx
    mov r10,[rel linux_brk_solicitado]
.brk:
    mov rax,r12
    call linux_pte_buscar
    test rax,rax
    jz falha64
    cmp qword [rax],0
    jne falha64
    add r12,4096
    dec r10
    jnz .brk
    mov r12,rcx
    mov r10,r8
    sub r10,rcx
    shr r10,12
.pilha:
    mov rax,r12
    call linux_pte_buscar
    test rax,rax
    jz falha64
    mov ebx,[rax]
    and ebx,7
    cmp ebx,7
    jne falha64
    bt qword [rax],63
    jnc falha64
    add r12,4096
    dec r10
    jnz .pilha
    mov [rel linux_pd_ativo],rdi
    mov rax,[rel linux_mmap_solicitado]
    mov [rel linux_mmap_paginas],rax
    mov [rel linux_mmap_base],rsi
    mov rax,[rel linux_brk_solicitado]
    mov [rel linux_brk_paginas],rax
    mov [rel linux_brk_base],rdx
    mov [rel brk_atual],rdx
    mov [rel linux_stack_inf],rcx
    mov [rel linux_stack_sup],r8
    mov [rel linux_user_fim],r9
    mov dword [rel std_ativos],7 ; descritores console por novo processo
    mov dword [rel linux_cwd64],16 ; VFS_ROOT
    call sinais_reset
    jmp temporarios_reset

; RAX endereço virtual, R11 PD física, RAX retorna endereço identitário
; da PTE (zero se fora da janela, PDE não usuário ou página enorme).
; Não toca outros GPRs além de RBX. A PT deve ser RAM identitária baixa.
linux_pte_buscar:
    cmp rax,U_CODIGO
    jb .erro
    cmp rax,0x1000000
    jae .erro
    push rax
    mov rbx,rax
    shr rbx,21
    mov rbx,[r11+rbx*8]
    mov eax,ebx
    and eax,0x87 ; P, RW, U e PS: PT de usuário editável pelo kernel
    cmp eax,7
    jne .erro_pop
    mov rax,rbx
    shr rax,32
    jnz .erro_pop
    and ebx,0xfffff000
    test rbx,rbx
    jz .erro_pop
    cmp rbx,0x40000000
    jae .erro_pop
    pop rax
    shr rax,12
    and eax,511
    lea rax,[rbx+rax*8]
    ret
.erro_pop:
    pop rax
.erro:
    xor eax,eax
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
    push rax
    mov rax,rdx
    mov r11,[rel linux_pd_ativo]
    call linux_pte_buscar
    test rax,rax
    jz falha64
    pop rbx
    mov [rax],rbx
    invlpg [rdx]
    ret

; RDI topo físico da última página da pilha, RSI topo virtual, RDX entry,
; RCX PHDR virtual, R8 PHNUM, R9 PHENT. Retorna RAX = RSP virtual.
; Escreve argc/argv/envp e auxv na última página RW/NX já validada.
; 512 bytes: tabela até +304, strings e aleatoriedade nos últimos 80.
linux_pilha_inicial:
    mov r11,rdi
    test r11,4095
    jnz falha64
    test rsi,4095
    jnz falha64
    sub rdi,512
    mov qword [rdi],1
    lea rax,[rsi-32]
    mov [rdi+8],rax
    cmp qword [rel linux_arg_extra],0
    je .argumento_pronto
    mov qword [rdi],2
    lea rax,[rsi-48]
%ifdef ARQUIVO_CAT64
    cmp qword [rel linux_arg_extra],24
    jne .arg_curto_ptr
    lea rax,[rsi-160]
.arg_curto_ptr:
%endif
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
    mov qword [rdi+128],11 ; AT_UID
    mov qword [rdi+136],AUX_UID
    mov qword [rdi+144],12 ; AT_EUID
    mov qword [rdi+152],AUX_UID
    mov qword [rdi+160],13 ; AT_GID
    mov qword [rdi+168],AUX_GID
    mov qword [rdi+176],14 ; AT_EGID
    mov qword [rdi+184],AUX_GID
    mov qword [rdi+192],23 ; AT_SECURE: nenhum setid ou elevação
    mov qword [rdi+200],0
    mov qword [rdi+208],16 ; AT_HWCAP: subset conservador CPUID.1.EDX
    mov eax,1
    cpuid
    and edx,0x07008111 ; FPU TSC/CX8/CMOV FXSR/SSE/SSE2; sem AVX
    mov [rdi+216],rdx
    mov qword [rdi+224],26 ; AT_HWCAP2: sem FSGSBASE/MWAIT habilitados
    mov qword [rdi+232],0
    mov qword [rdi+240],17 ; AT_CLKTCK
    mov qword [rdi+248],100
    mov qword [rdi+256],31 ; AT_EXECFN (nome do fixture)
    lea rax,[rsi-32]
    mov [rdi+264],rax
    mov qword [rdi+272],15 ; AT_PLATFORM
    lea rax,[rsi-80]
    mov [rdi+280],rax
    mov dword [r11-80],0x5f363878 ; x86_
    mov dword [r11-76],0x00003436 ; 64\0
    ; Sem RDRAND funcional, omite AT_RANDOM (não fabrica entropia).
    mov byte [rel rng_auxv_pronto],0
    mov qword [r11-64],0
    mov qword [r11-56],0
    add rdi,288
    cmp byte [rel rng_disponivel],1
    jne .terminador
    mov ecx,10
.random1:
    rdrand rax
    jc .random2_ini
    loop .random1
    jmp .terminador
.random2_ini:
    mov rdx,rax
    mov ecx,10
.random2:
    rdrand rax
    jc .random_ok
    loop .random2
    jmp .terminador
.random_ok:
    mov [r11-64],rdx
    mov [r11-56],rax
    mov qword [rdi],25 ; AT_RANDOM
    lea rax,[rsi-64]
    mov [rdi+8],rax
    add rdi,16
    mov byte [rel rng_auxv_pronto],1
.terminador:
    mov qword [rdi],0
    mov qword [rdi+8],0
    lea rax,[rsi-512]
    cmp qword [rel linux_arg_extra],0
    je .nome
%ifdef ARQUIVO_CAT64
    cmp qword [rel linux_arg_extra],24
    jne .nao_cat_argumento
    lea rdi,[r11-160]
    lea rsi,[rel linux_cat_ramfs]
    mov ecx,linux_cat_ramfs_fim-linux_cat_ramfs
    cmp byte [rel brfs_montado],1
    jne .cat_copiar
    lea rsi,[rel linux_cat_brfs]
    mov ecx,linux_cat_brfs_fim-linux_cat_brfs
.cat_copiar:
    cld
    rep movsb
    jmp .nome
.nao_cat_argumento:
%endif
%ifdef ARQUIVO_GLIBC64
    cmp qword [rel linux_arg_extra],16
    jne .nao_glibc
    mov dword [r11-48],0x65762d2d ; --ve
    mov dword [r11-44],0x6f697372 ; rsio
    mov word [r11-40],0x006e ; n
    jmp .nome
.nao_glibc:
%endif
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
%ifdef MODULO_LIBC64
    cmp qword [rel amplo_passo],18
    jne .nao_app_nome
    lea rsi,[rel linux_argv_app]
    mov ecx,linux_argv_app_fim-linux_argv_app
%ifdef ARQUIVO_CAT64
    cmp byte [rel amplo_cat],1
    jne .cat_nome
    lea rsi,[rel linux_argv_cat]
    mov ecx,linux_argv_cat_fim-linux_argv_cat
.cat_nome:
%endif
    jmp .copiar_nome
.nao_app_nome:
%endif
%ifdef ARQUIVO_GLIBC64
    cmp qword [rel linux_arg_extra],16
    jne .copiar_nome
    lea rsi,[rel linux_argv_glibc]
    mov ecx,linux_argv_glibc_fim-linux_argv_glibc
.copiar_nome:
%endif
    cld
    rep movsb
    ret

; Recolhe recursos de um contexto já suspenso, mas ainda selecionado como
; VM Linux ativa. Não depende de o aplicativo cooperar com munmap/close.
linux_recolher_recursos:
    mov qword [rel linux_child_tid],0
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
    cmp r15,[rel linux_mmap_paginas]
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
    call sinais_reset
    jmp temporarios_reset
section .data align=8
linux_arg_extra dq 0
linux_at_base dq 0
linux_relro_inicio dq 0
linux_relro_fim dq 0
linux_relro_feito dq 0
linux_relro2_inicio dq 0
linux_relro2_fim dq 0
linux_relro2_feito dq 0
linux_mmap_solicitado dq MMAP_PAGINAS
linux_mmap_paginas dq MMAP_PAGINAS

linux_brk_solicitado dq BRK_PAGINAS
linux_brk_paginas dq BRK_PAGINAS
