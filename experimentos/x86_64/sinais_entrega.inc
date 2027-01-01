; Subconjunto deliberadamente limitado de sinais de usuário AMD64.
; Ações clássicas (um argumento), SIG_IGN, envio ao próprio TID e
; pendência coalescida. Não implementa siginfo/ucontext/altstack.
%define SIG_ACAO_BYTES 32
%define SIG_RESTORER 0x04000000
%define SIG_RESTART 0x10000000
section .text
bits 64
sinal_indice:
    xor ecx,ecx
    cmp byte [rel thread_modo],0
    je .fim
    movzx ecx,byte [rel thread_atual]
.fim:
    ret

; RDI endereço, CF=1 se não for executável de usuário.
sinal_executavel:
    cmp rdi,U_CODIGO
    jb .erro
    cmp rdi,[rel linux_user_fim]
    jae .erro
    mov rax,rdi
    mov r11,[rel linux_pd_ativo]
    call linux_pte_buscar
    test rax,rax
    jz .erro
    mov rax,[rax]
    test rax,1
    jz .erro
    test rax,4
    jz .erro
    bt rax,63
    jc .erro
    clc
    ret
.erro:
    stc
    ret

; rt_sigaction(sig,act,oldact,8), estrutura kernel handler/flags/restorer/mask.
linux_sigaction:
    cmp r10,8
    jne .invalido
    mov r12d,edi
    dec r12d
    cmp r12d,63
    ja .invalido
    mov r13,rsi
    mov r14,rdx
    test r13,r13
    jz .validar_old
    cmp r12d,8
    je .invalido
    cmp r12d,18
    je .invalido
    mov rdi,r13
    mov esi,SIG_ACAO_BYTES
    mov edx,5
    call linux_validar_buffer
    jc .efault
.validar_old:
    test r14,r14
    jz .capturar
    mov rdi,r14
    mov esi,SIG_ACAO_BYTES
    mov edx,7
    call linux_validar_buffer
    jc .efault
.capturar:
    mov r15,r12
    shl r15,5
    lea rbx,[rel sinais_acoes]
    add r15,rbx
    sub rsp,SIG_ACAO_BYTES
    test r13,r13
    jz .old
    mov rdi,rsp
    mov rsi,r13
    mov ecx,4
    cld
    rep movsq
    test qword [rsp+8],~(SIG_RESTORER|SIG_RESTART)
    jnz .nao_suportado
    and qword [rsp+24],~SINAL_NAO_BLOQUEAVEL
    cmp qword [rsp],1
    jbe .default_ou_ignore
    test qword [rsp+8],SIG_RESTORER
    jz .nao_suportado
    mov rdi,[rsp]
    call sinal_executavel
    jc .erro_exec
    mov rdi,[rsp+16]
    call sinal_executavel
    jc .erro_exec
    jmp .old
.default_ou_ignore:
    cmp qword [rsp],1
    je .old
    ; Neste subconjunto ação default pendente não é implementada:
    ; recusa mudar para default até retirar pendências existentes.
    lea rbx,[rel sinais_pendentes]
    xor ecx,ecx
.verificar_pendentes:
    bt qword [rbx+rcx*8],r12
    jc .ocupado
    inc ecx
    cmp ecx,THREAD_MAX
    jb .verificar_pendentes
.old:
    test r14,r14
    jz .publicar
    mov rdi,r14
    mov rsi,r15
    mov ecx,4
    cld
    rep movsq
.publicar:
    test r13,r13
    jz .ok
    mov rdi,r15
    mov rsi,rsp
    mov ecx,4
    cld
    rep movsq
    cmp qword [r15],1
    jne .ok
    ; SIG_IGN descarta instâncias pendentes existentes.
    lea rbx,[rel sinais_pendentes]
    xor ecx,ecx
.descartar:
    btr qword [rbx+rcx*8],r12
    inc ecx
    cmp ecx,THREAD_MAX
    jb .descartar
.ok:
    add rsp,SIG_ACAO_BYTES
    xor eax,eax
    ret
.nao_suportado:
    add rsp,SIG_ACAO_BYTES
    mov rax,-38
    ret
.ocupado:
    add rsp,SIG_ACAO_BYTES
    mov rax,-16
    ret
.erro_exec:
    add rsp,SIG_ACAO_BYTES
.efault:
    mov rax,-14
    ret
.invalido:
    mov rax,-22
    ret

