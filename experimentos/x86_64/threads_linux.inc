; Escalonador cooperativo de duas threads no mesmo CR3.
; Perfis explícitos de laboratório; sem fork, sinais ou pthread completo.
%define T_FRAME 0
%define T_RSP 104
%define T_RBP 112
%define T_RET 120
%define T_FS 128
%define T_INF 136
%define T_SUP 144
%define T_CTID 152
%define T_FX 160
%define T_TRACE 672
%define T_SIZE 688
%define CLONE_BASE64 0x10f00 ; VM, FS, FILES, SIGHAND, THREAD
%define CLONE_TLS64 0x80000
%define THREAD_STACK64 8192

section .text
bits 64
thread_iniciar:
    mov byte [rel thread_modo],0
    mov byte [rel thread_atual],0
    mov byte [rel thread_ativo],0
    mov byte [rel thread_concluiu],0
    mov qword [rel thread_trocas],0
    mov qword [rel thread_status],0
    mov qword [rel thread_criados],0
    mov qword [rel thread_tid_filho],0
    mov qword [rel thread_wait_addr],0
    mov qword [rel thread_wait_addr+8],0
    mov qword [rel thread_wait_flags],0
    mov qword [rel thread_waits],0
    mov qword [rel thread_wakes],0
    mov qword [rel thread_auto_wakes],0
    mov qword [rel thread_guard_inf],0
    mov qword [rel thread_guard_sup],0
    lea rdi,[rel thread_ctx]
    xor eax,eax
    mov ecx,T_SIZE*2/8
    cld
    rep stosq
    ret

thread_tid:
    mov rax,[rel linux_pid]
    cmp byte [rel thread_modo],0
    je .fim
    cmp byte [rel thread_atual],1
    jne .fim
    mov rax,[rel thread_tid_filho]
.fim:
    ret

; Linux AMD64 clone(flags,child_stack,ptid,ctid,tls).
; A pilha filha é RW de duas páginas da imagem, já mapeada e fora
; da pilha principal. Não aceitamos memória mmap mutável neste marco.
thread_clone:
    cmp qword [rel modo_amplo],1
    jne .nao_suportado
    cmp byte [rel thread_modo],1
    jne .nao_suportado
    cmp byte [rel thread_atual],0
    jne .ocupado
    cmp byte [rel thread_ativo],0
    jne .ocupado
    cmp qword [rel thread_criados],64
    jae .ocupado
    cmp qword [rel thread_wait_addr],0
    jne .ocupado
    cmp qword [rel thread_wait_addr+8],0
    jne .ocupado
    cmp rdi,CLONE_BASE64|CLONE_TLS64
    jne .invalido
    test rdx,rdx
    jnz .invalido
    test r10,r10
    jnz .invalido
    mov r12,rsi ; topo filho
    mov r13,r8 ; TLS próprio
    test r12,15
    jnz .invalido
    cmp r12,U_CODIGO+THREAD_STACK64
    jb .efault
    cmp r12,[rel linux_brk_base]
    ja .efault
    cmp r12,[rel linux_stack_inf]
    ja .efault
    lea rdi,[r12-THREAD_STACK64]
    mov esi,THREAD_STACK64
    mov edx,7
    call linux_validar_buffer
    jc .efault
    cmp r13,U_CODIGO
    jb .efault
    lea rax,[r13+8]
    cmp rax,r13
    jb .efault
    cmp rax,[rel linux_brk_base]
    ja .efault
    mov rdi,r13
    mov esi,8
    mov edx,7
    call linux_validar_buffer
    jc .efault
    ; Publica o contexto somente após todos os parâmetros validados.
    lea rdi,[rel thread_ctx+T_SIZE]
    lea rsi,[rsp+8] ; frame de syscall, depois do endereço de retorno
    mov ecx,13
    cld
    rep movsq
    lea rbx,[rel thread_ctx+T_SIZE]
    mov [rbx+T_RSP],r12
    mov [rbx+T_RBP],rbp
    mov qword [rbx+T_RET],0
    mov [rbx+T_FS],r13
    lea rax,[r12-THREAD_STACK64]
    mov [rbx+T_INF],rax
    mov [rbx+T_SUP],r12
    mov qword [rbx+T_CTID],0
    fxsave64 [rbx+T_FX]
    mov qword [rbx+T_TRACE],-1 ; filho não sobrescreve retorno do clone pai
    mov byte [rel thread_ativo],1
    mov rax,[rel linux_pid]
    add rax,0x100
    add rax,[rel thread_criados]
    mov [rel thread_tid_filho],rax
    inc qword [rel thread_criados]
    ret
