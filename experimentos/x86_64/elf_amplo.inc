; Plano validado, páginas físicas independentes e carregamento ELF64 multipágina.
%define AMPLA_NP 2560
%define AMPLA_TOTAL_PAGINAS 3072
%define AMPLA_MAX_PTS 6
%define AMPLA_PERMS 776
%define AMPLA_SEG 136
%define AMPLA_NSEG 120
%define AMPLA_NPAG 128
%define AMPLA_STACK_INF 0x5fe000
%define AMPLA_STACK_SUP 0x600000
%define AMPLA_MMAP 0x5e0000
%define GRANDE_STACK_INF 0xffe000
%define GRANDE_STACK_SUP 0x1000000
%define GRANDE_MMAP 0xb00000
%define PE_SHIM64 0x4a0000

section .text
bits 64
amplo_testar:
%ifdef EXEC_BRFS64
    cmp byte [rel externo_tipo],0
    jne .externo_planear
%endif
    cmp qword [rel amplo_passo],19
    je .pe
    cmp qword [rel amplo_passo],21
    je .pe
    cmp qword [rel amplo_passo],22
    je .pe
    cmp qword [rel amplo_passo],23
    je .pe
    cmp qword [rel amplo_passo],26
    jne .elf
.pe:
    ; Rejeicao transacional sem tocar as tabelas do processo.
    mov qword [abs AMPLA_PLANO64],0x12345678
    mov qword [abs AMPLA_RELOC64],0x12345678
    lea rdi,[rel amplo_pe]
    cmp qword [rel amplo_passo],21
    jne .pe_curta_pf
    lea rdi,[rel amplo_pe_import]
    jmp .pe_fonte_curta
.pe_curta_pf:
    cmp qword [rel amplo_passo],22
    jne .pe_fonte_curta
    lea rdi,[rel amplo_pe_iat_pf]
.pe_fonte_curta:
    cmp qword [rel amplo_passo],23
    jne .pe_curta_pronta
    lea rdi,[rel amplo_pe_console]
.pe_curta_pronta:
    cmp qword [rel amplo_passo],26
    jne .pe_curta_final
    lea rdi,[rel amplo_pe_arquivos]
.pe_curta_final:
    mov esi,63
    mov edx,0x440000
    lea rcx,[abs AMPLA_PLANO64]
    lea r8,[abs AMPLA_RELOC64]
    push rbp
    mov rbp,rsp
    and rsp,-16
    call amplo_pe_planejar
    mov rsp,rbp
    pop rbp
    test eax,eax
    jns falha64
    cmp qword [abs AMPLA_PLANO64],0x12345678
    jne falha64
    cmp qword [abs AMPLA_RELOC64],0x12345678
    jne falha64
    lea rdi,[rel amplo_pe]
    mov esi,amplo_pe_fim-amplo_pe
    cmp qword [rel amplo_passo],21
    jne .pe_fonte_pf
    lea rdi,[rel amplo_pe_import]
    mov esi,amplo_pe_import_fim-amplo_pe_import
    jmp .pe_fonte
.pe_fonte_pf:
    cmp qword [rel amplo_passo],22
    jne .pe_fonte
    lea rdi,[rel amplo_pe_iat_pf]
    mov esi,amplo_pe_iat_pf_fim-amplo_pe_iat_pf
.pe_fonte:
    cmp qword [rel amplo_passo],23
    jne .pe_fonte_pronta
    lea rdi,[rel amplo_pe_console]
    mov esi,amplo_pe_console_fim-amplo_pe_console
.pe_fonte_pronta:
    cmp qword [rel amplo_passo],26
    jne .pe_fonte_final
    lea rdi,[rel amplo_pe_arquivos]
    mov esi,amplo_pe_arquivos_fim-amplo_pe_arquivos
.pe_fonte_final:
    mov edx,0x440000
    mov [rel amplo_origem],rdi
    mov [rel amplo_tamanho],rsi
    mov [rel amplo_bias],rdx
    lea rcx,[abs AMPLA_PLANO64]
    lea r8,[abs AMPLA_RELOC64]
    push rbp
    mov rbp,rsp
    and rsp,-16
    call amplo_pe_planejar
    mov rsp,rbp
    pop rbp
    test eax,eax
    jnz falha64
    cmp qword [rel amplo_passo],19
    je .pe_sem_import
    mov eax,3
    cmp qword [rel amplo_passo],23
    jne .pe_contagem
    mov eax,5
.pe_contagem:
    cmp qword [rel amplo_passo],26
    jne .pe_contagem_final
    mov eax,30
.pe_contagem_final:
    cmp [abs AMPLA_RELOC64],rax
    jne falha64
    cmp byte [abs AMPLA_PLANO64+AMPLA_PERMS+(PE_SHIM64-U_CODIGO)/4096],5
    jne falha64
    jmp .raiz
.pe_sem_import:
    cmp qword [abs AMPLA_RELOC64],1
    jne falha64
    jmp .raiz
.elf:
    cmp qword [rel amplo_passo],25
    jne .elf_sem_clone3
    lea rdi,[rel amplo_clone3]
    mov rsi,amplo_clone3_fim-amplo_clone3
    xor edx,edx
    jmp .origem
.elf_sem_clone3:
    cmp qword [rel amplo_passo],24
    jne .elf_sem_thread
    lea rdi,[rel amplo_thread]
    mov rsi,amplo_thread_fim-amplo_thread
    xor edx,edx
    jmp .origem
.elf_sem_thread:
%ifdef BRFS_LOCAL64
    cmp qword [rel amplo_passo],20
    jne .elf_normal
    lea rdi,[rel amplo_brfs_pf]
    mov esi,amplo_brfs_pf_fim-amplo_brfs_pf
    xor edx,edx
    jmp .origem
.elf_normal:
%endif
    lea rdi,[rel amplo_elf]
    mov rsi,amplo_elf_fim-amplo_elf
    xor edx,edx
    cmp qword [rel amplo_passo],5
    jb .origem
    lea rdi,[rel amplo_pie]
    mov rsi,amplo_pie_fim-amplo_pie
    mov edx,0x440000
    cmp qword [rel amplo_passo],5
    je .origem
    lea rdi,[rel amplo_pie_exe]
    mov rsi,amplo_pie_exe_fim-amplo_pie_exe
    mov edx,0x480000
    cmp qword [rel amplo_passo],6
    je .origem
    lea rdi,[rel amplo_pie_falta]
    mov rsi,amplo_pie_falta_fim-amplo_pie_falta
    mov edx,0x4c0000
    cmp qword [rel amplo_passo],7
    je .origem
    lea rdi,[rel amplo_dinamico]
    mov rsi,amplo_dinamico_fim-amplo_dinamico
    mov edx,0x440000
    cmp qword [rel amplo_passo],8
    je .origem
    lea rdi,[rel amplo_simfalta]
    mov rsi,amplo_simfalta_fim-amplo_simfalta
    cmp qword [rel amplo_passo],9
    je .origem
    lea rdi,[rel amplo_rx]
    mov rsi,amplo_rx_fim-amplo_rx
    cmp qword [rel amplo_passo],10
    je .origem
    lea rdi,[rel amplo_needed]
    mov rsi,amplo_needed_fim-amplo_needed
    cmp qword [rel amplo_passo],11
    je .origem
    xor edx,edx
    lea rdi,[rel amplo_grande]
    mov rsi,amplo_grande_fim-amplo_grande
    cmp qword [rel amplo_passo],12
    je .origem
    lea rdi,[rel amplo_guard]
    mov rsi,amplo_guard_fim-amplo_guard
    cmp qword [rel amplo_passo],13
    je .origem
    lea rdi,[rel amplo_nx]
    mov rsi,amplo_nx_fim-amplo_nx
    cmp qword [rel amplo_passo],14
    je .origem
    lea rdi,[rel amplo_ro]
    mov rsi,amplo_ro_fim-amplo_ro
%ifdef ARQUIVO_GLIBC64
    cmp qword [rel amplo_passo],15
    je .origem
%ifdef MODULO_LIBC64
    cmp qword [rel amplo_passo],18
    jne .ver_modulo_pf
    lea rdi,[rel amplo_app_glibc]
    mov rsi,amplo_app_glibc_fim-amplo_app_glibc
%ifdef ARQUIVO_PTHREAD64
    cmp byte [rel amplo_pthread],1
    jne .app_nao_pthread
%ifdef PREEMPT_LOCAL64
    cmp byte [rel thread_preemptivo],1
    jne .app_pthread_coop
    lea rdi,[rel amplo_preempt_elf]
    mov rsi,amplo_preempt_elf_fim-amplo_preempt_elf
    jmp .app_origem_pronta
.app_pthread_coop:
%endif
    lea rdi,[rel amplo_pthread_elf]
    mov rsi,amplo_pthread_elf_fim-amplo_pthread_elf
    jmp .app_origem_pronta
.app_nao_pthread:
%endif
%ifdef ARQUIVO_CAT64
    cmp byte [rel amplo_cat],1
    jne .app_fonte
    lea rdi,[rel amplo_cat_elf]
    mov rsi,amplo_cat_elf_fim-amplo_cat_elf
%ifdef EXEC_BRFS64
    ; A prova autorizada usa os bytes do volume, não a cópia da ISO.
    cmp byte [rel amplo_cat_brfs],1
    jne .app_fonte
    mov rdi,[rel externo_origem]
    mov rsi,[rel externo_tamanho]
%endif
.app_fonte:
%endif
%ifdef ARQUIVO_PTHREAD64
.app_origem_pronta:
%endif
    mov edx,0x440000
    jmp .origem
.ver_modulo_pf:
    cmp qword [rel amplo_passo],17
    jne .ver_ld
    lea rdi,[rel amplo_modulo_pf]
    mov rsi,amplo_modulo_pf_fim-amplo_modulo_pf
    xor edx,edx
    jmp .origem
.ver_ld:
%endif
    cmp qword [rel amplo_passo],16
    jne falha64
    lea rdi,[rel amplo_glibc]
    mov rsi,amplo_glibc_fim-amplo_glibc
    mov edx,0x600000
%endif
.origem:

    mov [rel amplo_origem],rdi
    mov [rel amplo_tamanho],rsi
    mov [rel amplo_bias],rdx
    push rbp
    mov rbp,rsp
    and rsp,-16
    lea rcx,[abs AMPLA_PLANO64]
    call amplo_planejar
    mov rsp,rbp
    pop rbp
    test eax,eax
    jnz falha64
%ifdef ARQUIVO_GLIBC64
    cmp qword [rel amplo_passo],16
    je .glibc
%endif
%ifdef MODULO_LIBC64
    cmp qword [rel amplo_passo],18
    jne .nao_app
    call amplo_planejar_glibc_interp
    jmp .raiz
.nao_app:
%endif
    ; Novo perfil de seis PDEs ou perfis anteriores.
    cmp qword [rel amplo_passo],12
    jae .grande
    cmp qword [rel amplo_passo],8
    jae .interpretador
    cmp qword [rel amplo_passo],5
    jae .pie
    cmp qword [abs AMPLA_PLANO64+56],0
    jne falha64
    cmp qword [abs AMPLA_PLANO64+64],0
    jne falha64
    cmp qword [abs AMPLA_PLANO64+88],0
    jne falha64
    cmp qword [abs AMPLA_PLANO64+AMPLA_NSEG],3
    jne falha64
    cmp qword [abs AMPLA_PLANO64+AMPLA_NPAG],6
    jb falha64
    jmp .raiz
.pie:
    mov rdi,[rel amplo_origem]
    mov rsi,[rel amplo_tamanho]
    lea rdx,[abs AMPLA_PLANO64]
    lea rcx,[abs AMPLA_RELOC64]
    push rbp
    mov rbp,rsp
    and rsp,-16
    call amplo_relocador
    mov rsp,rbp
    pop rbp
    test eax,eax
    jnz falha64
    cmp qword [abs AMPLA_RELOC64],2
    jne falha64
    cmp qword [abs AMPLA_RELOC64+8],0
    je falha64
    jmp .raiz
.interpretador:
    call amplo_planejar_interp
    jmp .raiz
.grande:
    cmp qword [abs AMPLA_PLANO64+56],0
    jne falha64
    cmp qword [abs AMPLA_PLANO64+64],0
    jne falha64
    cmp qword [abs AMPLA_PLANO64+88],0
    jne falha64
    cmp qword [rel amplo_passo],25
    jne .grande_thread
    cmp qword [abs AMPLA_PLANO64+AMPLA_NSEG],2
    jne falha64
    cmp qword [abs AMPLA_PLANO64+AMPLA_NPAG],2
    jb falha64
    jmp .raiz
.grande_thread:
    cmp qword [rel amplo_passo],24
    jne .grande_normal
    cmp qword [abs AMPLA_PLANO64+AMPLA_NSEG],2
    jne falha64
    cmp qword [abs AMPLA_PLANO64+AMPLA_NPAG],4
    jb falha64
    jmp .raiz
.grande_normal:
    cmp qword [abs AMPLA_PLANO64+AMPLA_NSEG],4
    jne falha64
    cmp qword [abs AMPLA_PLANO64+AMPLA_NPAG],512
    jbe falha64
%ifdef ARQUIVO_GLIBC64
    jmp .raiz
.glibc:
    cmp qword [abs AMPLA_PLANO64+56],0 ; ld.so não tem outro PT_INTERP
    jne falha64
    cmp qword [abs AMPLA_PLANO64+64],0 ; PT_DYNAMIC
    je falha64
    cmp qword [abs AMPLA_PLANO64+AMPLA_NPAG],0
    je falha64
    cmp qword [abs AMPLA_PLANO64+32],0xb00000
    jae falha64