; tgkill(tgid,tid,sig), apenas próprio grupo e TID atual; outros vivos
; devolvem ENOSYS até entrega assíncrona a outro contexto.
linux_tgkill:
    cmp edi,[rel linux_pid]
    jne sinal_esrch
    cmp edx,64
    ja sinal_einval
    mov r12d,esi
    mov r13d,edx
    call thread_tid
    cmp eax,r12d
    je sinal_enviar_proprio
    cmp r12d,[rel linux_pid]
    je .outro
    lea rbx,[rel thread_tids]
    mov ecx,1
.buscar:
    cmp r12d,[rbx+rcx*8]
    jne .proximo
    cmp r12d,0
    jne .outro
.proximo:
    inc ecx
    cmp ecx,THREAD_MAX
    jb .buscar
    jmp sinal_esrch
.outro:
    test r13d,r13d
    jz sinal_ok
    jmp sinal_enosys

linux_kill:
    cmp byte [rel thread_ativo],0
    jne sinal_enosys
    cmp edi,0
    jle sinal_enosys
    cmp edi,[rel linux_pid]
    jne sinal_esrch
    cmp esi,64
    ja sinal_einval
    mov r13d,esi
    ; Só o TID atual, não uma escolha arbitrária entre threads.
sinal_enviar_proprio:
    test r13d,r13d
    jz sinal_ok
    dec r13d
    mov rax,r13
    shl rax,5
    lea rbx,[rel sinais_acoes]
    mov rax,[rbx+rax]
    cmp rax,1
    je sinal_ok
    test rax,rax
    jz sinal_enosys
    call sinal_indice
    lea rbx,[rel sinais_pendentes]
    bts qword [rbx+rcx*8],r13
sinal_ok:
    xor eax,eax
    ret
sinal_einval:
    mov rax,-22
    ret
sinal_esrch:
    mov rax,-3
    ret
sinal_enosys:
    mov rax,-38
    ret

linux_sigpending:
    cmp rsi,8
    jne sinal_einval
    mov esi,8
    mov edx,7
    call linux_validar_buffer
    jc linux_sigaction.efault
    call sinal_indice
    lea rbx,[rel sinais_pendentes]
    mov rax,[rbx+rcx*8]
    lea rbx,[rel sinais_mascaras]
    and rax,[rbx+rcx*8]
    mov [rdi],rax
    xor eax,eax
    ret

; Chamado antes de desempilhar o frame SYSCALL. Preserva RAX de retorno.
; Se uma ação simples estiver pronta, usa pilha usuário abaixo da red zone,
; restorer glibc explícito e snapshot supervisor (não confia em sigframe
; arbitrário de usuário). Sem SA_SIGINFO/altstack/handler aninhado.
sinais_entregar:
    push rax
    call sinal_indice
    mov r12d,ecx
    lea rbx,[rel sinais_em_handler]
    cmp qword [rbx+r12*8],0
    jne .fim
    lea rbx,[rel sinais_mascaras]
    mov rax,[rbx+r12*8]
    not rax
    lea rbx,[rel sinais_pendentes]
    and rax,[rbx+r12*8]
    jz .fim
    bsf r13,rax
    mov r14,r13
    shl r14,5
    lea rbx,[rel sinais_acoes]
    add r14,rbx
    cmp qword [r14],1
    jbe .falha ; ação pendente deve continuar sendo handler válido
    mov rdi,[r14]
    call sinal_executavel
    jc .falha
    mov rdi,[r14+16]
    call sinal_executavel
    jc .falha
    mov r15,[rel linux_rsp]
    sub r15,128
    jc .falha
    and r15,-16
    sub r15,8
    jc .falha
    cmp r15,[rel linux_stack_inf]
    jb .falha
    lea rax,[r15+8]
    cmp rax,[rel linux_stack_sup]
    ja .falha
    mov rdi,r15
    mov esi,8
    mov edx,7
    call linux_validar_buffer
    jc .falha
    ; Tudo validado, agora publica handler e contexto.
    imul rax,r12,T_SIZE
    lea rbx,[rel sinais_contextos]
    add rbx,rax
    mov rdi,rbx
    lea rsi,[rsp+16] ; RAX salvo + retorno desta chamada
    mov ecx,13
    cld
    rep movsq
    mov rax,[rsp]
    mov [rbx+T_RET],rax
    mov [rbx+T_RBP],rbp
    mov rax,[rel linux_rsp]
    mov [rbx+T_RSP],rax
    mov ecx,0xc0000100
    rdmsr
    shl rdx,32
    or rax,rdx
    mov [rbx+T_FS],rax
    fxsave64 [rbx+T_FX]
    lea rbx,[rel sinais_mascaras]
    mov rax,[rbx+r12*8]
    lea rdx,[rel sinais_mask_anterior]
    mov [rdx+r12*8],rax
    or rax,[r14+24]
    bts rax,r13
    and rax,~SINAL_NAO_BLOQUEAVEL
    mov [rbx+r12*8],rax
    lea rbx,[rel sinais_pendentes]
    btr qword [rbx+r12*8],r13
    lea rbx,[rel sinais_em_handler]
    mov qword [rbx+r12*8],1
    lea rbx,[rel sinais_rsp_retorno]
    lea rax,[r15+8]
    mov [rbx+r12*8],rax
    mov rax,[r14+16]
    mov [r15],rax
    mov [rel linux_rsp],r15
    inc r13
    mov [rsp+16+80],r13 ; RDI = signum
    mov rax,[r14]
    mov [rsp+16+96],rax ; RCX = RIP de retorno ao handler
    and qword [rsp+16+88],~0x400 ; SysV handler com DF=0
.fim:
    pop rax
    ret
.falha:
    ; O laboratório não inventa entrega bem-sucedida nem usa pilha
    ; inválida: retira a pendência e devolve EFAULT à chamada atual.
    lea rbx,[rel sinais_pendentes]
    btr qword [rbx+r12*8],r13
    mov qword [rsp],-14
    jmp .fim

; rt_sigreturn(15), chamado pela função restorer. Não aceita contexto
; fornecido pelo usuário e restaura somente snapshot da thread atual.
linux_sigreturn:
    call sinal_indice
    mov r12d,ecx
    lea rbx,[rel sinais_em_handler]
    cmp qword [rbx+r12*8],1
    jne .invalido
    lea rbx,[rel sinais_rsp_retorno]
    mov rax,[rel linux_rsp]
    cmp rax,[rbx+r12*8]
    jne .invalido
    imul rax,r12,T_SIZE
    lea rbx,[rel sinais_contextos]
    add rbx,rax
    mov rsi,rbx
    mov rdi,rsp
    mov ecx,13
    cld
    rep movsq
    mov rbp,[rbx+T_RBP]
    mov rax,[rbx+T_RSP]
    mov [rel linux_rsp],rax
    mov rax,[rbx+T_FS]
    mov rdx,rax
    shr rdx,32
    mov ecx,0xc0000100
    wrmsr
    fxrstor64 [rbx+T_FX]
    mov r15,[rbx+T_RET]
    lea rdx,[rel sinais_mask_anterior]
    mov rax,[rdx+r12*8]
    lea rdx,[rel sinais_mascaras]
    mov [rdx+r12*8],rax
    lea rdx,[rel sinais_em_handler]
    mov qword [rdx+r12*8],0
    lea rdx,[rel sinais_rsp_retorno]
    mov qword [rdx+r12*8],0
    lea rdx,[rel sinais_mask_anterior]
    mov qword [rdx+r12*8],0
    mov rdi,rbx
    xor eax,eax
    mov ecx,T_SIZE/8
    rep stosq
%ifdef ARQUIVO_GLIBC64
    mov qword [rel linux_trace_atual],-1
%endif
    mov rax,r15
    jmp linux_syscall.retorno
.invalido:
    mov rax,-22
    jmp linux_syscall.retorno

; Limpa estado de entrega de um slot morto. R13 índice; preserva R13.
sinais_slot_limpar:
    lea rbx,[rel sinais_pendentes]
    mov qword [rbx+r13*8],0
    lea rbx,[rel sinais_em_handler]
    mov qword [rbx+r13*8],0
    lea rbx,[rel sinais_rsp_retorno]
    mov qword [rbx+r13*8],0
    lea rbx,[rel sinais_mask_anterior]
    mov qword [rbx+r13*8],0
    imul rax,r13,T_SIZE
    lea rdi,[rel sinais_contextos]
    add rdi,rax
    xor eax,eax
    mov ecx,T_SIZE/8
    cld
    rep stosq
    ret

section .bss align=16
alignb 16
sinais_acoes: resb 64*SIG_ACAO_BYTES
sinais_pendentes: resq THREAD_MAX
sinais_em_handler: resq THREAD_MAX
sinais_rsp_retorno: resq THREAD_MAX
sinais_mask_anterior: resq THREAD_MAX
alignb 16
sinais_contextos: resb T_SIZE*THREAD_MAX
sinais_entrega_fim:
