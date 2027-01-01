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
.origem:

    mov [rel amplo_origem],rdi
    mov [rel amplo_tamanho],rsi
    mov [rel amplo_bias],rdx
    push rbp
    mov rbp,rsp
    and rsp,-16
    lea rcx,[rel amplo_plano]
    call amplo_planejar
    mov rsp,rbp
    pop rbp
    test eax,eax
    jnz falha64
    ; Perfil estático original ou PIE mínimo sem imports/interprete.
    cmp qword [rel amplo_passo],8
    jae .interpretador
    cmp qword [rel amplo_passo],5
    jae .pie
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
    jmp .raiz
.pie:
    mov rdi,[rel amplo_origem]
    mov rsi,[rel amplo_tamanho]
    lea rdx,[rel amplo_plano]
    lea rcx,[rel amplo_reloc]
    push rbp
    mov rbp,rsp
    and rsp,-16
    call amplo_relocador
    mov rsp,rbp
    pop rbp
    test eax,eax
    jnz falha64
    cmp qword [rel amplo_reloc],2
    jne falha64
    cmp qword [rel amplo_reloc+8],0
    je falha64
    jmp .raiz
.interpretador:
    call amplo_planejar_interp
.raiz:
    mov rax,[rel pd_b+16]
    mov [rel amplo_old_pde],rax
    call amplo_alocar_raiz
    lea rdi,[rel amplo_plano]
    mov rsi,[rel amplo_origem]
    call amplo_mapear_imagem
    mov rax,[rel amplo_plano]
    mov [rel amplo_exec_entry],rax
    mov rax,[rel amplo_plano+32]
    mov [rel amplo_heap_top],rax
    cmp qword [rel amplo_passo],8
    jb .pilha_preparar
    ; Fotografa os bytes da página RELRO do main antes de qualquer relocação.
    mov rax,[rel amplo_plano+104]
    and rax,-4096
    sub rax,U_CODIGO
    shr rax,12
    lea rbx,[rel amplo_frames]
    mov rsi,[rbx+rax*8]
    test rsi,rsi
    jz amplo_falha
    mov [rel amplo_snapshot_fisico],rsi
    lea rdi,[rel amplo_snapshot]
    mov ecx,512
    cld
    rep movsq
    lea rdi,[rel amplo_plano_interp]
    lea rsi,[rel amplo_interp]
    call amplo_mapear_imagem
    mov rax,[rel amplo_plano_interp]
    mov [rel amplo_exec_entry],rax
    mov rax,[rel amplo_plano_interp+32]
    cmp rax,[rel amplo_heap_top]
    jbe .interp_relro
    mov [rel amplo_heap_top],rax
.interp_relro:
    mov r12,[rel amplo_plano_interp+104]
    and r12,-4096
    mov r13,[rel amplo_plano_interp+104]
    add r13,[rel amplo_plano_interp+112]
    call amplo_proteger_relro
.pilha_preparar:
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

.executar:
    cmp qword [rel amplo_passo],5
    jb .configurar
    cmp qword [rel amplo_passo],8
    jae .configurar
    call amplo_aplicar_reloc
.configurar:
    ; Elimina os endereços fixos do runtime: brk segue o topo da imagem,
    ; mmap usa reserva separada, pilha e auxv são do plano atual.
    mov rdi,[rel amplo_pt]
    mov esi,AMPLA_MMAP
    mov rdx,[rel amplo_heap_top]
    mov ecx,AMPLA_STACK_INF
    mov r8d,AMPLA_STACK_SUP
    mov r9d,AMPLA_STACK_SUP
    call linux_configurar_vm
    mov qword [rel linux_at_base],0
    mov qword [rel linux_relro_inicio],0
    mov qword [rel linux_relro_fim],0
    mov qword [rel linux_relro_feito],0
    cmp qword [rel amplo_passo],8
    jb .modo
    mov rax,[rel amplo_plano_interp+40]
    mov [rel linux_at_base],rax
    mov rax,[rel amplo_plano+104]
    mov rdx,rax
    and rax,-4096
    mov [rel linux_relro_inicio],rax
    add rdx,[rel amplo_plano+112]
    mov [rel linux_relro_fim],rdx
