; Laboratório de dois processos CPL3 independentes: CR3, TLS e FPU privados.
; Frame de IRQ: 15 GPRs + RIP, CS, RFLAGS, RSP, SS; nenhum ponteiro do usuário.
%define PP_FS 160
%define PP_CR3 168
%define PP_FX 176
%define PP_SIZE 688
section .text
bits 64

processos_preempt_testar:
    cli
    cld
    mov [rel pp_kernel_rsp],rsp
    lea rdi,[rel pp_ctx]
    xor eax,eax
    mov ecx,2*PP_SIZE/8
    rep stosq
    lea rdi,[rel usuario_pilha]
    mov ecx,4096/8
    rep stosq
    lea rdi,[rel usuario_pilha_b]
    mov ecx,4096/8
    rep stosq
    lea rdi,[rel usuario_dados]
    mov ecx,4096/8
    rep stosq
    lea rdi,[rel usuario_dados_b]
    mov ecx,4096/8
    rep stosq
    mov qword [rel usuario_dados],0xa1
    mov qword [rel usuario_dados_b],0xb2
    mov qword [rel usuario_dados_b+16],0xb2
    lea rbx,[rel pp_ctx]
    mov qword [rbx+80],0xa1
    mov qword [rbx+PP_FS],U_DADOS
    lea rax,[rel pml4]
    mov [rbx+PP_CR3],rax
    call .quadro
    add rbx,PP_SIZE
    mov qword [rbx+80],0xb2
    mov qword [rbx+PP_FS],U_DADOS+16
    lea rax,[rel pml4_b]
    mov [rbx+PP_CR3],rax
    call .quadro
    mov byte [rel pp_atual],0
    mov byte [rel pp_vivos],3
    mov byte [rel pp_ativo],1
    mov qword [rel pp_progresso],0
    mov qword [rel pp_progresso+8],0
    mov qword [rel pp_anterior],0
    mov qword [rel pp_anterior+8],0
    call relogio_iniciar
    jmp pp_restaurar
.quadro:
    mov qword [rbx+120],U_VA(pp_usuario)
    mov qword [rbx+128],U_CS
    mov qword [rbx+136],0x202
    mov qword [rbx+144],U_PILHA+4096
    mov qword [rbx+152],U_SS
    call fpu_limpar
    fxsave64 [rbx+PP_FX]
    ret

; Seleciona contexto e página física de dados, somente por índice de kernel.
pp_selecionar:
    movzx eax,byte [rel pp_atual]
    cmp eax,1
    ja falha64
    mov r12,rax
    imul rax,PP_SIZE
    lea rbx,[rel pp_ctx]
    add rbx,rax
    lea r13,[rel usuario_dados]
    mov r14d,0xa1
    test r12,r12
    jz .pronto
    lea r13,[rel usuario_dados_b]
    mov r14d,0xb2
.pronto:
    ret

pp_irq:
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
    call pp_selecionar
    mov rax,cr3
    cmp rax,[rbx+PP_CR3]
    jne falha64
    cmp [r13],r14
    jne falha64
    cmp qword [rsp+128],U_CS
    jne falha64
    cmp qword [rsp+152],U_SS
    jne falha64
    mov rdi,rbx
    mov rsi,rsp
    mov ecx,20
    rep movsq
    mov ecx,0xc0000100
    rdmsr
    shl rdx,32
    or rax,rdx
    cmp rax,[rbx+PP_FS]
    jne falha64
    fxsave64 [rbx+PP_FX]
    lea rdx,[rel pp_anterior]
    mov rax,[r13+32]
    cmp rax,[rdx+r12*8]
    jb falha64
    je .trocar
    mov [rdx+r12*8],rax
    lea rdx,[rel pp_progresso]
    inc qword [rdx+r12*8]
    cmp qword [rdx],2
    jb .trocar
    cmp qword [rdx+8],2
    jb .trocar
    mov byte [rel usuario_dados+40],1
    mov byte [rel usuario_dados_b+40],1
.trocar:
    xor byte [rel pp_atual],1
    jmp pp_restaurar

pp_restaurar:
    call pp_selecionar
    mov rax,[rbx+PP_CR3]
    mov cr3,rax
    lea rsp,[rel pilha_irq_topo-160]
    mov rsi,rbx
    mov rdi,rsp
    mov ecx,20
    cld
    rep movsq
    mov rax,[rbx+PP_FS]
    mov rdx,rax
    shr rdx,32
    mov ecx,0xc0000100
    wrmsr
    fxrstor64 [rbx+PP_FX]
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

pp_sair:
    cli
    cld
    cmp rax,0x46
    jne falha64
    test rdi,rdi
    jnz falha64
    call pp_selecionar
    mov rax,cr3
    cmp rax,[rbx+PP_CR3]
    jne falha64
    cmp [r13],r14
    jne falha64
    cmp byte [r13+40],1
    jne falha64
    movzx eax,byte [rel pp_vivos]
    btr eax,r12d
    jnc falha64
    mov [rel pp_vivos],al
    test eax,eax
    jz .fim
    xor byte [rel pp_atual],1
    jmp pp_restaurar
.fim:
    mov al,0xff
    out 0x21,al
    mov byte [rel pp_ativo],0
    lea rax,[rel pml4]
    mov cr3,rax
    xor eax,eax
    xor edx,edx
    mov ecx,0xc0000100
    wrmsr
    mov ax,0x10
    mov ds,ax
    mov es,ax
    mov ss,ax
    mov rsp,[rel pp_kernel_rsp]
    call fpu_limpar
    cmp qword [rel pp_progresso],2
    jb falha64
    cmp qword [rel pp_progresso+8],2
    jb falha64
    cmp qword [rel usuario_dados],0xa1
    jne falha64
    cmp qword [rel usuario_dados_b],0xb2
    jne falha64
    cmp qword [rel usuario_dados_b+16],0xb2
    jne falha64
    mov qword [rel usuario_dados],0xa3
    mov qword [rel usuario_dados_b],0xb3
    lea rsi,[rel msg_pp]
    call texto64
    ret

section .rodata
msg_pp db "FURYA64: PROCESSOS PREEMPT CR3 RAM TLS SSE PRIVADOS OK",10,0
section .bss align=16
alignb 16
pp_ctx: resb PP_SIZE*2
pp_kernel_rsp: resq 1
pp_progresso: resq 2
pp_anterior: resq 2
pp_ativo: resb 1
pp_vivos: resb 1
pp_atual: resb 1
