; Plano validado, páginas físicas independentes e carregamento ELF64 multipágina.
%define AMPLA_NP 480
%define AMPLA_PERMS 776
%define AMPLA_SEG 136
%define AMPLA_NSEG 120
%define AMPLA_NPAG 128
%define AMPLA_STACK_INF 0x5fe000
%define AMPLA_STACK_SUP 0x600000
%define AMPLA_MMAP 0x5e0000

section .text
bits 64
amplo_testar:
    push rbp
    mov rbp,rsp
    and rsp,-16
    lea rdi,[rel amplo_elf]
    mov rsi,amplo_elf_fim-amplo_elf
    xor edx,edx
    lea rcx,[rel amplo_plano]
    call amplo_planejar
    mov rsp,rbp
    pop rbp
    test eax,eax
    jnz falha64
    ; Metadados de PIE/loader/TLS ainda não são executáveis neste perfil.
    cmp qword [rel amplo_plano+56],0
    jne falha64
    cmp qword [rel amplo_plano+64],0
    jne falha64
    cmp qword [rel amplo_plano+88],0
    jne falha64
    cmp qword [rel amplo_plano+AMPLA_NSEG],3
    jne falha64
    cmp qword [rel amplo_plano+AMPLA_NPAG],6
    jb falha64
    mov rax,[rel pd_b+16]
    mov [rel amplo_old_pde],rax
    call amplo_alocar_raiz
    xor r12d,r12d
.paginas:
    lea rbx,[rel amplo_plano+AMPLA_PERMS]
    movzx r14d,byte [rbx+r12]
    test r14,r14
    jz .proxima
    call quadros_alocar
    test rax,rax
    jz amplo_falha
    lea rbx,[rel amplo_frames]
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
    mov rbx,[rel amplo_pt]
    mov [rbx+r12*8],rax
.proxima:
    inc r12
    cmp r12,AMPLA_NP
    jb .paginas
    ; Pilha separada por lacuna de guarda, duas páginas RW/NX.
    mov r12d,510
.pilha:
    call quadros_alocar
    test rax,rax
    jz amplo_falha
    lea rbx,[rel amplo_frames]
    mov [rbx+r12*8],rax
    or rax,7
    bts rax,63
    mov rbx,[rel amplo_pt]
    mov [rbx+r12*8],rax
    inc r12
    cmp r12,512
    jb .pilha

    ; Copia bytes de arquivo pelos quadros físicos (BSS já zerada).
    xor r12d,r12d
.segmento:
    cmp r12,[rel amplo_plano+AMPLA_NSEG]
    jae .executar
    imul rax,r12,40
    lea rbx,[rel amplo_plano+AMPLA_SEG]
    add rbx,rax
    mov r15,[rbx] ; virtual
    mov r13,[rbx+16] ; filesz
    lea r14,[rel amplo_elf]
    add r14,[rbx+8]
.copiar:
    test r13,r13
    jz .seg_proximo
    mov rax,r15
    sub rax,U_CODIGO
    shr rax,12
    lea rbx,[rel amplo_frames]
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
.executar:
    ; Elimina os endereços fixos do runtime: brk segue o topo da imagem,
    ; mmap usa reserva separada, pilha e auxv são do plano atual.
    mov rdi,[rel amplo_pt]
    mov esi,AMPLA_MMAP
    mov rdx,[rel amplo_plano+32]
    mov ecx,AMPLA_STACK_INF
    mov r8d,AMPLA_STACK_SUP
    mov r9d,AMPLA_STACK_SUP
    call linux_configurar_vm
    mov qword [rel modo_amplo],1
    mov rax,[rel amplo_passo]
    mov [rel linux_arg_extra],rax
    add rax,43
    mov [rel linux_pid],rax
    call relogio_iniciar
    call aleatorio_iniciar
    lea rax,[rel amplo_frames]
    mov rdi,[rax+511*8]
    add rdi,4096
    mov esi,AMPLA_STACK_SUP
    mov rdx,[rel amplo_plano]
    mov rcx,[rel amplo_plano+8]
    mov r8,[rel amplo_plano+16]
    mov r9,[rel amplo_plano+24]
    call linux_pilha_inicial
    mov [rel linux_rsp_inicial],rax
    mov qword [rel chamadas_linux],0
    mov qword [rel linux_falta_vetor],0
    mov qword [rel linux_falta_erro],0
    mov qword [rel linux_falta_endereco],0
    mov rax,[rel amplo_cr3]
    mov cr3,rax
    mov rdx,cr3
    cmp rdx,rax
    jne falha64
    lea rdx,[rel pml4_b]
    cmp rax,rdx
    je falha64
    mov [rel pilha_kernel_salva],rsp
    push qword U_SS
    push qword [rel linux_rsp_inicial]
    push qword 0x202
    push qword U_CS
    push qword [rel amplo_plano]
    iretq

amplo_retorno:
    mov rsp,[rel pilha_kernel_salva]
    mov ax,0x10
    mov ds,ax
    mov es,ax
    mov ss,ax
    lea rax,[rel pml4]
    mov cr3,rax
    cmp qword [rel amplo_passo],0
    jne .recolher
    cmp qword [rel linux_falta_vetor],0
    jne falha64
    cmp qword [rel chamadas_linux],60
    jne falha64
    lea rax,[rel amplo_frames]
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
    cmp qword [rel amplo_passo],0
    jne .limpeza_ok
    lea rsi,[rel msg_amplo]
    call texto64
    lea rsi,[rel msg_runtime_amplo]
    call texto64
    lea rsi,[rel msg_raiz_ampla]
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

amplo_falha:
    call amplo_liberar
    jmp falha64
amplo_liberar:
    xor r12d,r12d
.loop:
    lea rbx,[rel amplo_frames]
    mov rdx,[rbx+r12*8]
    test rdx,rdx
    jz .proxima
    mov qword [rbx+r12*8],0
    call quadros_liberar
    cmp rax,1
    jne falha64
.proxima:
    inc r12
    cmp r12,512
    jb .loop
    ; Todas as quatro tabelas são quadros de posse exclusiva do processo.
    lea r12,[rel amplo_cr3]
    mov r13d,4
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
    ret

amplo_alocar_raiz:
    ; Identidade supervisor preservada; somente a PDE 2 pertence ao usuário.
    lea r12,[rel amplo_cr3]
    mov r13d,4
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
    mov rax,[rel amplo_pt]
    or rax,7
    mov rbx,[rel amplo_pd]
    mov [rbx+16],rax
    mov rax,[rel amplo_pd]
    or rax,7
    mov rbx,[rel amplo_pdpt]
    mov [rbx],rax
    mov rax,[rel amplo_pdpt]
    or rax,7
    mov rbx,[rel amplo_cr3]
    mov [rbx],rax
    ret

align 16
amplo_planejar: incbin ARQUIVO_PLANO64
align 16
amplo_elf: incbin ARQUIVO_AMPLO64
amplo_elf_fim:

section .rodata
msg_falha_pf db "FURYA64: PF RING3 ENCERROU PROCESSO E RECUPEROU 4096 QUADROS OK",10,0
msg_falha_gp db "FURYA64: GP RING3 ENCERROU PROCESSO E RECUPEROU 4096 QUADROS OK",10,0
msg_falha_ud db "FURYA64: UD RING3 ENCERROU PROCESSO E RECUPEROU 4096 QUADROS OK",10,0
msg_limpeza_ampla db "FURYA64: EXIT RECUPEROU MMAP BRK TLS FD PIPE E 4096 QUADROS OK",10,0
msg_raiz_ampla db "FURYA64: CR3 PML4 PDPT PD PT EXCLUSIVOS LIBERADOS OK",10,0
msg_runtime_amplo db "FURYA64: ABI LINUX 55 CHAMADAS E AUXV NA VM MULTIPAGINA OK",10,0
msg_amplo db "FURYA64: ELF64 TRES PT_LOAD MULTIPAGINA E RECURSOS LIBERADOS OK",10,0
section .data align=8
modo_amplo dq 0
amplo_passo dq 0
linux_falta_vetor dq 0
linux_falta_erro dq 0
linux_falta_endereco dq 0
amplo_old_pde dq 0
amplo_cr3 dq 0
amplo_pdpt dq 0
amplo_pd dq 0
amplo_pt dq 0
section .bss align=8
amplo_plano: resb 1256
amplo_frames: resq 512
