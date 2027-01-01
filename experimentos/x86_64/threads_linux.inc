; Escalonador de quatro slots no mesmo CR3; preempção experimental opt-in.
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
%define T_KIND 680 ; 0 syscall/clone; 1 IRQ interrompeu execução de usuário
%define T_IRQ_RIP 688
%define T_IRQ_FLAGS 696
%define T_SIZE 704
%define CLONE_BASE64 0x10f00 ; VM, FS, FILES, SIGHAND, THREAD
%define CLONE_TLS64 0x80000
%define THREAD_STACK64 8192
%define THREAD_MAX 4

section .text
bits 64
thread_iniciar:
    mov byte [rel thread_modo],0
    mov byte [rel thread_preemptivo],0
    mov qword [rel thread_preemptions],0
    mov qword [rel thread_preempt_mask],0
    mov byte [rel thread_limite],1
    mov byte [rel thread_atual],0
    mov byte [rel thread_ativo],0
    mov byte [rel thread_concluiu],0
    mov byte [rel thread_novo_slot],0
    mov byte [rel thread_destino],0
    mov qword [rel thread_trocas],0
    mov qword [rel thread_status],0
    mov qword [rel thread_criados],0
    mov qword [rel thread_waits],0
    mov qword [rel thread_wakes],0
    mov qword [rel thread_auto_wakes],0
    mov qword [rel thread_timeouts],0
    mov qword [rel thread_sleeps],0
    mov qword [rel thread_sleep_wakes],0
    lea rdi,[rel thread_ctx]
    xor eax,eax
    mov ecx,T_SIZE*THREAD_MAX/8
    cld
    rep stosq
    lea rdi,[rel thread_tids]
    mov ecx,(thread_slots_fim-thread_tids)/8
    rep stosq
    mov byte [rel thread_slots],1 ; thread principal
    ret

thread_tid:
    mov rax,[rel linux_pid]
    cmp byte [rel thread_modo],0
    je .fim
    movzx ecx,byte [rel thread_atual]
    test ecx,ecx
    jz .fim
    lea rbx,[rel thread_tids]
    mov rax,[rbx+rcx*8]
.fim:
    ret

; Reserva lógica de índice sem publicar contexto; validação ainda pode falhar.
thread_reservar_slot:
    mov al,[rel thread_ativo]
    cmp al,[rel thread_limite]
    jae .sem
    cmp qword [rel thread_criados],64
    jae .sem
    lea rbx,[rel thread_slots]
    mov eax,1
.buscar:
    cmp byte [rbx+rax],0
    je .encontrou
    inc eax
    cmp eax,THREAD_MAX
    jb .buscar
.sem:
    xor eax,eax
    ret
.encontrou:
    mov [rel thread_novo_slot],al
    ret

thread_publicar:
    movzx ecx,byte [rel thread_novo_slot]
    lea r8,[rel sinais_mascaras]
    cmp qword [r8+rcx*8],0
    jne falha64
    movzx edx,byte [rel thread_atual]
    mov rdx,[r8+rdx*8]
    mov [r8+rcx*8],rdx ; clone herda a máscara da thread criadora
    lea rdx,[rel thread_slots]
    mov byte [rdx+rcx],1
    inc byte [rel thread_ativo]
    mov rax,[rel linux_pid]
    add rax,0x100
    add rax,[rel thread_criados]
    lea rdx,[rel thread_tids]
    mov [rdx+rcx*8],rax
    inc qword [rel thread_criados]
    ret

; Round-robin: escolhe próximo slot ativo sem futex bloqueado.
; Retorna índice em EAX ou -1; não modifica parâmetros em R12..R15.
thread_buscar_runnable:
    call thread_expirar
    movzx eax,byte [rel thread_atual]
    mov ecx,THREAD_MAX-1
.loop:
    inc eax
    and eax,THREAD_MAX-1
    lea rbx,[rel thread_slots]
    cmp byte [rbx+rax],1
    jne .proximo
    lea rbx,[rel thread_wait_addr]
    cmp qword [rbx+rax*8],0
    je .fim
.proximo:
    loop .loop
    mov eax,-1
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
    call thread_reservar_slot
    test eax,eax
    jz .ocupado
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
    movzx eax,byte [rel thread_novo_slot]
    imul rax,T_SIZE
    lea rbx,[rel thread_ctx]
    add rbx,rax
    mov rdi,rbx
    lea rsi,[rsp+8] ; frame de syscall, depois do endereço de retorno
    mov ecx,13
    cld
    rep movsq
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
    call thread_publicar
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
    call thread_reservar_slot
    test eax,eax
    jz .ocupado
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
    lea rdi,[r14-4096]
    mov rsi,r10
    sub rsi,rdi
    call thread_mem_proteger
    jc .ocupado
    movzx eax,byte [rel thread_novo_slot]
    imul rax,T_SIZE
    lea rbx,[rel thread_ctx]
    add rbx,rax
    mov rdi,rbx
    lea rsi,[rsp+8]
    mov ecx,13
    cld
    rep movsq
    mov [rbx+T_RSP],r12
    mov [rbx+T_RBP],rbp
    mov qword [rbx+T_RET],0
    mov [rbx+T_FS],r13
    mov [rbx+T_INF],r14
    mov [rbx+T_SUP],r12
    mov [rbx+T_CTID],r9
    fxsave64 [rbx+T_FX]
    mov qword [rbx+T_TRACE],-1
    movzx ecx,byte [rel thread_novo_slot]
    lea rax,[r14-4096]
    lea rbx,[rel thread_guard_inf]
    mov [rbx+rcx*8],rax
    lea rbx,[rel thread_guard_sup]
    mov [rbx+rcx*8],r10
    call thread_publicar
    mov [r15],eax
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
    cmp byte [rel thread_ativo],0
    je .livre
    test rsi,rsi
    jz .livre
    push rax
    push rbx
    push rcx
    mov rax,rsi
    add rax,4095
    jc .pop_livre
    and rax,-4096
    add rax,rdi
    jc .pop_livre
    mov ecx,1
.varrer:
    lea rbx,[rel thread_guard_inf]
    cmp qword [rbx+rcx*8],0
    je .proximo
    cmp rax,[rbx+rcx*8]
    jbe .proximo
    lea rbx,[rel thread_guard_sup]
    cmp rdi,[rbx+rcx*8]
    jae .proximo
    pop rcx
    pop rbx
    pop rax
    stc
    ret
.proximo:
    inc ecx
    cmp ecx,THREAD_MAX
    jb .varrer
.pop_livre:
    pop rcx
    pop rbx
    pop rax
.livre:
    clc
    ret

; Entrada por JMP com RSP apontando ao frame de 13 GPRs.
; O estado SYSRET/IRET, pilha, RBP, FS, FPU e clear_child_tid são privados.
thread_yield:
    cmp byte [rel thread_modo],0
    je .sem_troca
    call thread_buscar_runnable
    test eax,eax
    js .sem_troca
    mov [rel thread_destino],al
    jmp thread_salvar
.sem_troca:
    xor eax,eax
    jmp linux_syscall.retorno

thread_salvar:
    movzx eax,byte [rel thread_atual]
    imul rax,T_SIZE
    lea rbx,[rel thread_ctx]
    add rbx,rax
    mov rdi,rbx
    mov rsi,rsp
    mov ecx,13
    cld
    rep movsq
    mov rax,[rel linux_rsp]
    mov [rbx+T_RSP],rax
    mov [rbx+T_RBP],rbp
    mov qword [rbx+T_RET],0
    mov qword [rbx+T_KIND],0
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
    mov al,[rel thread_destino]
    cmp al,0xff
    je thread_aguardar_temporizador
    mov [rel thread_atual],al
    jmp thread_restaurar