.modo:
    mov qword [rel modo_amplo],1
    mov rax,[rel amplo_passo]
    mov [rel linux_arg_extra],rax
    cmp rax,5
    jb .pid
    mov qword [rel linux_arg_extra],0
.pid:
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
    mov qword [rel linux_exit_status],0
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
    push qword [rel amplo_exec_entry]
    iretq

amplo_retorno:
    mov rsp,[rel pilha_kernel_salva]
    mov ax,0x10
    mov ds,ax
    mov es,ax
    mov ss,ax
    lea rax,[rel pml4]
    mov cr3,rax
    cmp qword [rel amplo_passo],8
    jae .interp_retorno
    cmp qword [rel amplo_passo],5
    jae .pie_retorno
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
    lea rdi,[rel amplo_snapshot]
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
    mov rax,[rel amplo_reloc+24] ; primeiro alvo na página RELRO
    cmp [rel linux_falta_endereco],rax
    jne falha64
.pie_recursos:
    call memoria_linux_final
    call runtime_linux_final
    call arquivos_linux_final
    call ipc_final
    call tempo_final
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
    mov qword [rel linux_at_base],0
    mov qword [rel linux_relro_inicio],0
    mov qword [rel linux_relro_fim],0
    mov qword [rel linux_relro_feito],0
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
    cmp r12,[rel amplo_reloc]
    jae .relro
    lea rbx,[rel amplo_reloc+24]
    mov rax,r12
    shl rax,4
    add rbx,rax
    mov rdx,[rbx]
    mov rax,rdx
    sub rax,U_CODIGO
    shr rax,12
    lea rdi,[rel amplo_frames]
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
    mov r12,[rel amplo_reloc+8]
    mov r13,[rel amplo_reloc+16]
amplo_proteger_relro:
    mov rbx,[rel amplo_pt]
.proteger:
    cmp r12,r13
    jae .fim
    mov rax,r12
    sub rax,U_CODIGO
    shr rax,12
    mov rdx,[rbx+rax*8]
    test rdx,rdx
    jns amplo_falha ; NX exigido
    and edx,7
    cmp edx,7
    jne amplo_falha ; P/U/W
    and qword [rbx+rax*8],-3 ; RELRO somente leitura antes da execucao
    add r12,4096
    jmp .proteger
.fim:
    ret

; Quatro rejeições no guest usam cópia mutável da biblioteca própria.
; O planejador é a mesma rotina freestanding do carregamento positivo.
amplo_reloc_negativos:
    lea rdi,[rel pie_mutavel]
    lea rsi,[rel amplo_pie]
    mov ecx,amplo_pie_fim-amplo_pie
    cld
    rep movsb
    lea rdi,[rel pie_mutavel]
    mov rsi,amplo_pie_fim-amplo_pie
    mov edx,0x440000
    lea rcx,[rel amplo_plano]
    push rbp
    mov rbp,rsp
    and rsp,-16
    call amplo_planejar
    mov rsp,rbp
    pop rbp
    test eax,eax
    jnz falha64
    ; Plano válido garante PHDRs válidos e PT_DYNAMIC único.
    lea rbx,[rel pie_mutavel]
    mov rcx,[rel amplo_plano+16]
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
    mov rcx,[rel amplo_plano+1256] ; tamanho PT_DYNAMIC arquivo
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
    add rdx,[rel amplo_plano+40]
    lea rbx,[rel amplo_plano+AMPLA_SEG]
    mov rcx,[rel amplo_plano+AMPLA_NSEG]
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
    lea r13,[rel pie_mutavel]
    add r13,rax
    mov r14,[r13+8]
    mov rax,0x100000006 ; GLOB_DAT com símbolo
    mov [r13+8],rax
    mov r12d,-7
    call amplo_reloc_rejeitar
    mov [r13+8],r14
    mov r14,[r13]
    lea rax,[rel pie_mutavel]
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
    lea rsi,[rel msg_reloc_neg]
    call texto64
    ret

