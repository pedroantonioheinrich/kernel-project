; Primeiro escalonador cooperativo de duas threads no mesmo CR3.
; Perfil 24 exclusivamente; clone não simula fork, sinais ou pthread completo.
%define T_FRAME 0
%define T_RSP 104
%define T_RBP 112
%define T_RET 120
%define T_FS 128
%define T_INF 136
%define T_SUP 144
%define T_CTID 152
%define T_FX 160
%define T_SIZE 672
%define CLONE_BASE64 0x10f00 ; VM, FS, FILES, SIGHAND, THREAD
%define CLONE_TLS64 0x80000
%define THREAD_STACK64 8192

section .text
bits 64
thread_iniciar:
    mov byte [rel thread_atual],0
    mov byte [rel thread_ativo],0
    mov byte [rel thread_concluiu],0
    mov qword [rel thread_trocas],0
    mov qword [rel thread_status],0
    lea rdi,[rel thread_ctx]
    xor eax,eax
    mov ecx,T_SIZE*2/8
    cld
    rep stosq
    ret

thread_tid:
    mov rax,[rel linux_pid]
    cmp qword [rel amplo_passo],24
    jne .fim
    cmp byte [rel thread_atual],1
    jne .fim
    add rax,0x100
.fim:
    ret

; Linux AMD64 clone(flags,child_stack,ptid,ctid,tls).
; A pilha filha é RW de duas páginas da imagem, já mapeada e fora
; da pilha principal. Não aceitamos memória mmap mutável neste marco.
thread_clone:
    cmp qword [rel modo_amplo],1
    jne .nao_suportado
    cmp qword [rel amplo_passo],24
    jne .nao_suportado
    cmp byte [rel thread_atual],0
    jne .ocupado
    cmp byte [rel thread_ativo],0
    jne .ocupado
    cmp byte [rel thread_concluiu],0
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
    mov byte [rel thread_ativo],1
    mov rax,[rel linux_pid]
    add rax,0x100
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

; Entrada por JMP com RSP apontando ao frame de 13 GPRs.
; O estado SYSRET/IRET, pilha, RBP, FS, FPU e clear_child_tid são privados.
thread_yield:
    cmp qword [rel amplo_passo],24
    jne .sem_troca
    cmp byte [rel thread_ativo],1
    jne .sem_troca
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
    xor byte [rel thread_atual],1
    jmp thread_restaurar
.sem_troca:
    xor eax,eax
    jmp linux_syscall.retorno

; Somente exit(60) da thread filha. A saída de grupo encerra o processo.
thread_sair:
    mov edi,edi
    mov [rel thread_status],rdi
    call linux_tid_limpar
    mov byte [rel thread_ativo],0
    mov byte [rel thread_atual],0
    mov byte [rel thread_concluiu],1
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
    mov rax,[rbx+T_RET]
    jmp linux_syscall.retorno

section .bss align=16
alignb 16
thread_ctx: resb T_SIZE*2
thread_atual: resb 1
thread_ativo: resb 1
thread_concluiu: resb 1
alignb 8
thread_trocas: resq 1
thread_status: resq 1