%ifdef PREEMPT_LOCAL64
; IRQ0 de CPL3, após EOI, quadro de hardware SS,RSP,RFLAGS,CS,RIP.
; Não preempta kernel, não usa a pilha de usuário, não confunde RCX/R11
; reais com RIP/RFLAGS artificiais do frame SYSCALL.
thread_irq_preempt:
    push rax
    push rbp
    push rcx
    push r11
    push rdi
    push rsi
    push rdx
    push r8
    push r9
    push r10
    push rbx
    push r12
    push r13
    push r14
    push r15
    cld
    call thread_buscar_runnable
    test eax,eax
    js .sem_troca
    mov [rel thread_destino],al
    movzx eax,byte [rel thread_atual]
    bts qword [rel thread_preempt_mask],rax
    inc qword [rel thread_preemptions]
    imul rax,T_SIZE
    lea rbx,[rel thread_ctx]
    add rbx,rax
    mov rdi,rbx
    mov rsi,rsp
    mov ecx,13
    rep movsq
    mov rax,[rsp+104] ; RBP
    mov [rbx+T_RBP],rax
    mov rax,[rsp+112] ; RAX
    mov [rbx+T_RET],rax
    mov rax,[rsp+120] ; RIP
    mov [rbx+T_IRQ_RIP],rax
    cmp qword [rsp+128],U_CS
    jne falha64
    mov rax,[rsp+136] ; RFLAGS
    mov [rbx+T_IRQ_FLAGS],rax
    mov rax,[rsp+144] ; RSP
    mov [rbx+T_RSP],rax
    cmp qword [rsp+152],U_SS
    jne falha64
    mov qword [rbx+T_KIND],1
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
    mov qword [rbx+T_TRACE],-1
    mov al,[rel thread_destino]
    mov [rel thread_atual],al
    lea rsp,[rel pilha_irq_topo-104] ; destino SYSCALL comum ou IRQ
    jmp thread_restaurar
.sem_troca:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pop r10
    pop r9
    pop r8
    pop rdx
    pop rsi
    pop rdi
    pop r11
    pop rcx
    pop rbp
    pop rax
    iretq
%endif

; Calcula deadline em ticks PIT de 10 ms. RDI timespec usuário.
; tipo 0 relativo, 1 absoluto monotônico, 2 absoluto realtime. Até 10 s
; de horizonte no laboratório. CF=1 com errno quando inválido.
thread_timeout_converter:
    mov esi,16
    mov edx,5
    call linux_validar_buffer
    jc .efault
    mov r8,[rdi]
    mov rdx,[rdi+8]
    test r8,r8
    js .invalido
    cmp rdx,1000000000
    jae .invalido
    mov rax,rdx
    add rax,9999999
    xor edx,edx
    mov ecx,10000000
    div rcx
    cmp byte [rel thread_timeout_tipo],0
    jne .absoluto
    cmp r8,10
    ja .invalido
    imul r8,100
    add rax,r8
    cmp rax,1000
    ja .invalido
    test rax,rax
    jz .relativo_zero
    inc rax ; não expira cedo se tick atual estiver prestes a ocorrer
.relativo_zero:
    add rax,[rel ticks64]
    jc .invalido
    clc
    ret
.absoluto:
    cmp byte [rel thread_timeout_tipo],2
    jne .monotono
    cmp qword [rel rtc_disponivel],1
    jne .sem_rtc
    cmp r8,[rel rtc_epoch]
    jb .expirado
    sub r8,[rel rtc_epoch]
.monotono:
    cmp r8,0x10000000
    ja .invalido
    imul r8,100
    add rax,r8
    cmp rax,[rel ticks64]
    jbe .ok
    mov rdx,rax
    sub rdx,[rel ticks64]
    cmp rdx,1000
    ja .invalido
.ok:
    clc
    ret
.expirado:
    xor eax,eax
    clc
    ret
.sem_rtc:
    mov rax,-5
    stc
    ret
.efault:
    mov rax,-14
    stc
    ret
.invalido:
    mov rax,-22
    stc
    ret

; Expira somente uma espera realmente enfileirada e seu contexto salvo.
thread_expirar:
    mov rax,[rel ticks64]
    xor ecx,ecx
.loop:
    lea rbx,[rel thread_deadline]
    mov rdx,[rbx+rcx*8]
    test rdx,rdx
    jz .proximo
    cmp rax,rdx
    jb .proximo
    mov qword [rbx+rcx*8],0
    lea rbx,[rel thread_wait_addr]
    mov r9,[rbx+rcx*8]
    mov qword [rbx+rcx*8],0
    lea rbx,[rel thread_wait_flags]
    mov dword [rbx+rcx*4],0
    imul rdx,rcx,T_SIZE
    lea rbx,[rel thread_ctx]
    cmp r9,-1 ; sleep não é endereço de futex e retorna sucesso no prazo
    je .sleep
    mov qword [rbx+rdx+T_RET],-110
    inc qword [rel thread_timeouts]
    jmp .proximo
.sleep:
    mov qword [rbx+rdx+T_RET],0
    inc qword [rel thread_sleep_wakes]
.proximo:
    inc ecx
    cmp ecx,THREAD_MAX
    jb .loop
    ret

thread_ha_prazo:
    xor eax,eax
    lea rbx,[rel thread_deadline]
    xor ecx,ecx
.loop:
    cmp qword [rbx+rcx*8],0
    jne .sim
    inc ecx
    cmp ecx,THREAD_MAX
    jb .loop
    ret
.sim:
    mov eax,1
    ret

; Nenhuma thread pronta: o PIT acorda o kernel até que o prazo de uma
; espera expire. Não conta como troca se o mesmo contexto voltar.
thread_aguardar_temporizador:
    cli
    call thread_expirar
    movzx eax,byte [rel thread_atual]
    lea rbx,[rel thread_slots]
    cmp byte [rbx+rax],1
    jne .outro
    lea rbx,[rel thread_wait_addr]
    cmp qword [rbx+rax*8],0
    je thread_restaurar_mesmo
.outro:
    call thread_buscar_runnable
    test eax,eax
    jns .destino
    call thread_ha_prazo
    test eax,eax
    jz falha64 ; prazos só desaparecem quando uma thread fica pronta
    sti
    hlt
    jmp thread_aguardar_temporizador
.destino:
    mov [rel thread_atual],al
    jmp thread_restaurar

 ; nanosleep(req,rem), relativo; mantém despacho legacy fora dos perfis.
thread_nanosleep:
    mov r12,rsi
    mov byte [rel thread_timeout_tipo],0
    jmp thread_sleep_comum

; clock_nanosleep(clockid,flags,req,rem) AMD64, REL/TIMER_ABSTIME.
thread_clock_nanosleep:
    cmp edi,0 ; CLOCK_REALTIME
    je .clock_ok
    cmp edi,1 ; CLOCK_MONOTONIC
    jne thread_sleep_invalido
.clock_ok:
    cmp esi,1
    ja thread_sleep_invalido
    mov r12,r10
    mov byte [rel thread_timeout_tipo],0
    test esi,esi
    jz .converter
    xor r12d,r12d ; rem ignorado no modo absoluto
    mov byte [rel thread_timeout_tipo],1
    test edi,edi
    jnz .converter
    mov byte [rel thread_timeout_tipo],2
.converter:
    mov rdi,rdx

thread_sleep_comum:
    call thread_timeout_converter
    jc linux_syscall.retorno
    mov r15,rax
    test r12,r12
    jz .prazo
    mov rdi,r12
    mov esi,16
    mov edx,7
    call linux_validar_buffer
    jc .efault
.prazo:
    cmp r15,[rel ticks64]
    jbe .ok
    cmp byte [rel thread_modo],0
    je .idle_legado
    call thread_buscar_runnable
    test eax,eax
    jns .destino
    mov eax,0xff
.destino:
    mov [rel thread_destino],al
    movzx eax,byte [rel thread_atual]
    lea rbx,[rel thread_wait_addr]
    cmp qword [rbx+rax*8],0
    jne falha64
    mov qword [rbx+rax*8],-1
    lea rbx,[rel thread_wait_flags]
    mov dword [rbx+rax*4],0
    lea rbx,[rel thread_deadline]
    mov [rbx+rax*8],r15
    inc qword [rel thread_sleeps]
    jmp thread_salvar
.idle_legado:
    cli
    cmp [rel ticks64],r15
    jae .ok
    sti
    hlt
    jmp .idle_legado
.ok:
    xor eax,eax
    jmp linux_syscall.retorno
.efault:
    mov rax,-14
    jmp linux_syscall.retorno
thread_sleep_invalido:
    mov rax,-22
    jmp linux_syscall.retorno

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
    mov byte [rel thread_timeout_tipo],0
    mov byte [rel thread_timeout_presente],0
    mov eax,r13d
    and eax,~384
    cmp eax,9 ; FUTEX_WAIT_BITSET, máscara integral
    jne .sem_bitset
    cmp r9d,-1
    jne .nao_suportado
    mov byte [rel thread_timeout_tipo],1
    test r13d,256
    jz .bitset_clock
    mov byte [rel thread_timeout_tipo],2