amplo_reloc_rejeitar:
    lea rdi,[rel amplo_reloc]
    mov rax,0xabcdef9876543210
    mov ecx,259
    cld
    rep stosq
    lea rdi,[rel pie_mutavel]
    mov rsi,amplo_pie_fim-amplo_pie
    lea rdx,[rel amplo_plano]
    lea rcx,[rel amplo_reloc]
    push rbp
    mov rbp,rsp
    and rsp,-16
    call amplo_relocador
    mov rsp,rbp
    pop rbp
    cmp eax,r12d
    jne falha64
    lea rdi,[rel amplo_reloc]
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
    lea rbx,[rel amplo_frames]
    cmp qword [rbx+r12*8],0
    jne amplo_falha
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
.fim:
    ret


; Verifica PT_INTERP do fixture e planeja o interpretador próprio independente.
amplo_planejar_interp:
    cmp qword [rel amplo_plano+56],caminho_interp_fim-caminho_interp
    jne falha64
    mov rsi,[rel amplo_origem]
    add rsi,[rel amplo_plano+48]
    lea rdi,[rel caminho_interp]
    mov ecx,caminho_interp_fim-caminho_interp
    cld
    repe cmpsb
    jne falha64
    cmp qword [rel amplo_plano+64],0
    je falha64
    cmp qword [rel amplo_plano+88],0
    jne falha64
    ; RELRO main será reduzido pelo interpretador, apenas em intervalo validado.
    cmp qword [rel amplo_plano+112],0
    je falha64
    mov rax,[rel amplo_plano+104]
    mov rdx,rax
    and rdx,-4096
    add rax,[rel amplo_plano+112]
    test eax,4095
    jnz falha64
    sub rax,rdx
    cmp rax,4096 ; fixture possui uma pagina RELRO, guardada integralmente
    jne falha64
    lea rdi,[rel amplo_interp]
    mov rsi,amplo_interp_fim-amplo_interp
    mov edx,0x500000
    lea rcx,[rel amplo_plano_interp]
    push rbp
    mov rbp,rsp
    and rsp,-16
    call amplo_planejar
    mov rsp,rbp
    pop rbp
    test eax,eax
    jnz falha64
    cmp qword [rel amplo_plano_interp+56],0
    jne falha64
    cmp qword [rel amplo_plano_interp+88],0
    jne falha64
    cmp qword [rel amplo_plano_interp+112],0
    je falha64
    mov rax,[rel amplo_plano_interp+104]
    add rax,[rel amplo_plano_interp+112]
    test eax,4095
    jnz falha64
    ; Interpretador freestanding não pode precisar de interp/NEEDED/RELA/PLT.
    lea rbx,[rel amplo_interp]
    mov rax,[rbx+32]
    add rax,rbx
    mov rcx,[rel amplo_plano_interp+16]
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

section .rodata
msg_reloc_neg db "FURYA64: 4 RELOCACOES INVALIDAS REJEITADAS NO GUEST SEM PUBLICAR PLANO OK",10,0
caminho_interp db CAMINHO_INTERP64,0
caminho_interp_fim:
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
msg_runtime_amplo db "FURYA64: ABI LINUX 55 CHAMADAS E AUXV NA VM MULTIPAGINA OK",10,0
msg_amplo db "FURYA64: ELF64 TRES PT_LOAD MULTIPAGINA E RECURSOS LIBERADOS OK",10,0
section .data align=8
modo_amplo dq 0
amplo_passo dq 0
linux_falta_vetor dq 0
linux_falta_erro dq 0
linux_falta_endereco dq 0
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
amplo_pt dq 0
section .bss align=8
amplo_plano: resb 1272
amplo_plano_interp: resb 1272
amplo_snapshot: resq 512
amplo_reloc: resb 2072
amplo_frames: resq 512
pie_mutavel: resb amplo_pie_fim-amplo_pie