%endif
%ifdef EXEC_BRFS64
    jmp .raiz
.externo_planear:
    mov rdi,[rel externo_origem]
    mov rsi,[rel externo_tamanho]
    mov [rel amplo_origem],rdi
    mov [rel amplo_tamanho],rsi
    cmp byte [rel externo_tipo],2
    je .externo_pe
    xor edx,edx
    mov [rel amplo_bias],rdx
    lea rcx,[abs AMPLA_PLANO64]
    push rbp
    mov rbp,rsp
    and rsp,-16
    call amplo_planejar
    mov rsp,rbp
    pop rbp
    test eax,eax
    jnz .externo_rejeitar
    cmp qword [abs AMPLA_PLANO64+56],0
    jne .externo_rejeitar
    cmp qword [abs AMPLA_PLANO64+64],0
    jne .externo_rejeitar
    cmp qword [abs AMPLA_PLANO64+88],0
    jne .externo_rejeitar
    cmp qword [abs AMPLA_PLANO64+32],AMPLA_MMAP-32768
    ja .externo_rejeitar
    jmp .raiz
.externo_pe:
    mov edx,0x440000
    mov [rel amplo_bias],rdx
    lea rcx,[abs AMPLA_PLANO64]
    lea r8,[abs AMPLA_RELOC64]
    push rbp
    mov rbp,rsp
    and rsp,-16
    call amplo_pe_planejar
    mov rsp,rbp
    pop rbp
    test eax,eax
    jnz .externo_rejeitar
    ; Recorte externo inicial exige shim de console validado.
    cmp byte [abs AMPLA_PLANO64+AMPLA_PERMS+(PE_SHIM64-U_CODIGO)/4096],5
    jne .externo_rejeitar
    jmp .raiz
.externo_rejeitar:
    mov byte [rel externo_tipo],0
    mov edi,3
    call quadros_chamar
    cmp rax,4096
    jne falha64
    lea rsi,[rel msg_ext_recusa]
    call texto64
    xor eax,eax
    ret
%endif
.raiz:
    mov qword [rel amplo_num_pts],1
    mov qword [rel amplo_pilha_inf],AMPLA_STACK_INF
    mov qword [rel amplo_pilha_sup],AMPLA_STACK_SUP
    mov qword [rel amplo_mmap_base],AMPLA_MMAP
    mov qword [rel amplo_mmap_cap],MMAP_PAGINAS
    cmp qword [rel amplo_passo],12
    jb .layout
    mov qword [rel amplo_num_pts],AMPLA_MAX_PTS
    mov qword [rel amplo_pilha_inf],GRANDE_STACK_INF
    mov qword [rel amplo_pilha_sup],GRANDE_STACK_SUP
    mov qword [rel amplo_mmap_base],GRANDE_MMAP
    mov qword [rel amplo_mmap_cap],MMAP_MAX_PAGINAS
%ifdef ARQUIVO_GLIBC64
    cmp qword [rel amplo_passo],16
    je .pilha_longa
%ifdef MODULO_LIBC64
    cmp qword [rel amplo_passo],18
    je .pilha_longa
%endif
    jmp .layout
.pilha_longa:
    mov qword [rel amplo_pilha_inf],0xff0000 ; 64 KiB
%endif
.layout:
    mov rax,[rel pd_b+16]
    mov [rel amplo_old_pde],rax
    call amplo_alocar_raiz
    lea rdi,[abs AMPLA_PLANO64]
    mov rsi,[rel amplo_origem]
    call amplo_mapear_imagem
    cmp qword [rel amplo_passo],21
    je .instalar_win_shim
    cmp qword [rel amplo_passo],22
    je .instalar_win_shim
    cmp qword [rel amplo_passo],23
    je .instalar_win_shim
    cmp qword [rel amplo_passo],26
    jne .sem_win_shim
.instalar_win_shim:
    ; Página RX exclusiva já alocada pelo plano. Só o kernel escreve
    ; o código do módulo próprio, por alias físico supervisor.
    mov ebx,AMPLA_FRAMES64
    mov rdi,[rbx+((PE_SHIM64-U_CODIGO)/4096)*8]
    test rdi,rdi
    jz falha64
    lea rsi,[rel amplo_win_shim]
    mov ecx,amplo_win_shim_fim-amplo_win_shim
    cld
    rep movsb
.sem_win_shim:
    mov rax,[abs AMPLA_PLANO64]
    mov [rel amplo_exec_entry],rax
    mov rax,[abs AMPLA_PLANO64+32]
    mov [rel amplo_heap_top],rax
%ifdef MODULO_LIBC64
    cmp qword [rel amplo_passo],18
    jne .nao_interp_real
    lea rdi,[abs AMPLA_INTERP64]
    lea rsi,[rel amplo_glibc]
    call amplo_mapear_imagem
    mov rax,[abs AMPLA_INTERP64]
    mov [rel amplo_exec_entry],rax
    ; Main brk segue seu próprio topo; não pré-protege ld.so antes da auto-relocação.
    jmp .pilha_preparar
.nao_interp_real:
%endif
    cmp qword [rel amplo_passo],12
    jae .pilha_preparar
    cmp qword [rel amplo_passo],8
    jb .pilha_preparar
    ; Fotografa os bytes da página RELRO do main antes de qualquer relocação.
    mov rax,[abs AMPLA_PLANO64+104]
    and rax,-4096
    sub rax,U_CODIGO
    shr rax,12
    mov ebx,AMPLA_FRAMES64
    mov rsi,[rbx+rax*8]
    test rsi,rsi
    jz amplo_falha
    mov [rel amplo_snapshot_fisico],rsi
    mov edi,AMPLA_SNAPSHOT64
    mov ecx,512
    cld
    rep movsq
    lea rdi,[abs AMPLA_INTERP64]
    lea rsi,[rel amplo_interp]
    call amplo_mapear_imagem
    mov rax,[abs AMPLA_INTERP64]
    mov [rel amplo_exec_entry],rax
    mov rax,[abs AMPLA_INTERP64+32]
    cmp rax,[rel amplo_heap_top]
    jbe .interp_relro
    mov [rel amplo_heap_top],rax
.interp_relro:
    mov r12,[abs AMPLA_INTERP64+104]
    and r12,-4096
    mov r13,[abs AMPLA_INTERP64+104]
    add r13,[abs AMPLA_INTERP64+112]
    call amplo_proteger_relro
.pilha_preparar:
    ; Pilha separada por lacuna de guarda, duas páginas RW/NX.
    mov r12,[rel amplo_pilha_inf]
    sub r12,U_CODIGO
    shr r12,12
    mov r13,[rel amplo_pilha_sup]
    sub r13,U_CODIGO
    shr r13,12
.pilha:
    call quadros_alocar
    test rax,rax
    jz amplo_falha
    mov ebx,AMPLA_FRAMES64
    mov [rbx+r12*8],rax
    or rax,7
    bts rax,63
    push rax
    mov rax,r12
    call amplo_pte_indice
    pop rax
    mov [rbx],rax
    inc r12
    cmp r12,r13
    jb .pilha

.executar:
    cmp qword [rel amplo_passo],26
    je .aplicar_pe
    cmp qword [rel amplo_passo],23
    je .aplicar_pe
    cmp qword [rel amplo_passo],22
    je .aplicar_pe
    cmp qword [rel amplo_passo],21
    je .aplicar_pe
    cmp qword [rel amplo_passo],19
    je .aplicar_pe
    cmp qword [rel amplo_passo],5
    jb .configurar
    cmp qword [rel amplo_passo],8
    jae .configurar
.aplicar_pe:
    call amplo_aplicar_reloc
.configurar:
    ; Elimina os endereços fixos do runtime: brk segue o topo da imagem,
    ; mmap usa reserva separada, pilha e auxv são do plano atual.
    mov rdi,[rel amplo_pd]
    mov rax,[rel amplo_mmap_cap]
    mov [rel linux_mmap_solicitado],rax
    mov qword [rel linux_brk_solicitado],BRK_PAGINAS
%ifdef MODULO_LIBC64
    cmp qword [rel amplo_passo],18
    jne .brk_perfil
    mov qword [rel linux_brk_solicitado],BRK_GLIBC_PAGINAS
.brk_perfil:
%endif
    mov rsi,[rel amplo_mmap_base]
    mov rdx,[rel amplo_heap_top]
    mov rcx,[rel amplo_pilha_inf]
    mov r8,[rel amplo_pilha_sup]
    mov r9,r8
    call linux_configurar_vm
%ifdef MODULO_LIBC64
    cmp qword [rel amplo_passo],18
    jne .sem_teste_heap
    %ifdef ARQUIVO_PTHREAD64
    cmp byte [rel amplo_pthread],1
    je .sem_teste_heap
%endif
%ifdef ARQUIVO_CAT64
    cmp byte [rel amplo_cat],1
    je .sem_teste_heap
%endif
    call amplo_heap_rollback
.sem_teste_heap:
%endif
    cmp qword [rel amplo_passo],12
    jne .sem_pressao_grande
    call amplo_rollback_grande
.sem_pressao_grande:
    mov qword [rel linux_at_base],0
    mov qword [rel linux_relro_inicio],0
    mov qword [rel linux_relro_fim],0
    mov qword [rel linux_relro_feito],0
    mov qword [rel linux_relro2_inicio],0
    mov qword [rel linux_relro2_fim],0
    mov qword [rel linux_relro2_feito],0
%ifdef MODULO_LIBC64
    cmp qword [rel amplo_passo],18
    jne .nao_app_relro
    mov rax,[abs AMPLA_INTERP64+104]
    mov rdx,rax
    and rax,-4096
    mov [rel linux_relro2_inicio],rax
    add rdx,[abs AMPLA_INTERP64+112]
    and rdx,-4096
    mov [rel linux_relro2_fim],rdx
    jmp .config_interp
.nao_app_relro:
%endif
    cmp qword [rel amplo_passo],12
    jae .modo
    cmp qword [rel amplo_passo],8
    jb .modo
.config_interp:
    mov rax,[abs AMPLA_INTERP64+40]
    mov [rel linux_at_base],rax
    mov rax,[abs AMPLA_PLANO64+104]
    mov rdx,rax
    and rax,-4096
    mov [rel linux_relro_inicio],rax
    add rdx,[abs AMPLA_PLANO64+112]
    and rdx,-4096
    mov [rel linux_relro_fim],rdx
.modo:
    mov qword [rel modo_amplo],1
    mov rax,[rel amplo_passo]
    mov [rel linux_arg_extra],rax
    cmp rax,5
    jb .pid
    mov qword [rel linux_arg_extra],0
%ifdef ARQUIVO_GLIBC64
%ifdef MODULO_LIBC64
    cmp qword [rel amplo_passo],18
    jne .nao_app_trace
    mov qword [rel linux_trace_n],0
%ifdef ARQUIVO_CAT64
    cmp byte [rel amplo_cat],1
    jne .app_pid
    mov qword [rel linux_arg_extra],24
.app_pid:
%endif
    jmp .pid
.nao_app_trace:
%endif
    cmp qword [rel amplo_passo],16
    jne .pid
    mov qword [rel linux_arg_extra],16 ; ld.so --version
    mov qword [rel linux_trace_n],0
%endif
.pid:
    add rax,43
    mov [rel linux_pid],rax
    call relogio_iniciar
    call aleatorio_iniciar
    mov rax,[rel amplo_pilha_sup]
    sub rax,U_CODIGO
    shr rax,12
    dec rax
    mov ebx,AMPLA_FRAMES64
    mov rdi,[rbx+rax*8]
    add rdi,4096
    mov rsi,[rel amplo_pilha_sup]
    mov rdx,[abs AMPLA_PLANO64]
    mov rcx,[abs AMPLA_PLANO64+8]
    mov r8,[abs AMPLA_PLANO64+16]
    mov r9,[abs AMPLA_PLANO64+24]
    call linux_pilha_inicial
    cmp qword [rel amplo_passo],26
    je .pilha_pe
    cmp qword [rel amplo_passo],23
    je .pilha_pe
    cmp qword [rel amplo_passo],22
    je .pilha_pe
    cmp qword [rel amplo_passo],21
    je .pilha_pe
    cmp qword [rel amplo_passo],19
    jne .pilha_pronta
.pilha_pe:
    mov rax,[rel amplo_pilha_sup]
    sub rax,16
.pilha_pronta:
    mov [rel linux_rsp_inicial],rax
%ifdef ARQUIVO_GLIBC64
%ifdef MODULO_LIBC64
    cmp qword [rel amplo_passo],18
    jne .nao_app_rng
    cmp byte [rel rng_auxv_pronto],1
    jne .app_rng_falhou
    lea rsi,[rel msg_app_entrada]
%ifdef ARQUIVO_PTHREAD64
    cmp byte [rel amplo_pthread],1
    jne .pthread_entrada
%ifdef PREEMPT_LOCAL64
    cmp byte [rel thread_preemptivo],1
    jne .pthread_ini_coop
    lea rsi,[rel msg_preempt_ini]
    jmp .pthread_mostrar
.pthread_ini_coop:
%endif
    lea rsi,[rel msg_pthread_ini]
    jmp .pthread_mostrar
.pthread_entrada:
%endif
%ifdef ARQUIVO_CAT64
    cmp byte [rel amplo_cat],1
    jne .app_entrada
    lea rsi,[rel msg_cat_ini]
%ifdef EXEC_BRFS64
    cmp byte [rel amplo_cat_brfs],1
    jne .app_entrada
    lea rsi,[rel msg_cat_brfs_ini]
%endif
.app_entrada:
%endif
%ifdef ARQUIVO_PTHREAD64
.pthread_mostrar:
%endif
    call texto64
    jmp .rng_ok
.nao_app_rng:
%endif
    cmp qword [rel amplo_passo],16
    jne .rng_ok
    cmp byte [rel rng_auxv_pronto],1
    jne .glibc_rng_falhou
    lea rsi,[rel msg_glibc_entrada]
    call texto64
.rng_ok:
%endif
    mov qword [rel chamadas_linux],0
    mov dword [rel win_last_error],0
    mov qword [rel linux_exit_status],0
    mov qword [rel linux_falta_vetor],0
    mov qword [rel linux_falta_erro],0
    mov qword [rel linux_falta_endereco],0
    mov qword [rel linux_falta_rip],0
    mov rax,[rel amplo_cr3]
    mov cr3,rax
    mov rdx,cr3
    cmp rdx,rax
    jne falha64
    lea rdx,[rel pml4_b]
    cmp rax,rdx
    je falha64
    mov [rel pilha_kernel_salva],rsp
    call fpu_limpar
    push qword U_SS
    push qword [rel linux_rsp_inicial]
    push qword 0x202
    push qword U_CS
    push qword [rel amplo_exec_entry]
    iretq
%ifdef ARQUIVO_GLIBC64
%ifdef MODULO_LIBC64
.app_rng_falhou:
    cli
    mov al,0xff
    out 0x21,al
    call linux_recolher_recursos
    lea rsi,[rel msg_app_sem_rng]
    call texto64
    jmp amplo_retorno.liberar_raiz
%endif
.glibc_rng_falhou:
    cli
    mov al,0xff
    out 0x21,al
    call linux_recolher_recursos
    lea rsi,[rel msg_glibc_sem_rng]
    call texto64
    jmp amplo_retorno.liberar_raiz
%endif

amplo_retorno:
    mov rsp,[rel pilha_kernel_salva]
    mov ax,0x10
    mov ds,ax
    mov es,ax
    mov ss,ax
    lea rax,[rel pml4]
    mov cr3,rax
%ifdef EXEC_BRFS64
    cmp byte [rel externo_tipo],0
    jne .externo_retorno
%endif
    cmp qword [rel amplo_passo],25
    je .thread_retorno
    cmp qword [rel amplo_passo],24
    je .thread_retorno
    cmp qword [rel amplo_passo],26
    je .pe_retorno
    cmp qword [rel amplo_passo],23
    je .pe_retorno
    cmp qword [rel amplo_passo],22
    je .pe_retorno
    cmp qword [rel amplo_passo],21
    je .pe_retorno
    cmp qword [rel amplo_passo],19
    je .pe_retorno
%ifdef ARQUIVO_GLIBC64
%ifdef MODULO_LIBC64
    cmp qword [rel amplo_passo],18
    je .app_retorno
%endif
    cmp qword [rel amplo_passo],16
    je .glibc_retorno
%endif
    cmp qword [rel amplo_passo],12
    jae .grande_retorno
    cmp qword [rel amplo_passo],8
    jae .interp_retorno
    cmp qword [rel amplo_passo],5
    jae .pie_retorno
    cmp qword [rel amplo_passo],0
    jne .recolher
    cmp qword [rel linux_falta_vetor],0
    jne falha64
    cmp qword [rel chamadas_linux],64
    jne falha64
    mov eax,AMPLA_FRAMES64
    mov rax,[rax+16*8]
    cmp qword [rax],43
    jne falha64
    ; Recursos do segundo processo precisam estar vazios antes de trocar VM.
    call memoria_linux_final
    call runtime_linux_final
    call tempo_final
    call aleatorio_final
    call arquivos_linux_final
    call ipc_final
    jmp .liberar_raiz
%ifdef ARQUIVO_GLIBC64
%ifdef MODULO_LIBC64
.app_retorno:
    cmp qword [rel linux_exit_status],0
    jne .app_diag
    cmp qword [rel linux_falta_vetor],0
    jne .app_diag
    cmp qword [rel linux_relro_feito],1
    jne falha64
    cmp qword [rel linux_relro2_feito],1
    jne falha64
    cmp qword [rel linux_child_tid],0
    jne falha64
    ; Confirma PTEs reais dos dois RELRO antes de devolver a memória.
    lea r12,[rel linux_relro_inicio]
    mov r13d,2
.app_relro:
    mov r14,[r12]
    cmp r14,[r12+8]
    jae falha64
.app_relro_pagina:
    mov rax,r14
    mov r11,[rel linux_pd_ativo]
    call linux_pte_buscar
    test rax,rax
    jz falha64
    mov rax,[rax]
    test rax,rax
    jns falha64
    and eax,7
    cmp eax,5
    jne falha64
    add r14,4096
    cmp r14,[r12+8]
    jb .app_relro_pagina
    add r12,24
    dec r13
    jnz .app_relro
    lea rsi,[rel msg_app_relro]
    call texto64
    %ifdef ARQUIVO_PTHREAD64
    cmp byte [rel amplo_pthread],1
    je .app_diag
%endif
%ifdef ARQUIVO_CAT64
    cmp byte [rel amplo_cat],1
    jne .app_heap_normal
    jmp .app_diag
.app_heap_normal:
%endif
    ; O alocador genuíno deve ter expandido o heap em mais de 32 KiB.
    ; Confirma as PTE de todos os quadros do brk antes de recuperar.
    cmp qword [rel linux_brk_paginas],BRK_GLIBC_PAGINAS
    jne falha64
    mov r12,[rel brk_atual]
    sub r12,[rel linux_brk_base]
    cmp r12,BRK_BYTES
    jbe falha64
    cmp r12,BRK_GLIBC_BYTES
    ja falha64
    add r12,4095
    shr r12,12
    xor r14d,r14d
.app_heap_pagina:
    mov rax,r14
    shl rax,12
    add rax,[rel linux_brk_base]
    mov r11,[rel linux_pd_ativo]
    call linux_pte_buscar
    test rax,rax
    jz falha64
    mov rax,[rax]
    bt rax,63
    jnc falha64
    mov edx,eax
    and edx,7
    cmp edx,7
    jne falha64
    ; Endereço físico precisa ser o quadro de propriedade do brk.
    btr rax,63
    and rax,-4096
    lea rbx,[rel brk_frames]
    cmp rax,[rbx+r14*8]
    jne falha64
    inc r14
    cmp r14,r12
    jb .app_heap_pagina
    lea rsi,[rel msg_app_heap]
    call texto64
    mov rax,r12
    call tempo_decimal
.app_diag:
    lea rsi,[rel msg_app_saida]
    call texto64
    mov rax,[rel linux_exit_status]
    call tempo_decimal
    lea rsi,[rel msg_app_vetor]
    call texto64
    mov rax,[rel linux_falta_vetor]
    call tempo_decimal
    lea rsi,[rel msg_app_endereco]
    call texto64
    mov rax,[rel linux_falta_endereco]
    call tempo_decimal
    lea rsi,[rel msg_app_rip]
    call texto64
    mov rax,[rel linux_falta_rip]
    call tempo_decimal
    lea rsi,[rel msg_app_erro]
    call texto64
    mov rax,[rel linux_falta_erro]
    call tempo_decimal
    call linux_trace_exibir
    cli
    mov al,0xff
    out 0x21,al
    call linux_recolher_recursos
    call memoria_linux_final
    call runtime_linux_final
    call arquivos_linux_final
    call ipc_final
    jmp .liberar_raiz
%endif
.glibc_retorno:
    lea rsi,[rel msg_glibc_saida]
    call texto64
    mov rax,[rel linux_exit_status]
    call tempo_decimal
    lea rsi,[rel msg_glibc_vetor]
    call texto64
    mov rax,[rel linux_falta_vetor]
    call tempo_decimal
    lea rsi,[rel msg_glibc_endereco]
    call texto64
    mov rax,[rel linux_falta_endereco]
    call tempo_decimal
    lea rsi,[rel msg_glibc_erro]
    call texto64
    mov rax,[rel linux_falta_erro]
    call tempo_decimal
    call linux_trace_exibir
    cli
    mov al,0xff
    out 0x21,al
    call linux_recolher_recursos
    call memoria_linux_final
    call runtime_linux_final
    call arquivos_linux_final
    call ipc_final
    jmp .liberar_raiz
%endif
.thread_retorno:
    cmp qword [rel linux_exit_status],0
    jne .thread_falha
    cmp qword [rel linux_falta_vetor],0
    jne .thread_falha
    cmp byte [rel thread_atual],0
    jne .thread_falha
    cmp byte [rel thread_ativo],0
    jne .thread_falha
    cmp byte [rel thread_concluiu],1
    jne .thread_falha
    cmp qword [rel thread_status],0
    jne .thread_falha
    cmp qword [rel amplo_passo],25
    jne .thread_estatico
    cmp qword [rel thread_trocas],2
    jne .thread_falha
    cmp qword [rel thread_waits],1
    jne .thread_falha
    cmp qword [rel thread_wakes],0
    jne .thread_falha
    jmp .thread_auto
.thread_estatico:
    cmp qword [rel thread_trocas],6
    jne .thread_falha
    cmp qword [rel thread_waits],3
    jne .thread_falha
    cmp qword [rel thread_timeouts],2
    jne .thread_falha
    cmp qword [rel thread_wakes],1
    jne .thread_falha
     .thread_auto:
    cmp qword [rel thread_auto_wakes],1
    jne .thread_falha
    cmp qword [rel thread_wait_addr],0
    jne .thread_falha
    cmp qword [rel thread_wait_addr+8],0
    jne .thread_falha
    cmp qword [rel linux_child_tid],0
    jne .thread_falha
    call linux_recolher_recursos
    call memoria_linux_final
    call runtime_linux_final
    call arquivos_linux_final
    call ipc_final
    call tempo_final
    call thread_iniciar
    jmp .liberar_raiz
.thread_falha:
    lea rsi,[rel msg_thread_falha]
    call texto64
    mov rax,[rel linux_exit_status]
    call tempo_decimal
    mov rax,[rel linux_falta_vetor]
    call tempo_decimal
    mov rax,[rel linux_falta_rip]
    call tempo_decimal
    mov rax,[rel thread_trocas]
    call tempo_decimal
    jmp falha64
.pe_retorno:
    cmp qword [rel amplo_passo],22
    je .pe_iat_falta
    cmp qword [rel linux_falta_vetor],0
    jne falha64
    cmp qword [rel amplo_passo],26
    jne .pe_console
    cmp qword [rel linux_exit_status],43
    jne .pe_arq_falha
    cmp qword [rel chamadas_linux],223 ; BRFS montado
    je .pe_checar_iat
    cmp qword [rel chamadas_linux],224 ; fallback RAMFS
    je .pe_checar_iat
.pe_arq_falha:
    lea rsi,[rel msg_pe_arq_falha]
    call texto64
    mov rax,[rel linux_exit_status]
    call tempo_decimal
    mov rax,[rel chamadas_linux]
    call tempo_decimal
    jmp falha64
.pe_console:
    cmp qword [rel amplo_passo],23
    jne .pe_21
    cmp qword [rel linux_exit_status],42
    jne falha64
    cmp qword [rel chamadas_linux],12
    jne falha64
    jmp .pe_checar_iat
.pe_21:
    cmp qword [rel amplo_passo],21
    jne .pe_uma
    cmp qword [rel linux_exit_status],37
    jne falha64
    cmp qword [rel chamadas_linux],3
    jne falha64
    jmp .pe_checar_iat
.pe_iat_falta:
    cmp qword [rel linux_exit_status],0
    jne falha64
    cmp qword [rel chamadas_linux],1
    jne falha64
    cmp qword [rel linux_falta_vetor],14
    jne falha64
    cmp qword [rel linux_falta_erro],7
    jne falha64
    mov rax,[abs AMPLA_RELOC64+24+16]
    cmp rax,[rel linux_falta_endereco]
    jne falha64
.pe_checar_iat:
    ; Todos os slots IAT preenchidos devem conter os endereços do módulo
    ; próprio; a mesma verificação de PTE abaixo confirma IAT RO/NX.
    mov r14d,1
.pe_iat:
    mov rax,r14
    shl rax,4
    lea rbx,[abs AMPLA_RELOC64+24]
    add rbx,rax
    mov rdx,[rbx]
    mov rax,rdx
    sub rax,U_CODIGO
    shr rax,12
    mov edi,AMPLA_FRAMES64
    mov rdi,[rdi+rax*8]
    test rdi,rdi
    jz falha64
    and edx,4095
    mov rax,[rbx+8]
    cmp qword [rdi+rdx],rax
    jne falha64
    inc r14
    cmp r14,[abs AMPLA_RELOC64]
    jb .pe_iat
    jmp .pe_verificar
.pe_uma:
    cmp qword [rel linux_exit_status],0
    jne falha64
    cmp qword [rel chamadas_linux],1
    jne falha64
.pe_verificar:
    ; Verifica PTEs reais de todas as paginas PE mapeadas, inclusive header R/NX.
    xor r14d,r14d
.pe_pagina:
    lea rbx,[abs AMPLA_PLANO64+AMPLA_PERMS]
    movzx r15d,byte [rbx+r14]
    test r15d,r15d
    jz .pe_proxima
    mov rax,r14
    shl rax,12
    add rax,U_CODIGO
    mov r11,[rel linux_pd_ativo]
    call linux_pte_buscar
    test rax,rax
    jz falha64
    mov rax,[rax]
    mov edx,5
    test r15d,2
    jz .pe_read_only
    or edx,2
.pe_read_only:
    test r15d,1
    jnz .pe_exec
    bt rax,63
    jnc falha64
    jmp .pe_perms
.pe_exec:
    bt rax,63
    jc falha64
.pe_perms:
    and eax,7
    cmp eax,edx
    jne falha64
.pe_proxima:
    inc r14
    cmp r14,AMPLA_NP
    jb .pe_pagina
    call linux_recolher_recursos
    call memoria_linux_final
    call win_mem_final
    call runtime_linux_final
    call arquivos_linux_final
    call ipc_final
    call tempo_final
    jmp .liberar_raiz
.grande_retorno:
    cmp qword [rel linux_exit_status],0
    jne falha64
    cmp qword [rel amplo_num_pts],6
    jne falha64
    cmp qword [rel amplo_passo],12
    ja .grande_falta
    cmp qword [rel linux_falta_vetor],0
    jne falha64
    cmp qword [rel chamadas_linux],30
    jb falha64
    jmp .grande_verificar
.grande_falta:
    cmp qword [rel chamadas_linux],1
    jne falha64
    cmp qword [rel linux_falta_vetor],14
    jne falha64
%ifdef BRFS_LOCAL64
    cmp qword [rel amplo_passo],20
    jne .nao_brfs_pf
    cmp qword [rel linux_falta_endereco],BRFS_BUFFER
    jne falha64
    cmp qword [rel linux_falta_erro],5
    jne falha64
    jmp .grande_verificar
.nao_brfs_pf:
%endif
%ifdef MODULO_LIBC64
    cmp qword [rel amplo_passo],17
    jne .nao_modulo_pf
    cmp qword [rel linux_falta_endereco],0x2000000
    jne falha64
    cmp qword [rel linux_falta_erro],5
    jne falha64
    jmp .grande_verificar
.nao_modulo_pf:
%endif
    cmp qword [rel amplo_passo],13
    jne .grande_nx
    cmp qword [rel linux_falta_endereco],0xffd000
    jne falha64
    cmp qword [rel linux_falta_erro],4
    jne falha64
    jmp .grande_verificar
.grande_nx:
    cmp qword [rel amplo_passo],14
    jne .grande_ro
    cmp qword [rel linux_falta_endereco],0xa00000
    jne falha64
    cmp qword [rel linux_falta_erro],0x15
    jne falha64
    jmp .grande_verificar
.grande_ro:
    cmp qword [rel linux_falta_endereco],0x600000
    jne falha64
    cmp qword [rel linux_falta_erro],7
    jne falha64
.grande_verificar:
    ; Todas as seis PDEs são PT de usuário; a identidade do pool começa na PDE 8.
    mov rbx,[rel amplo_pd]
    mov rax,[rbx+8*8]
    and rax,-4096
    cmp rax,0x1000000
    jne falha64
    mov rax,[rbx+8*8]
    and eax,0x85
    cmp eax,0x81
    jne falha64
%ifdef BRFS_LOCAL64
    cmp byte [rel brfs_montado],1
    jne .sem_brfs_protecao
    mov r12d,BRFS_BUFFER/0x200000
    mov r13d,BRFS_BUFFER
.brfs_protecao:
    mov rax,[rbx+r12*8]
    bt rax,63
    jnc falha64
    btr rax,63
    mov edx,eax
    and edx,0x87
    cmp edx,0x81
    jne falha64
    and rax,-4096
    cmp rax,r13
    jne falha64
    inc r12
    add r13,0x200000
    cmp r12,BRFS_BUFFER/0x200000+4
    jb .brfs_protecao
.sem_brfs_protecao:
%endif
%ifdef MODULO_LIBC64
    mov rax,[rbx+16*8]
    test rax,rax
    jns falha64 ; NX
    and eax,0x87
    cmp eax,0x81 ; supervisor RO PS P
    jne falha64
%endif
    call memoria_linux_final
    call runtime_linux_final
    call arquivos_linux_final
    call ipc_final
    call tempo_final
    jmp .liberar_raiz
.interp_retorno:
    cmp qword [rel linux_falta_vetor],0
    jne falha64
    cmp qword [rel amplo_passo],8
    ja .interp_negativo
    cmp qword [rel linux_exit_status],0
    jne falha64
    cmp qword [rel linux_relro_feito],1
    jne falha64
    cmp dword [rel mmap_ocupadas],0xf0 ; imagem lib 4 paginas, buffer ja liberado
    jne falha64
    cmp dword [rel fd_ativos],0
    jne falha64
    cmp qword [rel chamadas_linux],10
    jb falha64
    jmp .interp_recolher
.interp_negativo:
    cmp qword [rel linux_relro_feito],0
    jne falha64
    cmp dword [rel fd_ativos],0
    jne falha64
    cmp qword [rel amplo_passo],11
    je .interp_needed
    cmp qword [rel linux_exit_status],20
    jne falha64
    cmp dword [rel mmap_ocupadas],0xff
    jne falha64
    jmp .interp_snapshot
.interp_needed:
    cmp qword [rel linux_exit_status],16
    jne falha64
    cmp dword [rel mmap_ocupadas],0
    jne falha64
.interp_snapshot:
    ; O loader deve rejeitar antes de modificar a primeira ou outra relocação.
    mov rsi,[rel amplo_snapshot_fisico]
    mov edi,AMPLA_SNAPSHOT64
    mov ecx,512
    cld
    repe cmpsq
    jne falha64
.interp_recolher:
    call linux_recolher_recursos
    call memoria_linux_final
    call runtime_linux_final
    call arquivos_linux_final
    call ipc_final
    call tempo_final
    jmp .liberar_raiz
.pie_retorno:
    cmp qword [rel amplo_passo],7
    je .pie_retorno_falta
    cmp qword [rel chamadas_linux],4
    jne falha64
    cmp qword [rel linux_falta_vetor],0
    jne falha64
    jmp .pie_recursos
.pie_retorno_falta:
    cmp qword [rel chamadas_linux],1
    jne falha64
    cmp qword [rel linux_falta_vetor],14
    jne falha64
    cmp qword [rel linux_falta_erro],7
    jne falha64
    mov rax,[abs AMPLA_RELOC64+24] ; primeiro alvo na página RELRO
    cmp [rel linux_falta_endereco],rax
    jne falha64
.pie_recursos:
    call memoria_linux_final
    call runtime_linux_final
    call arquivos_linux_final
    call ipc_final
    call tempo_final
    jmp .liberar_raiz
%ifdef EXEC_BRFS64
.externo_retorno:
    cmp qword [rel linux_exit_status],0
    jne falha64
    cmp qword [rel linux_falta_vetor],0
    jne falha64
    cmp qword [rel chamadas_linux],2
    jne falha64
    cmp byte [rel externo_tipo],2
    jne .externo_elf_limpar
    xor r14d,r14d
    jmp .pe_iat
.externo_elf_limpar:
    call linux_recolher_recursos
    call memoria_linux_final
    call runtime_linux_final
    call arquivos_linux_final
    call ipc_final
    call tempo_final
    jmp .liberar_raiz
%endif
.recolher:
    ; Confirma que o processo realmente deixou recursos vivos.
    cmp qword [rel amplo_passo],1
    jne .falha_processo
    cmp qword [rel chamadas_linux],9
    jne falha64
    cmp qword [rel linux_falta_vetor],0
    jne falha64
    jmp .recursos_abertos
.falha_processo:
    cmp qword [rel chamadas_linux],8
    jne falha64
    cmp qword [rel amplo_passo],2
    jne .ver_gp
    cmp qword [rel linux_falta_vetor],14
    jne falha64
    cmp qword [rel linux_falta_erro],5
    jne falha64
    cmp qword [rel linux_falta_endereco],0x100000
    jne falha64
    jmp .recursos_abertos
.ver_gp:
    cmp qword [rel amplo_passo],3
    jne .ver_ud
    cmp qword [rel linux_falta_vetor],13
    jne falha64
    cmp qword [rel linux_falta_erro],0
    jne falha64
    jmp .recursos_abertos
.ver_ud:
    cmp qword [rel linux_falta_vetor],6
    jne falha64
.recursos_abertos:
    cmp dword [rel mmap_ocupadas],3
    jne falha64
    mov rax,[rel linux_brk_base]
    add rax,4096
    cmp [rel brk_atual],rax
    jne falha64
    cmp dword [rel fd_ativos],7
    jne falha64
    cmp qword [rel pipe_tamanho],5
    jne falha64
    mov ecx,0xc0000100
    rdmsr
    or eax,edx
    jz falha64
    call linux_recolher_recursos
    call memoria_linux_final
    call runtime_linux_final
    call arquivos_linux_final
    call ipc_final
    call tempo_final
.liberar_raiz:
    mov qword [rel modo_amplo],0
    mov qword [rel linux_arg_extra],0
    mov qword [rel linux_at_base],0
    mov qword [rel linux_relro_inicio],0
    mov qword [rel linux_relro_fim],0
    mov qword [rel linux_relro_feito],0
    mov qword [rel linux_relro2_inicio],0
    mov qword [rel linux_relro2_fim],0
    mov qword [rel linux_relro2_feito],0
    ; A PDE do processo anterior jamais foi modificada.
    mov rax,[rel amplo_old_pde]
    cmp qword [rel pd_b+16],rax
    jne falha64
    call linux_configurar_padrao
    call amplo_liberar
    mov edi,3
    call quadros_chamar
    cmp rax,4096
    jne falha64
%ifdef EXEC_BRFS64
    cmp byte [rel externo_tipo],0
    je .nao_externo
    lea rsi,[rel msg_ext_elf]
    cmp byte [rel externo_tipo],1
    je .externo_msg
    lea rsi,[rel msg_ext_pe]
.externo_msg:
    mov byte [rel externo_tipo],0
    call texto64
    mov eax,1
    ret
.nao_externo:
%endif
    cmp qword [rel amplo_passo],25
    jne .nao_clone3
    lea rsi,[rel msg_clone3]
    call texto64
    ret
.nao_clone3:
    cmp qword [rel amplo_passo],24
    jne .nao_thread
    lea rsi,[rel msg_thread]
    call texto64
    ret
.nao_thread:
    cmp qword [rel amplo_passo],26
    jne .nao_pe_arquivos
    lea rsi,[rel msg_pe_arquivos]
    call texto64
    ret
.nao_pe_arquivos:
    cmp qword [rel amplo_passo],23
    jne .nao_pe_console
    lea rsi,[rel msg_pe_console]
    call texto64
    ret
.nao_pe_console:
    cmp qword [rel amplo_passo],22
    jne .nao_pe_pf
    lea rsi,[rel msg_pe_iat_pf]
    call texto64
    ret
.nao_pe_pf:
    cmp qword [rel amplo_passo],21
    jne .nao_pe_import
    lea rsi,[rel msg_pe_import]
    call texto64
    ret
.nao_pe_import:
    cmp qword [rel amplo_passo],19
    jne .nao_pe
    lea rsi,[rel msg_pe]
    call texto64
    ret
.nao_pe:
%ifdef ARQUIVO_GLIBC64
%ifdef MODULO_LIBC64
    cmp qword [rel amplo_passo],18
    jne .nao_app_limpo
    lea rsi,[rel msg_app_limpo]
%ifdef ARQUIVO_PTHREAD64
    cmp byte [rel amplo_pthread],1
    jne .pthread_limpo
    cmp qword [rel linux_exit_status],0
    jne falha64
    cmp qword [rel linux_falta_vetor],0
    jne falha64
%ifdef PREEMPT_LOCAL64
    cmp byte [rel thread_preemptivo],1
    je .preempt_contadores
%endif
    cmp byte [rel thread_concluiu],8
    jne falha64
    cmp qword [rel thread_criados],8
    jne falha64
    cmp byte [rel thread_ativo],0
    jne falha64
    cmp qword [rel thread_status],0
    jne falha64
    cmp qword [rel thread_auto_wakes],5
    jne falha64
    cmp qword [rel thread_waits],9
    jne falha64
    cmp qword [rel thread_timeouts],2
    jne falha64
    cmp qword [rel thread_wakes],2
    jne falha64
    cmp qword [rel thread_trocas],16
    jne falha64
    cmp qword [rel thread_sleeps],2
    jne falha64
    cmp qword [rel thread_sleep_wakes],2
    jne falha64
%ifdef PREEMPT_LOCAL64
    jmp .pthread_verificar_slots
.preempt_contadores:
    cmp byte [rel thread_concluiu],2
    jne falha64
    cmp qword [rel thread_criados],2
    jne falha64
    cmp byte [rel thread_ativo],0
    jne falha64
    cmp qword [rel thread_status],0
    jne falha64
    cmp qword [rel thread_preemptions],3
    jb falha64
    cmp qword [rel thread_preempt_mask],7
    jne falha64
.pthread_verificar_slots:
%endif
    cmp dword [rel thread_slots],1
    jne falha64
    xor ecx,ecx
.pthread_sem_vazamento:
    lea rbx,[rel thread_wait_addr]
    cmp qword [rbx+rcx*8],0
    jne falha64
    lea rbx,[rel thread_deadline]
    cmp qword [rbx+rcx*8],0
    jne falha64
    lea rbx,[rel thread_guard_inf]
    cmp qword [rbx+rcx*8],0
    jne falha64
    lea rbx,[rel thread_guard_sup]
    cmp qword [rbx+rcx*8],0
    jne falha64
    lea rbx,[rel thread_tids]
    cmp qword [rbx+rcx*8],0
    jne falha64
    inc ecx
    cmp ecx,THREAD_MAX
    jb .pthread_sem_vazamento
    lea rdi,[rel thread_ctx+T_SIZE]
    mov ecx,T_SIZE*(THREAD_MAX-1)/8
    xor eax,eax
    cld
    repe scasq
    jne falha64
%ifdef PREEMPT_LOCAL64
    cmp byte [rel thread_preemptivo],1
    jne .pthread_fim_coop
    lea rsi,[rel msg_preempt_cont]
    call texto64
    mov rax,[rel thread_preemptions]
    call tempo_decimal
    lea rsi,[rel msg_preempt_fim]
    call thread_iniciar
    jmp .pthread_limpo_mostrar
.pthread_fim_coop:
%endif
    call thread_iniciar
    lea rsi,[rel msg_pthread_fim]
    jmp .pthread_limpo_mostrar
.pthread_limpo:
%endif
%ifdef ARQUIVO_CAT64
    cmp byte [rel amplo_cat],1
    jne .app_mostrar_limpo
    cmp qword [rel linux_exit_status],0
    jne falha64
    cmp qword [rel linux_falta_vetor],0
    jne falha64
    lea rsi,[rel msg_cat_fim]
%ifdef EXEC_BRFS64
    cmp byte [rel amplo_cat_brfs],1
    jne .app_mostrar_limpo
    lea rsi,[rel msg_cat_brfs_fim]
%endif
.app_mostrar_limpo:
%endif
%ifdef ARQUIVO_PTHREAD64
.pthread_limpo_mostrar:
%endif
    call texto64
    ret
.nao_app_limpo:
%endif
    cmp qword [rel amplo_passo],16
    jne .nao_glibc
    lea rsi,[rel msg_glibc_limpo]
    call texto64
    ret
.nao_glibc:
%endif
    cmp qword [rel amplo_passo],12
    jae .grande_ok
    cmp qword [rel amplo_passo],8
    ja .interp_rejeitado
    je .interp_ok
    cmp qword [rel amplo_passo],5
    jae .pie_ok
    cmp qword [rel amplo_passo],0
    jne .limpeza_ok
    lea rsi,[rel msg_amplo]
    call texto64
    lea rsi,[rel msg_runtime_amplo]
    call texto64
    lea rsi,[rel msg_raiz_ampla]
    call texto64
    ret
.grande_ok:
    cmp qword [rel amplo_passo],12
    jne .grande_pf
    lea rsi,[rel msg_grande]
    call texto64
    ret
.grande_pf:
%ifdef BRFS_LOCAL64
    cmp qword [rel amplo_passo],20
    jne .grande_pf_sem_brfs
    lea rsi,[rel msg_brfs_pf]
    jmp .grande_mostrar
.grande_pf_sem_brfs:
%endif
%ifdef MODULO_LIBC64
    cmp qword [rel amplo_passo],17
    jne .grande_pf_antiga
    lea rsi,[rel msg_modulo_pf]
    jmp .grande_mostrar
.grande_pf_antiga:
%endif
    cmp qword [rel amplo_passo],13
    jne .grande_msg_nx
    lea rsi,[rel msg_grande_guard]
    jmp .grande_mostrar
.grande_msg_nx:
    cmp qword [rel amplo_passo],14
    jne .grande_msg_ro
    lea rsi,[rel msg_grande_nx]
    jmp .grande_mostrar
.grande_msg_ro:
    lea rsi,[rel msg_grande_ro]
.grande_mostrar:
    call texto64
    ret
.interp_rejeitado:
    lea rsi,[rel msg_interp_rejeitado]
    call texto64
    ret
.interp_ok:
    lea rsi,[rel msg_interp]
    call texto64
    ret
.pie_ok:
    cmp qword [rel amplo_passo],7
    je .pie_falta_ok
    lea rsi,[rel msg_pie]
    call texto64
    lea rsi,[rel msg_pie_base]
    call texto64
    mov rax,[rel amplo_bias]
    call tempo_decimal
    ret
.pie_falta_ok:
    lea rsi,[rel msg_pie_falta]
    call texto64
    ret
.limpeza_ok:
    cmp qword [rel amplo_passo],1
    jne .msg_pf
    lea rsi,[rel msg_limpeza_ampla]
    jmp .mostrar
.msg_pf:
    cmp qword [rel amplo_passo],2
    jne .msg_gp
    lea rsi,[rel msg_falha_pf]
    jmp .mostrar
.msg_gp:
    cmp qword [rel amplo_passo],3
    jne .msg_ud
    lea rsi,[rel msg_falha_gp]
    jmp .mostrar
.msg_ud:
    lea rsi,[rel msg_falha_ud]
.mostrar:
    call texto64
    ret

amplo_aplicar_reloc:
    xor r12d,r12d
.alvo:
    cmp r12,[abs AMPLA_RELOC64]
    jae .relro
    lea rbx,[abs AMPLA_RELOC64+24]
    mov rax,r12
    shl rax,4
    add rbx,rax
    mov rdx,[rbx]
    mov rax,rdx
    sub rax,U_CODIGO
    shr rax,12
    mov edi,AMPLA_FRAMES64
    mov rdi,[rdi+rax*8]
    test rdi,rdi
    jz amplo_falha
    and edx,4095
    add rdi,rdx
    mov rax,[rbx+8]
    mov [rdi],rax
    inc r12
    jmp .alvo
.relro:
    mov r12,[abs AMPLA_RELOC64+8]
    mov r13,[abs AMPLA_RELOC64+16]
amplo_proteger_relro:
.proteger:
    cmp r12,r13
    jae .fim
    mov rax,r12
    sub rax,U_CODIGO
    shr rax,12
    call amplo_pte_indice
    mov rdx,[rbx]
    test rdx,rdx
    jns amplo_falha ; NX exigido
    and edx,7
    cmp edx,7
    jne amplo_falha ; P/U/W
    and qword [rbx],-3 ; RELRO somente leitura antes da execucao
    add r12,4096
    jmp .proteger
.fim:
    ret

; Quatro rejeições no guest usam cópia mutável da biblioteca própria.
; O planejador é a mesma rotina freestanding do carregamento positivo.
amplo_reloc_negativos:
    mov rdi,PIE_SCRATCH64
    lea rsi,[rel amplo_pie]
    mov ecx,amplo_pie_fim-amplo_pie
    cmp ecx,PIE_SCRATCH_CAP
    ja falha64
    cld
    rep movsb
    mov rdi,PIE_SCRATCH64
    mov rsi,amplo_pie_fim-amplo_pie
    mov edx,0x440000
    lea rcx,[abs AMPLA_PLANO64]
    push rbp
    mov rbp,rsp
    and rsp,-16
    call amplo_planejar
    mov rsp,rbp
    pop rbp
    test eax,eax
    jnz falha64
    ; Plano válido garante PHDRs válidos e PT_DYNAMIC único.
    mov rbx,PIE_SCRATCH64
    mov rcx,[abs AMPLA_PLANO64+16]
    mov rax,[rbx+32]
    add rax,rbx
.dinamico:
    cmp dword [rax],2
    je .achou
    add rax,56
    loop .dinamico
    jmp falha64
.achou:
    mov r13,[rax+8]
    add r13,rbx
    mov r14,[r13]
    mov qword [r13],1 ; DT_NEEDED
    mov r12d,-5
    call amplo_reloc_rejeitar
    mov [r13],r14
    mov rcx,[abs AMPLA_PLANO64+3336] ; tamanho PT_DYNAMIC arquivo
    shr rcx,4
    mov rax,r13
.rela:
    cmp qword [rax],7
    je .achou_rela
    add rax,16
    loop .rela
    jmp falha64
.achou_rela:
    mov rdx,[rax+8]
    add rdx,[abs AMPLA_PLANO64+40]
    lea rbx,[abs AMPLA_PLANO64+AMPLA_SEG]
    mov rcx,[abs AMPLA_PLANO64+AMPLA_NSEG]
.segmento:
    mov rax,rdx
    sub rax,[rbx]
    jc .proximo
    cmp rax,[rbx+16]
    jb .arquivo
.proximo:
    add rbx,40
    loop .segmento
    jmp falha64
.arquivo:
    add rax,[rbx+8]
    mov r13,PIE_SCRATCH64
    add r13,rax
    mov r14,[r13+8]
    mov rax,0x100000006 ; GLOB_DAT com símbolo
    mov [r13+8],rax
    mov r12d,-7
    call amplo_reloc_rejeitar
    mov [r13+8],r14
    mov r14,[r13]
    mov rax,PIE_SCRATCH64
    mov rax,[rax+24] ; destino RX = entry sem bias
    mov [r13],rax
    mov r12d,-7
    call amplo_reloc_rejeitar
    mov [r13],r14
    mov r14,[r13+24]
    mov rax,[r13]
    mov [r13+24],rax ; destino duplicado
    mov r12d,-8
    call amplo_reloc_rejeitar
    mov [r13+24],r14
    mov edi,3
    call quadros_chamar
    cmp rax,4096
    jne falha64
    mov edi,PIE_SCRATCH64
    mov ecx,PIE_SCRATCH_CAP/8
    xor eax,eax
    cld
    rep stosq
    lea rsi,[rel msg_reloc_neg]
    call texto64
    ret

amplo_reloc_rejeitar:
    lea rdi,[abs AMPLA_RELOC64]
    mov rax,0xabcdef9876543210
    mov ecx,259
    cld
    rep stosq
    mov rdi,PIE_SCRATCH64
    mov rsi,amplo_pie_fim-amplo_pie
    lea rdx,[abs AMPLA_PLANO64]
    lea rcx,[abs AMPLA_RELOC64]
    push rbp
    mov rbp,rsp
    and rsp,-16
    call amplo_relocador
    mov rsp,rbp
    pop rbp
    cmp eax,r12d
    jne falha64
    lea rdi,[abs AMPLA_RELOC64]
    mov rax,0xabcdef9876543210
    mov ecx,259
    repe scasq
    jne falha64
    ret

; RDI plano validado, RSI imagem imutável. Rejeita sobreposição de PTE
; antes de alocar cada página. BSS zerada pelo alocador físico.
amplo_mapear_imagem:
    mov [rel amplo_map_plano],rdi
    mov [rel amplo_map_origem],rsi
    xor r12d,r12d
.paginas:
    mov rbx,[rel amplo_map_plano]
    add rbx,AMPLA_PERMS
    movzx r14d,byte [rbx+r12]
    test r14,r14
    jz .proxima
    mov ebx,AMPLA_FRAMES64
    cmp qword [rbx+r12*8],0
    jne amplo_falha
    call quadros_alocar
    test rax,rax
    jz amplo_falha
    mov ebx,AMPLA_FRAMES64
    mov [rbx+r12*8],rax
    or rax,5
    test r14,2
    jz .sem_w
    or rax,2
.sem_w:
    test r14,1
    jnz .pte
    bts rax,63
.pte:
    push rax
    mov rax,r12
    call amplo_pte_indice
    pop rax
    mov [rbx],rax
.proxima:
    inc r12
    cmp r12,AMPLA_NP
    jb .paginas
    ; Copia bytes de arquivo pelos quadros físicos (BSS já zerada).
    xor r12d,r12d
.segmento:
    mov rbx,[rel amplo_map_plano]
    cmp r12,[rbx+AMPLA_NSEG]
    jae .fim
    imul rax,r12,40
    add rbx,AMPLA_SEG
    add rbx,rax
    mov r15,[rbx] ; virtual
    mov r13,[rbx+16] ; filesz
    mov r14,[rel amplo_map_origem]
    add r14,[rbx+8]
.copiar:
    test r13,r13
    jz .seg_proximo
    mov rax,r15
    sub rax,U_CODIGO
    shr rax,12
    mov ebx,AMPLA_FRAMES64
    mov rdi,[rbx+rax*8]
    test rdi,rdi
    jz amplo_falha
    mov rax,r15
    and eax,4095
    add rdi,rax
    mov ecx,4096
    sub rcx,rax
    cmp r13,rcx
    cmovb rcx,r13
    mov rsi,r14
    add r14,rcx
    add r15,rcx
    sub r13,rcx
    rep movsb
    jmp .copiar
.seg_proximo:
    inc r12
    jmp .segmento
.fim:
    ret


; Verifica PT_INTERP do fixture e planeja o interpretador próprio independente.
%ifdef MODULO_LIBC64
amplo_planejar_glibc_interp:
    cmp qword [abs AMPLA_PLANO64+56],caminho_glibc_fim-caminho_glibc
    jne falha64
    mov rsi,[rel amplo_origem]
    add rsi,[abs AMPLA_PLANO64+48]
    lea rdi,[rel caminho_glibc]
    mov ecx,caminho_glibc_fim-caminho_glibc
    cld
    repe cmpsb
    jne falha64
    cmp qword [abs AMPLA_PLANO64+64],0
    je falha64
    cmp qword [abs AMPLA_PLANO64+112],0
    je falha64
    ; brk após main deve caber antes do intérprete.
    mov rax,[abs AMPLA_PLANO64+32]
    add rax,BRK_GLIBC_BYTES
    jc falha64
    cmp rax,0x600000
    ja falha64
    lea rdi,[rel amplo_glibc]
    mov rsi,amplo_glibc_fim-amplo_glibc
    mov edx,0x600000
    lea rcx,[abs AMPLA_INTERP64]
    push rbp
    mov rbp,rsp
    and rsp,-16
    call amplo_planejar
    mov rsp,rbp
    pop rbp
    test eax,eax
    jnz falha64
    cmp qword [abs AMPLA_INTERP64+56],0
    jne falha64
    cmp qword [abs AMPLA_INTERP64+64],0
    je falha64
    cmp qword [abs AMPLA_INTERP64+112],0
    je falha64
    cmp qword [abs AMPLA_INTERP64+32],GRANDE_MMAP
    jae falha64
    ret
%endif
amplo_planejar_interp:
    cmp qword [abs AMPLA_PLANO64+56],caminho_interp_fim-caminho_interp
    jne falha64
    mov rsi,[rel amplo_origem]
    add rsi,[abs AMPLA_PLANO64+48]
    lea rdi,[rel caminho_interp]
    mov ecx,caminho_interp_fim-caminho_interp
    cld
    repe cmpsb
    jne falha64
    cmp qword [abs AMPLA_PLANO64+64],0
    je falha64
    cmp qword [abs AMPLA_PLANO64+88],0
    jne falha64
    ; RELRO main será reduzido pelo interpretador, apenas em intervalo validado.
    cmp qword [abs AMPLA_PLANO64+112],0
    je falha64
    mov rax,[abs AMPLA_PLANO64+104]
    mov rdx,rax
    and rdx,-4096
    add rax,[abs AMPLA_PLANO64+112]
    test eax,4095
    jnz falha64
    sub rax,rdx
    cmp rax,4096 ; fixture possui uma pagina RELRO, guardada integralmente
    jne falha64
    lea rdi,[rel amplo_interp]
    mov rsi,amplo_interp_fim-amplo_interp
    mov edx,0x500000
    lea rcx,[abs AMPLA_INTERP64]
    push rbp
    mov rbp,rsp
    and rsp,-16
    call amplo_planejar
    mov rsp,rbp
    pop rbp
    test eax,eax
    jnz falha64
    cmp qword [abs AMPLA_INTERP64+56],0
    jne falha64
    cmp qword [abs AMPLA_INTERP64+88],0
    jne falha64
    cmp qword [abs AMPLA_INTERP64+112],0
    je falha64
    mov rax,[abs AMPLA_INTERP64+104]
    add rax,[abs AMPLA_INTERP64+112]
    test eax,4095
    jnz falha64
    ; Interpretador freestanding não pode precisar de interp/NEEDED/RELA/PLT.
    lea rbx,[rel amplo_interp]
    mov rax,[rbx+32]
    add rax,rbx
    mov rcx,[abs AMPLA_INTERP64+16]
.procurar_dyn:
    cmp dword [rax],2
    je .dyn
    add rax,56
    loop .procurar_dyn
    jmp falha64
.dyn:
    mov rsi,[rax+8]
    add rsi,rbx
    mov rcx,[rax+32]
    test ecx,15
    jnz falha64
    shr rcx,4
    jz falha64
.dyn_loop:
    mov rax,[rsi]
    test rax,rax
    jz .fim
    cmp rax,4
    je .prox
    cmp rax,5
    je .prox
    cmp rax,6
    je .prox
    cmp rax,10
    je .prox
    cmp rax,11
    je .prox
    cmp rax,16
    je .prox
    cmp rax,30
    je .prox
    cmp rax,0x6ffffffb
    jne falha64
.prox:
    add rsi,16
    loop .dyn_loop
    jmp falha64
.fim:
    ret


%ifdef MODULO_LIBC64
; Perfil glibc: limite 1 MiB e rollback de crescimento parcialmente alocado.
; Reserva dois quadros existentes com sentinelas e provoca falta real de
; quadros numa ampliação; nenhuma PTE nova pode sobreviver à falha.
amplo_heap_rollback:
    mov edi,3
    call quadros_chamar
    mov [rel amplo_livres_pressao],rax
    cmp rax,BRK_GLIBC_PAGINAS
    jbe falha64
    mov rdi,[rel linux_brk_base]
    add rdi,BRK_GLIBC_BYTES+1
    call linux_brk
    cmp rax,[rel linux_brk_base]
    jne falha64
    mov rdi,[rel linux_brk_base]
    dec rdi
    call linux_brk
    cmp rax,[rel linux_brk_base]
    jne falha64
    ; Expande até o limite real e confere zero, proteção e devolução.
    mov rdi,[rel linux_brk_base]
    add rdi,BRK_GLIBC_BYTES
    call linux_brk
    mov rdx,[rel linux_brk_base]
    add rdx,BRK_GLIBC_BYTES
    cmp rax,rdx
    jne falha64
    lea rbx,[rel brk_frames]
    mov rax,[rbx+(BRK_GLIBC_PAGINAS-1)*8]
    cmp qword [rax],0
    jne falha64
    cmp qword [rax+4088],0
    jne falha64
    mov r14,rax
    mov rax,[rel brk_atual]
    sub rax,4096
    mov r11,[rel linux_pd_ativo]
    call linux_pte_buscar
    test rax,rax
    jz falha64
    mov rax,[rax]
    bt rax,63
    jnc falha64
    mov edx,eax
    and edx,7
    cmp edx,7
    jne falha64
    btr rax,63
    and rax,-4096
    cmp rax,r14
    jne falha64
    mov edi,3
    call quadros_chamar
    mov rdx,[rel amplo_livres_pressao]
    sub rdx,BRK_GLIBC_PAGINAS
    cmp rax,rdx
    jne falha64
    mov rdi,[rel linux_brk_base]
    call linux_brk
    cmp rax,[rel linux_brk_base]
    jne falha64
    call runtime_linux_final
    mov edi,3
    call quadros_chamar
    cmp rax,[rel amplo_livres_pressao]
    jne falha64
    ; Preserva dados em dois quadros originais durante falha parcial.
    mov rdi,[rel linux_brk_base]
    add rdi,8192
    call linux_brk
    mov rdx,[rel linux_brk_base]
    add rdx,8192
    cmp rax,rdx
    jne falha64
    lea rbx,[rel brk_frames]
    mov rax,[rbx]
    mov [rel amplo_fixo_primeiro],rax
    mov qword [rax],0x10203040
    mov rax,[rbx+8]
    mov [rel amplo_fixo_ultimo],rax
    mov qword [rax+4088],0x50607080
    mov edi,3
    call quadros_chamar
    sub rax,40
    jbe falha64
    mov [rel amplo_reservados_count],rax
    mov r13,rax
    xor r12d,r12d
.reservar:
    call quadros_alocar
    test rax,rax
    jz falha64
    mov ebx,SUP_SCRATCH64
    mov [rbx+r12*8],rax
    inc r12
    cmp r12,r13
    jb .reservar
    mov edi,3
    call quadros_chamar
    cmp rax,40
    jne falha64
    mov rdi,[rel linux_brk_base]
    add rdi,64*4096
    call linux_brk
    mov rdx,[rel linux_brk_base]
    add rdx,8192
    cmp rax,rdx
    jne falha64
    cmp rax,[rel brk_atual]
    jne falha64
    mov edi,3
    call quadros_chamar
    cmp rax,40
    jne falha64
    lea rbx,[rel brk_frames]
    mov rax,[rbx]
    cmp rax,[rel amplo_fixo_primeiro]
    jne falha64
    cmp qword [rax],0x10203040
    jne falha64
    mov rax,[rbx+8]
    cmp rax,[rel amplo_fixo_ultimo]
    jne falha64
    cmp qword [rax+4088],0x50607080
    jne falha64
    xor r14d,r14d
.checar:
    mov rax,r14
    shl rax,12
    add rax,[rel linux_brk_base]
    mov r11,[rel linux_pd_ativo]
    call linux_pte_buscar
    test rax,rax
    jz falha64
    mov rax,[rax]
    lea rbx,[rel brk_frames]
    cmp r14,2
    jae .vazia
    bt rax,63
    jnc falha64
    mov edx,eax
    and edx,7
    cmp edx,7
    jne falha64
    btr rax,63
    and rax,-4096
    cmp rax,[rbx+r14*8]
    jne falha64
    jmp .proxima
.vazia:
    test rax,rax
    jnz falha64
    cmp qword [rbx+r14*8],0
    jne falha64
.proxima:
    inc r14
    cmp r14,BRK_GLIBC_PAGINAS
    jb .checar
    xor r12d,r12d
.liberar:
    cmp r12,[rel amplo_reservados_count]
    jae .fim
    mov ebx,SUP_SCRATCH64
    mov rdx,[rbx+r12*8]
    test rdx,rdx
    jz falha64
    mov qword [rbx+r12*8],0
    call quadros_liberar
    cmp rax,1
    jne falha64
    inc r12
    jmp .liberar
.fim:
    mov rdi,[rel linux_brk_base]
    call linux_brk
    cmp rax,[rel linux_brk_base]
    jne falha64
    call runtime_linux_final
    mov edi,3
    call quadros_chamar
    cmp rax,[rel amplo_livres_pressao]
    jne falha64
    lea rsi,[rel msg_heap_rollback]
    call texto64
    ret
%endif

; Força exaustão parcial de 40 quadros numa solicitação de 64, em VM
; de 1024 páginas. A tentativa não pode publicar PTE, nem vazar quadros.
amplo_rollback_grande:
    mov edi,3
    call quadros_chamar
    cmp rax,40
    jbe falha64
    mov [rel amplo_livres_pressao],rax
    sub rax,40
    mov [rel amplo_reservados_count],rax
    mov r13,rax
    xor r12d,r12d
.reservar:
    mov edi,1
    xor edx,edx
    xor ecx,ecx
    call quadros_chamar
    test rax,rax
    jz falha64
    mov ebx,SUP_SCRATCH64
    mov [rbx+r12*8],rax
    inc r12
    cmp r12,r13
    jb .reservar
    mov edi,3
    call quadros_chamar
    cmp rax,40
    jne falha64
    xor edi,edi
    mov esi,64*4096
    mov edx,3
    mov r10d,0x22
    mov r8,-1
    xor r9d,r9d
    call linux_mmap
    cmp rax,-12
    jne falha64
    mov edi,3
    call quadros_chamar
    cmp rax,40
    jne falha64
    call memoria_linux_final
    ; FIXED substitui somente reserva própria e deve preservar o mapa
    ; original se acabarem os quadros no meio da substituição.
    xor edi,edi
    mov esi,32*4096
    mov edx,3
    mov r10d,0x22
    mov r8,-1
    xor r9d,r9d
    call linux_mmap
    cmp rax,[rel linux_mmap_base]
    jne falha64
    mov ebx, MMAP_GRUPOS64
    mov rax,[rbx]
    test rax,rax
    jz falha64
    cmp [rbx+31*8],rax
    jne falha64
    mov [rel amplo_fixo_grupo],rax
    mov ebx, MMAP_FRAMES64
    mov rax,[rbx]
    mov [rel amplo_fixo_primeiro],rax
    mov qword [rax],0x11223344
    mov rax,[rbx+31*8]
    mov [rel amplo_fixo_ultimo],rax
    mov qword [rax],0x55667788
    mov rdi,[rel linux_mmap_base]
    mov esi,32*4096
    mov edx,3
    mov r10d,0x32
    mov r8,-1
    xor r9d,r9d
    call linux_mmap
    cmp rax,-12
    jne falha64
    mov edi,3
    call quadros_chamar
    cmp rax,8
    jne falha64
    ; Sob pressão física, mremap não publica crescimento parcial.
    mov rdi,[rel linux_mmap_base]
    mov esi,32*4096
    mov edx,48*4096
    xor r10d,r10d
    call linux_mremap
    cmp rax,-12
    jne falha64
    mov edi,3
    call quadros_chamar
    cmp rax,8
    jne falha64
    ; Força MAYMOVE com um vizinho e somente sete quadros livres.
    mov rdi,[rel linux_mmap_base]
    add rdi,32*4096
    mov esi,4096
    mov edx,3
    mov r10d,0x100022
    mov r8,-1
    xor r9d,r9d
    call linux_mmap
    mov rdx,[rel linux_mmap_base]
    add rdx,32*4096
    cmp rax,rdx
    jne falha64
    mov ebx,MMAP_FRAMES64
    mov rax,[rbx+32*8]
    mov qword [rax],0x19887766
    mov rdi,[rel linux_mmap_base]
    mov esi,32*4096
    mov edx,48*4096
    mov r10d,1
    call linux_mremap
    cmp rax,-12
    jne falha64
    mov edi,3
    call quadros_chamar
    cmp rax,7
    jne falha64
    mov ebx,MMAP_FRAMES64
    mov rax,[rbx+32*8]
    cmp qword [rax],0x19887766
    jne falha64
    mov rdi,[rel linux_mmap_base]
    add rdi,32*4096
    mov esi,4096
    call linux_munmap
    test rax,rax
    jnz falha64
    mov edi,3
    call quadros_chamar
    cmp rax,8
    jne falha64
    mov ebx, MMAP_GRUPOS64
    mov rax,[rel amplo_fixo_grupo]
    cmp [rbx],rax
    jne falha64
    cmp [rbx+31*8],rax
    jne falha64
    mov ebx, MMAP_FRAMES64
    mov rax,[rbx]
    cmp rax,[rel amplo_fixo_primeiro]
    jne falha64
    cmp qword [rax],0x11223344
    jne falha64
    mov rax,[rbx+31*8]
    cmp rax,[rel amplo_fixo_ultimo]
    jne falha64
    cmp qword [rax],0x55667788
    jne falha64
    mov r11,[rel linux_pd_ativo]
    mov rax,[rel linux_mmap_base]
    call linux_pte_buscar
    test rax,rax
    jz falha64
    mov rdx,[rax]
    btr rdx,63
    and rdx,-4096
    cmp rdx,[rel amplo_fixo_primeiro]
    jne falha64
    lea rsi,[rel msg_mremap_rollback]
    call texto64
    ; Um FIXED fora do pool ou sobre vaga não toca a imagem ELF.
    mov edi,0x400000
    mov esi,4096
    mov edx,3
    mov r10d,0x32
    mov r8,-1
    xor r9d,r9d
    call linux_mmap
    cmp rax,-22
    jne falha64
    mov rdi,[rel linux_mmap_base]
    add rdi,31*4096
    mov esi,8192
    mov edx,3
    mov r10d,0x32
    mov r8,-1
    xor r9d,r9d
    call linux_mmap
    cmp rax,-22
    jne falha64
    mov rdi,[rel linux_mmap_base]
    mov esi,32*4096
    call linux_munmap
    test rax,rax
    jnz falha64
    call memoria_linux_final
    mov edi,3
    call quadros_chamar
    cmp rax,40
    jne falha64
    ; Provoca também falha parcial na cópia de arquivo (1 de 2).
    ; Registra um descritor regular de laboratório, sem acessar host.
    cmp dword [rel fd_ativos],0
    jne falha64
    mov dword [rel fd_ativos],1
    mov byte [rel fd_mapa],0
    mov byte [rel fd_desc_refs],1
    mov byte [rel fd_tipo],1
    mov byte [rel fd_objeto],2
    mov qword [rel fd_pos],7
    xor edi,edi
    mov esi,4096
    mov edx,1
    mov r10d,2
    mov r8d,3
    mov r9,0x100000000
    call linux_mmap
    cmp rax,-22 ; página inteiramente além de EOF
    jne falha64
    xor edi,edi
    mov esi,4096
    mov edx,7
    mov r10d,2
    mov r8d,3
    xor r9d,r9d
    call linux_mmap
    cmp rax,-22 ; RWX não permitido
    jne falha64
    xor edi,edi
    mov esi,39*4096
    mov edx,0
    mov r10d,0x22
    mov r8,-1
    xor r9d,r9d
    call linux_mmap
    cmp rax,[rel linux_mmap_base]
    jne falha64
    xor edi,edi
    mov esi,8192
    mov edx,1
    mov r10d,2
    mov r8d,3
    xor r9d,r9d
    call linux_mmap
    cmp rax,-12
    jne falha64
    cmp qword [rel fd_pos],7
    jne falha64
    mov edi,3
    call quadros_chamar
    cmp rax,1
    jne falha64
    mov rdi,[rel linux_mmap_base]
    mov esi,39*4096
    call linux_munmap
    test rax,rax
    jnz falha64
    mov edi,3
    call linux_close
    test rax,rax
    jnz falha64
    call arquivos_linux_final
    call memoria_linux_final
    mov edi,3
    call quadros_chamar
    cmp rax,40
    jne falha64
    lea rsi,[rel msg_arquivo_rollback]
    call texto64
    lea rsi,[rel msg_fixo_rollback]
    call texto64
    xor r12d,r12d
.liberar:
    cmp r12,[rel amplo_reservados_count]
    jae .fim
    mov ebx,SUP_SCRATCH64
    mov rdx,[rbx+r12*8]
    test rdx,rdx
    jz falha64
    mov qword [rbx+r12*8],0
    call quadros_liberar
    cmp rax,1
    jne falha64
    inc r12
    jmp .liberar
.fim:
    mov edi,3
    call quadros_chamar
    cmp rax,[rel amplo_livres_pressao]
    jne falha64
    lea rsi,[rel msg_grande_rollback]
    call texto64
    ret


amplo_falha:
    call amplo_liberar
    jmp falha64
amplo_liberar:
    xor r12d,r12d
.loop:
    mov ebx,AMPLA_FRAMES64
    mov rdx,[rbx+r12*8]
    test rdx,rdx
    jz .proxima
    mov qword [rbx+r12*8],0
    call quadros_liberar
    cmp rax,1
    jne falha64
.proxima:
    inc r12
    cmp r12,AMPLA_TOTAL_PAGINAS
    jb .loop
    ; Todas as tabelas são quadros de posse exclusiva do processo.
    lea r12,[rel amplo_cr3]
    mov r13d,3+AMPLA_MAX_PTS
.tabelas:
    mov rdx,[r12]
    test rdx,rdx
    jz .tabela_proxima
    mov qword [r12],0
    call quadros_liberar
    cmp rax,1
    jne falha64
.tabela_proxima:
    add r12,8
    dec r13
    jnz .tabelas
    ; Snapshot privado do teste de pressão não persiste entre processos.
    mov edi,AMPLA_SNAPSHOT64
    mov ecx,512
    xor eax,eax
    cld
    rep stosq
    ret

amplo_alocar_raiz:
    ; Identidade supervisor preservada; de uma a seis PDEs de usuário.
    lea r12,[rel amplo_cr3]
    mov r13,[rel amplo_num_pts]
    add r13,3
.tabela:
    call quadros_alocar
    test rax,rax
    jz amplo_falha
    mov [r12],rax
    add r12,8
    dec r13
    jnz .tabela
    mov rdi,[rel amplo_pd]
    lea rsi,[rel pd]
    mov ecx,512
    cld
    rep movsq
    xor ecx,ecx
    lea rdx,[rel amplo_pt]
    mov rbx,[rel amplo_pd]
.pdes:
    mov rax,[rdx+rcx*8]
    or rax,7
    mov [rbx+16+rcx*8],rax
    inc rcx
    cmp rcx,[rel amplo_num_pts]
    jb .pdes
    mov rax,[rel amplo_pd]
    or rax,7
    mov rbx,[rel amplo_pdpt]
    mov [rbx],rax
    mov rax,[rel amplo_pdpt]
    or rax,7
    mov rbx,[rel amplo_cr3]
    mov [rbx],rax
    ret

; RAX índice de página relativo a U_CODIGO; devolve endereço PTE em RBX.
amplo_pte_indice:
    push rax
    shr rax,9
    cmp rax,[rel amplo_num_pts]
    jae amplo_falha
    lea rbx,[rel amplo_pt]
    mov rbx,[rbx+rax*8]
    test rbx,rbx
    jz amplo_falha
    pop rax
    push rax
    and eax,511
    lea rbx,[rbx+rax*8]
    pop rax
    ret

align 16
amplo_clone3: incbin ARQUIVO_CLONE3_64
amplo_clone3_fim:
msg_clone3 db "FURYA64: THREADS CLONE3 RING3 E 4096 QUADROS LIVRES OK",10,0
align 16
amplo_thread: incbin ARQUIVO_THREAD64
amplo_thread_fim:
msg_thread db "FURYA64: THREADS CLONE RING3 E 4096 QUADROS LIVRES OK",10,0
msg_thread_falha db "FURYA64: THREADS FALHA STATUS VETOR RIP TROCAS",10,0
align 16
amplo_pe_planejar: incbin ARQUIVO_PE_PLANO64
align 16
amplo_pe: incbin ARQUIVO_PE64
amplo_pe_fim:
msg_pe db "FURYA64: PE32+ DIR64 BSS ABI MS X64 PTE E 4096 QUADROS LIVRES OK",10,0
align 16
amplo_pe_import: incbin ARQUIVO_PE_IMPORT64
amplo_pe_import_fim:
msg_pe_import db "FURYA64: PE32+ KERNEL32 IAT GETCURRENTPROCESSID EXITPROCESS STATUS37 RO NX RX E 4096 QUADROS LIVRES OK",10,0
align 16
amplo_pe_iat_pf: incbin ARQUIVO_PE_IAT_PF64
amplo_pe_iat_pf_fim:
msg_pe_iat_pf db "FURYA64: PE32+ IAT RO PF ESCRITA RING3 IMPORTS INTACTOS E 4096 QUADROS LIVRES OK",10,0
align 16
amplo_pe_console: incbin ARQUIVO_PE_CONSOLE64
amplo_pe_console_fim:
msg_pe_console db "FURYA64: WIN64 CONSOLE WRITEFILE VALIDADO IAT RO NX E 4096 QUADROS LIVRES OK",10,0
align 16
amplo_pe_arquivos: incbin ARQUIVO_PE_ARQUIVOS64
amplo_pe_arquivos_fim:
msg_pe_arquivos db "FURYA64: WIN64 VFS 28 IMPORTS IAT RO NX E 4096 QUADROS LIVRES OK",10,0
msg_pe_arq_falha db "FURYA64: WIN64 VFS FALHA STATUS CHAMADAS",10,0
align 16
amplo_win_shim:
    ; GetCurrentProcessId: DWORD em EAX; nenhuma trava ou DLL externa.
    mov eax,39
    syscall
    ret
    times 16-($-amplo_win_shim) db 0xcc
    ; ExitProcess: DWORD no ECX (Microsoft ABI), não retorna.
    mov edi,ecx
    mov eax,60
    syscall
    ud2
    times 32-($-amplo_win_shim) db 0xcc
    ; GetStdHandle: tabela limitada, handles opacos, sem stdin.
    mov eax,0x100
    cmp ecx,-11
    je .std_fim
    mov eax,0x104
    cmp ecx,-12
    je .std_fim
    xor eax,eax
    cmp ecx,-10
    je .std_fim
    mov rax,-1
.std_fim:
    ret
    times 80-($-amplo_win_shim) db 0xcc
    ; WriteFile: ABI MS x64 -> syscall privada do perfil; RSI/RDI não voláteis.
    mov rax,[rsp+40] ; quinto argumento lpOverlapped
    push rdi
    push rsi
    mov rdi,rcx
    mov rsi,rdx
    mov edx,r8d
    mov r10,r9
    mov r8,rax
    mov eax,0x46590001
    syscall
    pop rsi
    pop rdi
    ret
    times 128-($-amplo_win_shim) db 0xcc
    ; CreateFileA: compacto sete argumentos em seis da syscall privada.
    push rdi
    push rsi
    mov rdi,rcx
    mov rsi,rdx
    mov edx,r8d
    mov r10,r9
    mov eax,[rsp+56]
    shl rax,32
    mov r8d,[rsp+64]
    or r8,rax
    mov r9,[rsp+72]
    mov eax,0x46590002
    syscall
    pop rsi
    pop rdi
    ret
    times 192-($-amplo_win_shim) db 0xcc
    ; ReadFile
    mov rax,[rsp+40]
    push rdi
    push rsi
    mov rdi,rcx
    mov rsi,rdx
    mov edx,r8d
    mov r10,r9
    mov r8,rax
    mov eax,0x46590003
    syscall
    pop rsi
    pop rdi
    ret
    times 256-($-amplo_win_shim) db 0xcc
    ; CloseHandle
    push rdi
    mov rdi,rcx
    mov eax,0x46590004
    syscall
    pop rdi
    ret
    times 320-($-amplo_win_shim) db 0xcc
    ; SetFilePointerEx
    push rdi
    push rsi
    mov rdi,rcx
    mov rsi,rdx
    mov rdx,r8
    mov r10d,r9d
    mov eax,0x46590005
    syscall
    pop rsi
    pop rdi
    ret
    times 384-($-amplo_win_shim) db 0xcc
    ; GetFileSizeEx
    push rdi
    push rsi
    mov rdi,rcx
    mov rsi,rdx
    mov eax,0x46590006
    syscall
    pop rsi
    pop rdi
    ret
    times 448-($-amplo_win_shim) db 0xcc
    ; VirtualAlloc
    push rdi
    push rsi
    mov rdi,rcx
    mov rsi,rdx
    mov edx,r8d
    mov r10d,r9d
    mov eax,0x46590007
    syscall
    pop rsi
    pop rdi
    ret
    times 512-($-amplo_win_shim) db 0xcc
    ; VirtualFree
    push rdi
    push rsi
    mov rdi,rcx
    mov rsi,rdx
    mov edx,r8d
    mov eax,0x46590008
    syscall
    pop rsi
    pop rdi
    ret
    times 576-($-amplo_win_shim) db 0xcc
    ; VirtualProtect
    push rdi
    push rsi
    mov rdi,rcx
    mov rsi,rdx
    mov edx,r8d
    mov r10,r9
    mov eax,0x46590009
    syscall
    pop rsi
    pop rdi
    ret
    times 640-($-amplo_win_shim) db 0xcc
    ; GetTickCount64
    mov eax,0x4659000a
    syscall
    ret
    times 704-($-amplo_win_shim) db 0xcc
    ; QueryPerformanceCounter
    push rdi
    mov rdi,rcx
    mov eax,0x4659000b
    syscall
    pop rdi
    ret
    times 768-($-amplo_win_shim) db 0xcc
    ; QueryPerformanceFrequency
    push rdi
    mov rdi,rcx
    mov eax,0x4659000c
    syscall
    pop rdi
    ret
    times 832-($-amplo_win_shim) db 0xcc
    ; GetLastError
    mov eax,0x4659000d
    syscall
    ret
    times 896-($-amplo_win_shim) db 0xcc
    ; SetLastError
    push rdi
    mov edi,ecx
    mov eax,0x4659000e
    syscall
    pop rdi
    ret
    times 960-($-amplo_win_shim) db 0xcc
    ; GetSystemTimeAsFileTime
    push rdi
    mov rdi,rcx
    mov eax,0x4659000f
    syscall
    pop rdi
    ret
    times 1024-($-amplo_win_shim) db 0xcc
    ; Sleep
    push rdi
    mov edi,ecx
    mov eax,0x46590010
    syscall
    pop rdi
    ret
    times 1088-($-amplo_win_shim) db 0xcc
    ; GetSystemInfo
    push rdi
    mov rdi,rcx
    mov eax,0x46590011
    syscall
    pop rdi
    ret
    times 1152-($-amplo_win_shim) db 0xcc
    ; GetNativeSystemInfo (mesmo AMD64, sem camada WOW64)
    push rdi
    mov rdi,rcx
    mov eax,0x46590011
    syscall
    pop rdi
    ret
    times 1216-($-amplo_win_shim) db 0xcc
    ; GetFileType
    push rdi
    mov rdi,rcx
    mov eax,0x46590012
    syscall
    pop rdi
    ret
    times 1280-($-amplo_win_shim) db 0xcc
    ; GetCurrentThreadId: ID real do escalonador local.
    mov eax,186
    syscall
    ret
    times 1344-($-amplo_win_shim) db 0xcc
    ; WriteConsoleW: ABI MS x64, quinto argumento reservado.
    mov rax,[rsp+40]
    push rdi
    push rsi
    mov rdi,rcx
    mov rsi,rdx
    mov edx,r8d
    mov r10,r9
    mov r8,rax
    mov eax,0x46590013
    syscall
    pop rsi
    pop rdi
    ret
    times 1408-($-amplo_win_shim) db 0xcc
    ; CreateFileW: compacto sete argumentos em seis da syscall privada.
    push rdi
    push rsi
    mov rdi,rcx
    mov rsi,rdx
    mov edx,r8d
    mov r10,r9
    mov eax,[rsp+56]
    shl rax,32
    mov r8d,[rsp+64]
    or r8,rax
    mov r9,[rsp+72]
    mov eax,0x46590014
    syscall
    pop rsi
    pop rdi
    ret
    times 1472-($-amplo_win_shim) db 0xcc
    ; GetFileInformationByHandle: ABI MS x64, handle e destino.
    push rdi
    push rsi
    mov rdi,rcx
    mov rsi,rdx
    mov eax,0x46590015
    syscall
    pop rsi
    pop rdi
    ret
    times 1536-($-amplo_win_shim) db 0xcc
    ; VirtualQuery: endereço, estrutura, comprimento.
    push rdi
    push rsi
    mov rdi,rcx
    mov rsi,rdx
    mov rdx,r8
    mov eax,0x46590016
    syscall
    pop rsi
    pop rdi
    ret
    times 1600-($-amplo_win_shim) db 0xcc
    ; GetFileAttributesW: somente LPCWSTR, DWORD de retorno.
    push rdi
    mov rdi,rcx
    mov eax,0x46590017
    syscall
    pop rdi
    ret
    times 1664-($-amplo_win_shim) db 0xcc
    ; GetFileAttributesA: LPCSTR do recorte ASCII.
    push rdi
    mov rdi,rcx
    mov eax,0x46590018
    syscall
    pop rdi
    ret