.bitset_clock:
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
    cmp r12,[rel amplo_pilha_inf]
    jb .outros_grupos
    cmp rax,[rel amplo_pilha_sup]
    jbe .futex_ptr
.outros_grupos:
    mov ecx,1
.varrer_guard:
    lea rbx,[rel thread_guard_inf]
    mov rdx,[rbx+rcx*8]
    test rdx,rdx
    jz .guard_proximo
    add rdx,4096
    cmp r12,rdx
    jb .guard_proximo
    lea rbx,[rel thread_guard_sup]
    cmp rax,[rbx+rcx*8]
    jbe .futex_ptr
.guard_proximo:
    inc ecx
    cmp ecx,THREAD_MAX
    jb .varrer_guard
    jmp .efault
.futex_ptr:
    mov rdi,r12
    mov esi,4
    mov edx,7
    call linux_validar_buffer
    jc .efault
    test r13d,1
    jnz .acordar
    test r15,r15
    jz .comparar
    mov rdi,r15
    call thread_timeout_converter
    jc linux_syscall.retorno
    mov r15,rax
    mov byte [rel thread_timeout_presente],1
.comparar:
    cmp [r12],r14d
    jne .novamente
    cmp byte [rel thread_timeout_presente],1
    jne .agendar
    cmp r15,[rel ticks64]
    jbe .timeout_imediato
.agendar:
    call thread_buscar_runnable
    test eax,eax
    jns .destino_pronto
    cmp byte [rel thread_timeout_presente],1
    je .dormir
    call thread_ha_prazo
    test eax,eax
    jz .sem_outro
.dormir:
    mov eax,0xff
.destino_pronto:
    mov [rel thread_destino],al
    movzx eax,byte [rel thread_atual]
    lea rbx,[rel thread_wait_addr]
    cmp qword [rbx+rax*8],0
    jne falha64
    mov [rbx+rax*8],r12
    lea rbx,[rel thread_wait_flags]
    mov [rbx+rax*4],r13d
    lea rbx,[rel thread_deadline]
    mov [rbx+rax*8],r15
    inc qword [rel thread_waits]
    ; Nenhum retorno até a outra thread executar WAKE ou clear_child_tid.
    jmp thread_salvar
.acordar:
    call thread_expirar
    test r14d,r14d
    js .invalido
    jz .zero
    and r13d,128
    xor eax,eax
    xor ecx,ecx
.wake_loop:
    lea rbx,[rel thread_wait_addr]
    cmp [rbx+rcx*8],r12
    jne .wake_proximo
    lea rdx,[rel thread_wait_flags]
    cmp [rdx+rcx*4],r13d
    jne .wake_proximo
    mov qword [rbx+rcx*8],0
    mov dword [rdx+rcx*4],0
    lea rdx,[rel thread_deadline]
    mov qword [rdx+rcx*8],0
    inc eax
    cmp eax,r14d
    jae .wake_fim
.wake_proximo:
    inc ecx
    cmp ecx,THREAD_MAX
    jb .wake_loop
.wake_fim:
    add [rel thread_wakes],rax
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
.timeout_imediato:
    inc qword [rel thread_timeouts]
    mov rax,-110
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
    movzx r13d,byte [rel thread_atual]
    call linux_tid_limpar
    call thread_expirar
    test r12,r12
    jz .encerrar
    xor ecx,ecx
.wake_child_tid:
    lea rbx,[rel thread_wait_addr]
    cmp [rbx+rcx*8],r12
    jne .wake_proximo
    lea rdx,[rel thread_wait_flags]
    cmp dword [rdx+rcx*4],0
    jne .wake_proximo
    ; Desperta um waiter compartilhado, como clear_child_tid real.
    cmp dword [r12],0
    jne falha64
    mov qword [rbx+rcx*8],0
    mov dword [rdx+rcx*4],0
    lea rdx,[rel thread_deadline]
    mov qword [rdx+rcx*8],0
    inc qword [rel thread_auto_wakes]
    jmp .encerrar
.wake_proximo:
    inc ecx
    cmp ecx,THREAD_MAX
    jb .wake_child_tid