.nao_suportado:
    mov rax,-38
    ret
.ocupado:
    mov rax,-11
    ret
.invalido:
    mov rax,-22
    ret
.efault:
    mov rax,-14
    ret

; clone3(struct clone_args*,64/80/88), stack variável até 512 KiB e guard.
thread_clone3:
    cmp qword [rel modo_amplo],1
    jne .nao_suportado
    cmp byte [rel thread_modo],2
    jne .nao_suportado
    cmp byte [rel thread_atual],0
    jne .ocupado
    cmp byte [rel thread_ativo],0
    jne .ocupado
    cmp qword [rel thread_criados],64
    jae .ocupado
    cmp qword [rel thread_wait_addr],0
    jne .ocupado
    cmp qword [rel thread_wait_addr+8],0
    jne .ocupado
    cmp rsi,64
    je .tamanho
    cmp rsi,80
    je .tamanho
    cmp rsi,88
    jne .invalido
.tamanho:
    mov r15,rsi
    mov r12,rdi
    mov edx,5
    call linux_validar_buffer
    jc .efault
    cmp qword [r12],0x3d0f00
    jne .invalido
    ; pidfd é ignorado sem CLONE_PIDFD (a glibc fornece um ponteiro).
    cmp qword [r12+32],0
    jne .invalido
    cmp r15,64
    je .campos_prontos
    cmp qword [r12+64],0
    jne .invalido
    cmp qword [r12+72],0
    jne .invalido
    cmp r15,80
    je .campos_prontos
    cmp qword [r12+80],0
    jne .invalido
.campos_prontos:
    mov rcx,[r12+48]
    cmp rcx,THREAD_STACK64
    jb .invalido
    cmp rcx,0x80000
    ja .invalido
    mov r14,[r12+40] ; menor endereço de stack
    mov r13,[r12+56] ; FS
    mov r15,[r12+24] ; parent_tid
    mov r9,[r12+16] ; child_tid
    test r14,4095
    jnz .invalido
    lea r12,[r14+rcx]
    test r12,15
    jnz .invalido
    cmp r12,r14
    jb .efault
    mov rax,[rel linux_mmap_base]
    cmp r14,rax
    jb .efault
    mov rcx,[rel linux_mmap_paginas]
    shl rcx,12
    add rax,rcx
    cmp r12,rax
    ja .efault
    ; A glibc pode incluir o guard no início da faixa clone3.
    mov rax,r14
    mov r11,[rel linux_pd_ativo]
    call linux_pte_buscar
    test rax,rax
    jz .efault
    cmp qword [rax],0
    jne .guard_anterior
    add r14,4096
.guard_anterior:
    mov rax,[rel linux_mmap_base]
    add rax,4096
    cmp r14,rax
    jb .efault
    mov rax,r12
    sub rax,r14
    jc .efault
    cmp rax,THREAD_STACK64
    jb .efault
    ; Guard deve estar reservado no pool e ter PTE não presente.
    lea rax,[r14-4096]
    mov rdx,rax
    sub rdx,[rel linux_mmap_base]
    shr rdx,12
    lea rbx,[rel mmap_grupos]
    mov r8,[rbx+rdx*8]
    test r8,r8
    jz .efault
    ; Guard precisa iniciar uma alocação, sem incluir outro mmap adjacente.
    test rdx,rdx
    jz .grupo_inicio
    cmp [rbx+rdx*8-8],r8
    je .efault
.grupo_inicio:
    mov rcx,rdx
.grupo_fim:
    inc rcx
    cmp rcx,[rel linux_mmap_paginas]
    jae .grupo_pronto
    cmp [rbx+rcx*8],r8
    je .grupo_fim
.grupo_pronto:
    mov r10,rcx
    shl r10,12
    add r10,[rel linux_mmap_base] ; fim exato do grupo mmap
    cmp r12,r10
    ja .efault
    mov r11,[rel linux_pd_ativo]
    call linux_pte_buscar
    test rax,rax
    jz .efault
    cmp qword [rax],0
    jne .efault
    mov rdi,r14
    mov rsi,r12
    sub rsi,r14
    mov edx,7
    call linux_validar_buffer
    jc .efault
    ; TID e TLS só podem estar na imagem estática ou no grupo mmap protegido.
    mov rdi,r13
    mov esi,8
    call thread_ptr_protegido
    jc .efault
    test r15,3
    jnz .invalido
    test r9,3
    jnz .invalido
    mov rdi,r15
    mov esi,4
    call thread_ptr_protegido
    jc .efault
    mov rdi,r9
    mov esi,4
    call thread_ptr_protegido
    jc .efault
    ; Tudo validado: contexto, área em uso e parent_tid publicados.
    lea rdi,[rel thread_ctx+T_SIZE]
    lea rsi,[rsp+8]
    mov ecx,13
    cld
    rep movsq
    lea rbx,[rel thread_ctx+T_SIZE]
    mov [rbx+T_RSP],r12
    mov [rbx+T_RBP],rbp
    mov qword [rbx+T_RET],0
    mov [rbx+T_FS],r13
    mov [rbx+T_INF],r14
    mov [rbx+T_SUP],r12
    mov [rbx+T_CTID],r9
    fxsave64 [rbx+T_FX]
    mov qword [rbx+T_TRACE],-1
    lea rax,[r14-4096]
    mov [rel thread_guard_inf],rax
    mov [rel thread_guard_sup],r10
    mov rax,[rel linux_pid]
    add rax,0x100
    add rax,[rel thread_criados]
    mov [rel thread_tid_filho],rax
    inc qword [rel thread_criados]
    mov [r15],eax
    mov byte [rel thread_ativo],1
    ret
.nao_suportado:
    mov rax,-38
    ret
.ocupado:
    mov rax,-11
    ret
.invalido:
    mov rax,-22
    ret
.efault:
    mov rax,-14
    ret

; RDI ptr, RSI len; R14/R10 limites grupo protegido. Retorna CF.
thread_ptr_protegido:
    cmp rdi,U_CODIGO
    jb .erro
    mov rax,rdi
    add rax,rsi
    jc .erro
    cmp rax,[rel linux_brk_base]
    jbe .validar
    cmp rdi,r14
    jb .erro
    cmp rax,r10
    ja .erro
.validar:
    mov edx,7
    jmp linux_validar_buffer
.erro:
    stc
    ret

; RDI endereço, RSI tamanho originais; CF=1 sobrepõe área de thread viva.
; Não modifica argumentos; aritmética inválida será recusada pelo chamador.
thread_mem_proteger:
    cmp byte [rel thread_ativo],1
    jne .livre
    cmp qword [rel thread_guard_inf],0
    je .livre
    test rsi,rsi
    jz .livre
    push rax
    mov rax,rsi
    add rax,4095
    jc .pop_livre
    and rax,-4096
    add rax,rdi
    jc .pop_livre
    cmp rax,[rel thread_guard_inf]
    jbe .pop_livre
    cmp rdi,[rel thread_guard_sup]
    jae .pop_livre
    pop rax
    stc
    ret
.pop_livre:
    pop rax
.livre:
    clc
    ret

; Entrada por JMP com RSP apontando ao frame de 13 GPRs.
; O estado SYSRET/IRET, pilha, RBP, FS, FPU e clear_child_tid são privados.
thread_yield:
    cmp byte [rel thread_modo],0
    je .sem_troca
    cmp byte [rel thread_ativo],1
    jne .sem_troca
    movzx eax,byte [rel thread_atual]
    xor eax,1
    lea rbx,[rel thread_wait_addr]
    cmp qword [rbx+rax*8],0
    jne .sem_troca
    jmp thread_salvar
.sem_troca:
    xor eax,eax
    jmp linux_syscall.retorno

thread_salvar:
    lea rbx,[rel thread_ctx]
    cmp byte [rel thread_atual],0
    je .salvar
    add rbx,T_SIZE
.salvar:
    mov rdi,rbx
    mov rsi,rsp
    mov ecx,13
    cld
    rep movsq
    mov rax,[rel linux_rsp]
    mov [rbx+T_RSP],rax
    mov [rbx+T_RBP],rbp
    mov qword [rbx+T_RET],0
    mov ecx,0xc0000100
    rdmsr
    shl rdx,32
    or rax,rdx
    mov [rbx+T_FS],rax
    mov rax,[rel linux_stack_inf]
    mov [rbx+T_INF],rax
    mov rax,[rel linux_stack_sup]
    mov [rbx+T_SUP],rax
    mov rax,[rel linux_child_tid]
    mov [rbx+T_CTID],rax
    fxsave64 [rbx+T_FX]
%ifdef ARQUIVO_GLIBC64
    mov rax,[rel linux_trace_atual]
    mov [rbx+T_TRACE],rax
%endif
    xor byte [rel thread_atual],1
    jmp thread_restaurar

; FUTEX_WAIT=0, FUTEX_WAKE=1, PRIVATE_FLAG=128.
; A operação ocorre em kernel sem preempção: comparar e enfileirar é atômico
; em relação às duas threads. Palavras RW na imagem ou no grupo protegido.
; WAIT_BITSET com máscara integral e sem prazo é WAIT. Sem PI/robust list.
thread_futex:
    cmp qword [rel modo_amplo],1
    jne .nao_suportado
    cmp byte [rel thread_modo],0
    je .nao_suportado
    mov r12,rdi
    mov r13d,esi
    mov r14d,edx
    mov r15,r10
    mov eax,r13d
    and eax,~384
    cmp eax,9 ; FUTEX_WAIT_BITSET (todos os bits, sem prazo)
    jne .sem_bitset
    cmp r9d,-1
    jne .nao_suportado
    and r13d,128
    jmp .op_pronta
.sem_bitset:
    test r13d,256
    jnz .nao_suportado
    cmp eax,1
    ja .nao_suportado
.op_pronta:
    test r12,3
    jnz .invalido
    cmp r12,U_CODIGO
    jb .efault
    lea rax,[r12+4]
    cmp rax,r12
    jb .efault
    cmp rax,[rel linux_brk_base]
    jbe .futex_ptr
    cmp byte [rel thread_ativo],1
    jne .efault
    mov rdx,[rel thread_guard_inf]
    test rdx,rdx
    jz .efault
    add rdx,4096
    cmp r12,rdx
    jb .efault
    cmp rax,[rel thread_guard_sup]
    ja .efault
.futex_ptr:
    mov rdi,r12
    mov esi,4
    mov edx,7
    call linux_validar_buffer
    jc .efault
    test r13d,1
    jnz .acordar
    test r15,r15
    jnz .nao_suportado
    cmp [r12],r14d
    jne .novamente
    cmp byte [rel thread_ativo],1
    jne .sem_outro
    movzx eax,byte [rel thread_atual]
    mov edx,eax
    xor edx,1
    lea rbx,[rel thread_wait_addr]
    cmp qword [rbx+rdx*8],0
    jne .sem_outro
    cmp qword [rbx+rax*8],0
    jne falha64
    mov [rbx+rax*8],r12
    lea rbx,[rel thread_wait_flags]
    mov [rbx+rax*4],r13d
    inc qword [rel thread_waits]
    ; Nenhum retorno até a outra thread executar WAKE ou clear_child_tid.
    jmp thread_salvar
.acordar:
    test r14d,r14d
    js .invalido
    jz .zero
    cmp byte [rel thread_ativo],1
    jne .zero
    movzx eax,byte [rel thread_atual]
    xor eax,1
    lea rbx,[rel thread_wait_addr]
    cmp [rbx+rax*8],r12
    jne .zero
    lea rdx,[rel thread_wait_flags]
    and r13d,128
    cmp [rdx+rax*4],r13d
    jne .zero
    mov qword [rbx+rax*8],0
    mov dword [rdx+rax*4],0
    inc qword [rel thread_wakes]
    mov eax,1
    jmp linux_syscall.retorno
.zero:
    xor eax,eax
    jmp linux_syscall.retorno
.invalido:
    mov rax,-22
    jmp linux_syscall.retorno
.efault:
    mov rax,-14
    jmp linux_syscall.retorno
.novamente:
    mov rax,-11
    jmp linux_syscall.retorno
.sem_outro:
    ; Limite explícito da prova: não dormir sem thread capaz de despertar.
    mov rax,-35
    jmp linux_syscall.retorno
.nao_suportado:
    mov rax,-38
    jmp linux_syscall.retorno

; Somente exit(60) da thread filha. A saída de grupo encerra o processo.
thread_sair:
    mov edi,edi
    or [rel thread_status],rdi
    mov r12,[rel linux_child_tid]
    call linux_tid_limpar
    cmp qword [rel thread_wait_addr],0
    je .pai_pronto
    cmp [rel thread_wait_addr],r12
    jne .pai_sem_despertador
    cmp dword [rel thread_wait_flags],0
    jne .pai_sem_despertador
    ; clear_child_tid zera a palavra e desperta um waiter compartilhado.
    cmp dword [r12],0
    jne falha64
    mov qword [rel thread_wait_addr],0
    mov dword [rel thread_wait_flags],0
    inc qword [rel thread_auto_wakes]
    jmp .pai_pronto
.pai_sem_despertador:
    ; Não inventa um wake bem-sucedido quando o único par terminou.
    mov qword [rel thread_wait_addr],0
    mov dword [rel thread_wait_flags],0
    mov qword [rel thread_ctx+T_RET],-35
.pai_pronto:
    mov byte [rel thread_ativo],0
    mov byte [rel thread_atual],0
    inc byte [rel thread_concluiu]
    mov qword [rel thread_guard_inf],0
    mov qword [rel thread_guard_sup],0
    mov qword [rel thread_tid_filho],0
    ; Apaga frame, TLS e imagem FPU da filha encerrada antes de reutilizar.
    lea rdi,[rel thread_ctx+T_SIZE]
    xor eax,eax
    mov ecx,T_SIZE/8
    cld
    rep stosq
    jmp thread_restaurar

thread_restaurar:
    inc qword [rel thread_trocas]
    lea rbx,[rel thread_ctx]
    cmp byte [rel thread_atual],0
    je .restaurar
    add rbx,T_SIZE
.restaurar:
    mov rsi,rbx
    mov rdi,rsp
    mov ecx,13
    cld
    rep movsq
    mov rax,[rbx+T_RSP]
    mov [rel linux_rsp],rax
    mov rbp,[rbx+T_RBP]
    mov rax,[rbx+T_INF]
    mov [rel linux_stack_inf],rax
    mov rax,[rbx+T_SUP]
    mov [rel linux_stack_sup],rax
    mov rax,[rbx+T_CTID]
    mov [rel linux_child_tid],rax
    mov rax,[rbx+T_FS]
    mov rdx,rax
    shr rdx,32
    mov ecx,0xc0000100
    wrmsr
    fxrstor64 [rbx+T_FX]
%ifdef ARQUIVO_GLIBC64
    mov rax,[rbx+T_TRACE]
    mov [rel linux_trace_atual],rax
%endif
    mov rax,[rbx+T_RET]
    jmp linux_syscall.retorno

section .bss align=16
alignb 16
thread_ctx: resb T_SIZE*2
thread_modo: resb 1
thread_atual: resb 1
thread_ativo: resb 1
thread_concluiu: resb 1
alignb 8
thread_trocas: resq 1
thread_status: resq 1
thread_criados: resq 1
thread_tid_filho: resq 1
thread_wait_addr: resq 2
thread_wait_flags: resd 2
thread_waits: resq 1
thread_wakes: resq 1
thread_auto_wakes: resq 1
thread_guard_inf: resq 1
thread_guard_sup: resq 1