amplo_win_shim_fim:
%ifdef BRFS_LOCAL64
align 16
amplo_brfs_pf: incbin ARQUIVO_BRFS_PF64
amplo_brfs_pf_fim:
msg_brfs_pf db "FURYA64: BRFS3 SUPERVISOR RO NX PF RING3 E 4096 QUADROS LIVRES OK",10,0
%endif
align 16
amplo_planejar: incbin ARQUIVO_PLANO64
align 16
amplo_relocador: incbin ARQUIVO_RELOC64
align 16
amplo_pie: incbin ARQUIVO_PIE64
amplo_pie_fim:
align 16
amplo_pie_exe: incbin ARQUIVO_PIE_EXE64
amplo_pie_exe_fim:
align 16
amplo_pie_falta: incbin ARQUIVO_PIE_FALTA64
amplo_pie_falta_fim:
align 16
amplo_dinamico: incbin ARQUIVO_DINAMICO64
amplo_dinamico_fim:
align 16
amplo_simfalta: incbin ARQUIVO_INTERP_SIMFALTA64
amplo_simfalta_fim:
align 16
amplo_rx: incbin ARQUIVO_INTERP_RX64
amplo_rx_fim:
align 16
amplo_needed: incbin ARQUIVO_INTERP_NEEDED64
amplo_needed_fim:
align 16
amplo_interp: incbin ARQUIVO_INTERP64
amplo_interp_fim:
align 16
amplo_elf: incbin ARQUIVO_AMPLO64
amplo_elf_fim:
align 16
amplo_grande: incbin ARQUIVO_GRANDE64
amplo_grande_fim:
align 16
amplo_guard: incbin ARQUIVO_GUARD64
amplo_guard_fim:
align 16
amplo_nx: incbin ARQUIVO_NX64
amplo_nx_fim:
align 16
amplo_ro: incbin ARQUIVO_RO64
amplo_ro_fim:
%ifdef MODULO_LIBC64
align 16
amplo_modulo_pf: incbin ARQUIVO_MODULO_PF64
amplo_modulo_pf_fim:
align 16
amplo_app_glibc: incbin ARQUIVO_APP_GLIBC64
amplo_app_glibc_fim:
%ifdef ARQUIVO_PTHREAD64
align 16
amplo_pthread_elf: incbin ARQUIVO_PTHREAD64
amplo_pthread_elf_fim:
msg_pthread_ini db "FURYA64: PTHREAD GLIBC GENUINO ENTRADA RING3",10,0
msg_pthread_fim db "FURYA64: PTHREAD GLIBC EXIT0 E 4096 QUADROS LIVRES OK",10,0
%ifdef PREEMPT_LOCAL64
align 16
amplo_preempt_elf: incbin ARQUIVO_PREEMPT64
amplo_preempt_elf_fim:
msg_preempt_ini db "FURYA64: PREEMPT GLIBC GENUINO ENTRADA RING3",10,0
msg_preempt_cont db "FURYA64: PREEMPT IRQ TROCAS ",0
msg_preempt_fim db "FURYA64: PREEMPT EXIT0 TRES SLOTS E 4096 QUADROS LIVRES OK",10,0
%endif
%endif
caminho_glibc db "/lib64/ld-linux-x86-64.so.2",0
caminho_glibc_fim:
%ifdef ARQUIVO_CAT64
align 16
amplo_cat_elf: incbin ARQUIVO_CAT64
amplo_cat_elf_fim:
msg_cat_ini db "FURYA64: CAT LOCAL ELF GENUINO ENTRADA RING3",10,0
msg_cat_fim db "FURYA64: CAT LOCAL EXIT0 E 4096 QUADROS LIVRES OK",10,0
%endif
msg_app_entrada db "FURYA64: APP GLIBC PT_INTERP REAL ENTRADA RING3",10,0
msg_app_sem_rng db "FURYA64: APP GLIBC RECUSADO SEM ENTROPIA REAL",10,0
msg_app_relro db "FURYA64: APP GLIBC RELRO MAIN E INTERP RO NX OK",10,0
msg_app_heap db "FURYA64: APP GLIBC HEAP RW NX QUADROS ",0
msg_heap_rollback db "FURYA64: APP GLIBC BRK LIMITE 256 PAGINAS ROLLBACK PRESSAO E DADOS OK",10,0
msg_app_saida db "FURYA64: APP GLIBC EXIT ",0
msg_app_vetor db "FURYA64: APP GLIBC VETOR ",0
msg_app_endereco db "FURYA64: APP GLIBC CR2 ",0
msg_app_rip db "FURYA64: APP GLIBC RIP ",0
msg_app_erro db "FURYA64: APP GLIBC ERRO ",0
msg_app_limpo db "FURYA64: APP GLIBC ENCERRADO E 4096 QUADROS LIVRES OK",10,0
msg_modulo_pf db "FURYA64: MODULO SUPERVISOR PF RING3 E 4096 QUADROS LIVRES OK",10,0
%endif
%ifdef ARQUIVO_GLIBC64
align 16
amplo_glibc: incbin ARQUIVO_GLIBC64
amplo_glibc_fim:
msg_glibc_entrada db "FURYA64: LD.SO GENUINO ENTRADA RING3",10,0
msg_glibc_sem_rng db "FURYA64: LD.SO RECUSADO SEM ENTROPIA REAL",10,0
msg_glibc_saida db "FURYA64: LD.SO EXIT ",0
msg_glibc_vetor db "FURYA64: LD.SO VETOR ",0
msg_glibc_endereco db "FURYA64: LD.SO CR2 ",0
msg_glibc_erro db "FURYA64: LD.SO ERRO ",0
msg_glibc_limpo db "FURYA64: LD.SO PROCESSO ENCERRADO E 4096 QUADROS LIVRES OK",10,0
%endif

section .rodata
msg_reloc_neg db "FURYA64: 4 RELOCACOES INVALIDAS REJEITADAS NO GUEST SEM PUBLICAR PLANO OK",10,0
caminho_interp db CAMINHO_INTERP64,0
caminho_interp_fim:
msg_arquivo_rollback db "FURYA64: MMAP ARQUIVO EXAUSTAO EOF RWX E FD INTACTO OK",10,0
msg_fixo_rollback db "FURYA64: MMAP FIXED ROLLBACK MAPA ORIGINAL INTACTO OK",10,0
msg_mremap_rollback db "FURYA64: MREMAP PRESSAO RAM ORIGEM VIZINHO INTACTOS OK",10,0
msg_grande_rollback db "FURYA64: MMAP GRANDE EXAUSTAO 40 DE 64 ROLLBACK SEM VAZAMENTO OK",10,0
msg_grande_guard db "FURYA64: GUARDA 12 MIB PF NAO PRESENTE E 4096 LIVRES OK",10,0
msg_grande_nx db "FURYA64: NX EM PDE ALTA PF EXECUCAO E 4096 LIVRES OK",10,0
msg_grande_ro db "FURYA64: RO EM PDE DIFERENTE PF ESCRITA E 4096 LIVRES OK",10,0
msg_grande db "FURYA64: SEIS PDE PRIVADAS BSS MMAP GRANDE E 4096 QUADROS LIVRES OK",10,0
msg_interp_rejeitado db "FURYA64: PT_INTERP REJEITOU ELF SEM RELOCACAO PARCIAL E 4096 QUADROS LIVRES OK",10,0
msg_interp db "FURYA64: PT_INTERP AT_BASE AT_ENTRY BIBLIOTECA E 4096 QUADROS LIVRES OK",10,0
msg_pie_falta db "FURYA64: RELRO ESCRITA GEROU PF RING3 E 4096 QUADROS LIVRES OK",10,0
msg_pie db "FURYA64: PIE RELATIVE 2 ALVOS RELRO RO E 4096 QUADROS LIVRES OK",10,0
msg_pie_base db "FURYA64: PIE BASE ",0
msg_falha_pf db "FURYA64: PF RING3 ENCERROU PROCESSO E RECUPEROU 4096 QUADROS OK",10,0
msg_falha_gp db "FURYA64: GP RING3 ENCERROU PROCESSO E RECUPEROU 4096 QUADROS OK",10,0
msg_falha_ud db "FURYA64: UD RING3 ENCERROU PROCESSO E RECUPEROU 4096 QUADROS OK",10,0
msg_limpeza_ampla db "FURYA64: EXIT RECUPEROU MMAP BRK TLS FD PIPE E 4096 QUADROS OK",10,0
msg_raiz_ampla db "FURYA64: CR3 PML4 PDPT PD PT EXCLUSIVOS LIBERADOS OK",10,0
msg_runtime_amplo db "FURYA64: ABI LINUX 64 CHAMADAS E AUXV NA VM MULTIPAGINA OK",10,0
msg_amplo db "FURYA64: ELF64 TRES PT_LOAD MULTIPAGINA E RECURSOS LIBERADOS OK",10,0
section .data align=8
modo_amplo dq 0
amplo_passo dq 0
%ifdef ARQUIVO_PTHREAD64
amplo_pthread db 0
%endif
%ifdef ARQUIVO_CAT64
amplo_cat db 0
%ifdef EXEC_BRFS64
amplo_cat_brfs db 0
%endif
%endif
linux_falta_vetor dq 0
linux_falta_erro dq 0
linux_falta_endereco dq 0
linux_falta_rip dq 0
amplo_old_pde dq 0
amplo_origem dq 0
amplo_tamanho dq 0
amplo_bias dq 0
amplo_map_plano dq 0
amplo_map_origem dq 0
amplo_exec_entry dq 0
amplo_heap_top dq 0
amplo_snapshot_fisico dq 0
amplo_cr3 dq 0
amplo_pdpt dq 0
amplo_pd dq 0
amplo_pt: times AMPLA_MAX_PTS dq 0
amplo_num_pts dq 1
amplo_pilha_inf dq 0
amplo_pilha_sup dq 0
amplo_fixo_grupo dq 0
amplo_fixo_primeiro dq 0
amplo_fixo_ultimo dq 0
amplo_mmap_base dq 0
amplo_mmap_cap dq 0
amplo_livres_pressao dq 0
amplo_reservados_count dq 0
section .bss align=8