.encerrar:
    lea rbx,[rel thread_slots]
    mov byte [rbx+r13],0
    lea rbx,[rel sinais_mascaras]
    mov qword [rbx+r13*8],0
    call sinais_slot_limpar
    dec byte [rel thread_ativo]
    inc byte [rel thread_concluiu]
    lea rbx,[rel thread_guard_inf]
    mov qword [rbx+r13*8],0
    lea rbx,[rel thread_guard_sup]
    mov qword [rbx+r13*8],0
    lea rbx,[rel thread_tids]
    mov qword [rbx+r13*8],0
    lea rbx,[rel thread_wait_addr]
    mov qword [rbx+r13*8],0
    lea rbx,[rel thread_wait_flags]
    mov dword [rbx+r13*4],0
    lea rbx,[rel thread_deadline]
    mov qword [rbx+r13*8],0
    imul rax,r13,T_SIZE
    lea rdi,[rel thread_ctx]
    add rdi,rax
    xor eax,eax
    mov ecx,T_SIZE/8
    cld
    rep stosq
    call thread_buscar_runnable
    test eax,eax
    jns .destino
    call thread_ha_prazo
    test eax,eax
    jnz thread_aguardar_temporizador
    ; Não inventa despertar bem-sucedido quando todos os pares bloquearam.
    xor eax,eax
.resgatar:
    lea rbx,[rel thread_slots]
    cmp byte [rbx+rax],1
    jne .resgate_proximo
    lea rbx,[rel thread_wait_addr]
    mov qword [rbx+rax*8],0
    lea rbx,[rel thread_wait_flags]
    mov dword [rbx+rax*4],0
    lea rbx,[rel thread_deadline]
    mov qword [rbx+rax*8],0
    imul rdx,rax,T_SIZE
    lea rbx,[rel thread_ctx]
    mov qword [rbx+rdx+T_RET],-35
    jmp .destino
.resgate_proximo:
    inc eax
    cmp eax,THREAD_MAX
    jb .resgatar
    jmp falha64
.destino:
    mov [rel thread_atual],al
    jmp thread_restaurar

thread_restaurar:
    inc qword [rel thread_trocas]
thread_restaurar_mesmo:
    movzx eax,byte [rel thread_atual]
    imul rax,T_SIZE
    lea rbx,[rel thread_ctx]
    add rbx,rax
%ifdef PREEMPT_LOCAL64
    cmp qword [rbx+T_KIND],1
    jne .quadro_pronto
    ; Frame de registradores + quadro IRET, todos antes do topo supervisor.
    lea rsp,[rel pilha_irq_topo-144]
    mov rax,[rbx+T_IRQ_RIP]
    mov [rsp+104],rax
    mov qword [rsp+112],U_CS
    mov rax,[rbx+T_IRQ_FLAGS]
    mov [rsp+120],rax
    mov rax,[rbx+T_RSP]
    mov [rsp+128],rax
    mov qword [rsp+136],U_SS
.quadro_pronto:
%endif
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
%ifdef PREEMPT_LOCAL64
    cmp qword [rbx+T_KIND],1
    je .iret_irq
%endif
    jmp linux_syscall.retorno
%ifdef PREEMPT_LOCAL64
.iret_irq:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pop r10
    pop r9
    pop r8
    pop rdx
    pop rsi
    pop rdi
    pop r11
    pop rcx
    iretq
%endif

section .bss align=16
alignb 16
thread_ctx: resb T_SIZE*THREAD_MAX
thread_modo: resb 1
thread_preemptivo: resb 1
thread_limite: resb 1
thread_atual: resb 1
thread_ativo: resb 1
thread_concluiu: resb 1
thread_novo_slot: resb 1
thread_destino: resb 1
thread_timeout_tipo: resb 1
thread_timeout_presente: resb 1
alignb 8
thread_trocas: resq 1
thread_preemptions: resq 1
thread_preempt_mask: resq 1
thread_status: resq 1
thread_criados: resq 1
thread_waits: resq 1
thread_wakes: resq 1
thread_auto_wakes: resq 1
thread_timeouts: resq 1
thread_sleeps: resq 1
thread_sleep_wakes: resq 1
thread_tids: resq THREAD_MAX
thread_wait_addr: resq THREAD_MAX
thread_wait_flags: resd THREAD_MAX
thread_deadline: resq THREAD_MAX
thread_guard_inf: resq THREAD_MAX
thread_guard_sup: resq THREAD_MAX
thread_slots: resb THREAD_MAX
alignb 8
thread_slots_fim:
