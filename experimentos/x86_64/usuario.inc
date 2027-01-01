; Prova controlada ring 3: mapeamentos 4 KiB, TSS, INT 80h e proteção NX/RW/U-S.
; Não é um ABI Linux nem um carregador ELF de aplicações.
%define U_CODIGO 0x400000
%define U_PILHA  0x401000
%define U_DADOS  0x402000
%define U_CS     0x23
%define U_SS     0x1b
%define K_TSS    0x28
%define U_VA(x) (U_CODIGO+(x-usuario_texto))

section .text
bits 64
usuario_iniciar:
    ; O TSS fornece RSP0 ao processador em cada entrada ring 3 -> ring 0.
    lea rax,[rel tss64]
    mov word [rel gdt_tss],103
    mov word [rel gdt_tss+2],ax
    shr rax,16
    mov byte [rel gdt_tss+4],al
    mov byte [rel gdt_tss+5],0x89
    mov byte [rel gdt_tss+6],0
    mov byte [rel gdt_tss+7],ah
    shr rax,16
    mov dword [rel gdt_tss+8],eax
    mov dword [rel gdt_tss+12],0
    lea rax,[rel pilha_irq_topo]
    mov [rel tss64+4],rax
    mov word [rel tss64+102],104
    mov ax,K_TSS
    ltr ax
    mov edi,14
    lea rsi,[rel excecao_pf_usuario]
    mov dl,0x8e
    call idt_gate
    mov edi,13
    lea rsi,[rel excecao_gp_usuario]
    mov dl,0x8e
    call idt_gate
    mov edi,0x80
    lea rsi,[rel syscall_usuario]
    mov dl,0xee
    call idt_gate
    ret

usuario_testar:
    mov qword [rel falhas_usuario],0
    mov qword [rel chamadas_usuario],0
    mov qword [rel faltas_io],0
    mov [rel pilha_kernel_salva],rsp
    call fpu_limpar
    mov rdi,[rel semente_ativa]
    ; SS, RSP, RFLAGS, CS, RIP: frame completo de IRETQ.
    push qword U_SS
    push qword U_PILHA+4096
    push qword 2
    push qword U_CS
    push qword U_CODIGO
    iretq

usuario_retorno:
    mov rsp,[rel pilha_kernel_salva]
    mov ax,0x10
    mov ds,ax
    mov es,ax
    mov ss,ax
    cmp qword [rel falhas_usuario],3
    jne falha64
    cmp qword [rel faltas_io],1
    jne falha64
    cmp qword [rel chamadas_usuario],3
    jne falha64
    mov rax,[rel dados_ativos]
    mov rdx,[rel resultado_ativo]
    cmp [rax],rdx
    jne falha64
    lea rsi,[rel msg_usuario]
    call texto64
    ret

; INT 80h: chamadas mínimas próprias, sem ponteiros recebidos.
; 1 = negociar valor; 2 = terminar prova; desconhecidas retornam -ENOSYS.
syscall_usuario:
    push rdx
    mov edx,[rsp+16]
    and edx,3
    cmp edx,3
    pop rdx
    jne excecao_inesperada
%ifdef PROC_PREEMPT64
    cmp byte [rel pp_ativo],1
    je pp_sair
%endif
    inc qword [rel chamadas_usuario]
    cmp rax,1
    je .soma
    cmp rax,2
    je .sair
    mov rax,-38
    iretq
.soma:
    lea rax,[rdi+42]
    iretq
.sair:
    test rdi,rdi
    jnz falha64
    cmp qword [rel modo_elf],1
    je elf_retorno
    jmp usuario_retorno

; Somente as três faltas deliberadas de teste são recuperáveis.
; Frame de #PF: erro, RIP, CS, RFLAGS, RSP, SS.
excecao_pf_usuario:
    push rax
    push rdx
    mov edx,[rsp+32]
    and edx,3
    cmp edx,3
    jne excecao_inesperada
    mov rax,cr2
    mov rdx,[rsp+16]
%ifdef PROC_PREEMPT64
    cmp byte [rel pp_ativo],1
    jne .amplo
    mov edi,14
    mov rsi,[rsp+24]
    mov rcx,rax
    jmp pp_falta
.amplo:
%endif
    cmp qword [rel modo_amplo],1
    jne .prova_antiga
    mov [rel linux_falta_endereco],rax
    mov [rel linux_falta_erro],rdx
    mov rax,[rsp+24]
    mov [rel linux_falta_rip],rax
    mov qword [rel linux_falta_vetor],14
    jmp amplo_retorno
.prova_antiga:
    cmp qword [rel falhas_usuario],0
    je .supervisor
    cmp qword [rel falhas_usuario],1
    je .escrita
    cmp qword [rel falhas_usuario],2
    je .execucao
    jmp excecao_inesperada
.supervisor:
    cmp rax,0x100000
    jne excecao_inesperada
    cmp edx,5
    jne excecao_inesperada
    cmp qword [rsp+24],U_VA(prova_supervisor)
    jne excecao_inesperada
    mov qword [rsp+24],U_VA(prova_supervisor_retorno)
    jmp .ok
.escrita:
    cmp rax,U_CODIGO
    jne excecao_inesperada
    cmp edx,7
    jne excecao_inesperada
    cmp qword [rsp+24],U_VA(prova_escrita)
    jne excecao_inesperada
    mov qword [rsp+24],U_VA(prova_escrita_retorno)
    jmp .ok
.execucao:
    cmp rax,U_DADOS
    jne excecao_inesperada
    cmp edx,0x15
    jne excecao_inesperada
    cmp qword [rsp+24],U_DADOS
    jne excecao_inesperada
    mov qword [rsp+24],U_VA(prova_execucao_retorno)
.ok:
    inc qword [rel falhas_usuario]
    pop rdx
    pop rax
    add rsp,8
    iretq

; TSS com mapa de I/O fora do limite e IOPL=0 bloqueia OUT no ring 3.
excecao_gp_usuario:
    push rax
    mov eax,[rsp+24]
    and eax,3
    cmp eax,3
    jne excecao_inesperada
%ifdef PROC_PREEMPT64
    cmp byte [rel pp_ativo],1
    jne .amplo
    mov edi,13
    mov rsi,[rsp+16]
    mov rdx,[rsp+8]
    xor ecx,ecx
    jmp pp_falta
.amplo:
%endif
    cmp qword [rel modo_amplo],1
    jne .prova_antiga
    mov rax,[rsp+8]
    mov [rel linux_falta_erro],rax
    mov rax,[rsp+16]
    mov [rel linux_falta_rip],rax
    mov qword [rel linux_falta_vetor],13
    jmp amplo_retorno
.prova_antiga:
    cmp qword [rsp+8],0
    jne excecao_inesperada
    cmp qword [rsp+16],U_VA(prova_io)
    jne excecao_inesperada
    cmp qword [rel faltas_io],0
    jne excecao_inesperada
    mov qword [rsp+16],U_VA(prova_io_retorno)
    inc qword [rel faltas_io]
    pop rax
    add rsp,8
    iretq

section .rodata
msg_usuario db "FURYA64: RING3 TSS SYSCALL E 3 FALTAS U/S R/W NX E I/O NEGADO OK",10,"FURYA64: SSE2 RING3 XMM LIMPO E PRESERVADO INT80 OK",10,0

section .data align=16
pilha_kernel_salva dq 0
falhas_usuario dq 0
chamadas_usuario dq 0
faltas_io dq 0
align 16
tss64: times 104 db 0

section .bss align=4096
usuario_pilha: resb 4096
usuario_dados: resb 4096
align 16
resb 16384
pilha_irq_topo:

; Página física de código de usuário. Não contém dados de kernel.
section .usuario_texto progbits alloc exec nowrite align=4096
align 4096
usuario_texto:
    mov ax,U_SS
    mov ds,ax
    mov es,ax
    ; A nova execução não herda XMM do processo anterior.
    pxor xmm1,xmm1
    pcmpeqb xmm0,xmm1
    pmovmskb eax,xmm0
    cmp eax,0xffff
    jne usuario_falha
    pcmpeqb xmm15,xmm1
    pmovmskb eax,xmm15
    cmp eax,0xffff
    jne usuario_falha
    mov rax,0x123456789abcdef0
    movq xmm0,rax
    movq xmm15,rax
    punpcklqdq xmm0,xmm0
    punpcklqdq xmm15,xmm15
    paddq xmm15,xmm0
    cmp [abs U_DADOS],rdi
    jne usuario_falha
    inc rdi
    mov [abs U_DADOS],rdi
    mov rdi,0x100000000
    mov eax,1
    int 0x80
    mov rbx,0x10000002a
    cmp rax,rbx
    jne usuario_falha
    movq rax,xmm15
    mov rbx,0x2468acf13579bde0
    cmp rax,rbx
    jne usuario_falha
    movdqa xmm2,xmm15
    psrldq xmm2,8
    movq rax,xmm2
    cmp rax,rbx
    jne usuario_falha
    mov eax,999
    int 0x80
    cmp rax,-38
    jne usuario_falha
    push qword 123
    pop rax
    cmp rax,123
    jne usuario_falha
prova_supervisor:
    mov rax,[abs 0x100000]
prova_supervisor_retorno:
prova_escrita:
    mov byte [abs U_CODIGO],0
prova_escrita_retorno:
    mov eax,U_DADOS
    jmp rax
prova_execucao_retorno:
prova_io:
    out 0x80,al
prova_io_retorno:
    xor edi,edi
    mov eax,2
    int 0x80
usuario_falha:
    mov edi,1
    mov eax,2
    int 0x80
    ud2
%ifdef PROC_PREEMPT64
; Ambos executam código idêntico, sem syscall ou yield antes do final.
pp_usuario:
    mov ax,U_SS
    mov ds,ax
    mov es,ax
    cmp [abs U_DADOS],rdi
    jne .falha
    cmp [fs:0],rdi
    jne .falha
    push rdi
    lea rcx,[rdi+0x123]
    lea r11,[rdi+0x456]
    lea rbx,[rdi+0x789]
    lea r12,[rdi+0xabc]
    movq xmm15,rdi
    punpcklqdq xmm15,xmm15
    std
    xor eax,eax
.loop:
    inc rax
    mov [abs U_DADOS+32],rax
    cmp byte [abs U_DADOS+40],1
    jne .loop
    pushfq
    pop rdx
    test edx,0x400
    jz .falha
    cld
    lea rdx,[rdi+0x123]
    cmp rcx,rdx
    jne .falha
    lea rdx,[rdi+0x456]
    cmp r11,rdx
    jne .falha
    lea rdx,[rdi+0x789]
    cmp rbx,rdx
    jne .falha
    lea rdx,[rdi+0xabc]
    cmp r12,rdx
    jne .falha
    cmp [abs U_DADOS],rdi
    jne .falha
    cmp [fs:0],rdi
    jne .falha
    movq rdx,xmm15
    cmp rdx,rdi
    jne .falha
    psrldq xmm15,8
    movq rdx,xmm15
    cmp rdx,rdi
    jne .falha
    pop rdx
    cmp rdx,rdi
    jne .falha
    cmp byte [abs U_DADOS+48],1
    je pp_pf
    cmp byte [abs U_DADOS+48],2
    je pp_gp
    cmp byte [abs U_DADOS+48],3
    je pp_ud
    cmp byte [abs U_DADOS+48],4
    je pp_ro
    cmp byte [abs U_DADOS+48],5
    je .nx
    cmp byte [abs U_DADOS+48],6
    je pp_scratch_pf
.esperar_falta:
    inc rax
    mov [abs U_DADOS+32],rax
    cmp byte [abs U_DADOS+49],0
    jne .esperar_falta
    ; Prova avanço e identidade depois do encerramento do par.
    add rax,1024
    mov [abs U_DADOS+32],rax
    cmp [abs U_DADOS],rdi
    jne .falha
    cmp [fs:0],rdi
    jne .falha
    xor edi,edi
    jmp .sair
.nx:
    mov eax,U_DADOS
    jmp rax
.falha:
    cld
    mov edi,1
.sair:
    mov eax,0x46
    int 0x80
    ud2
pp_pf:
    mov rax,[abs 0x100000]
    jmp pp_usuario.falha
pp_gp:
    out 0x80,al
    jmp pp_usuario.falha
pp_ud:
    ud2
    jmp pp_usuario.falha
pp_ro:
    mov byte [abs U_CODIGO],0
    jmp pp_usuario.falha
pp_scratch_pf:
    mov rax,[abs SUP_SCRATCH64]
    jmp pp_usuario.falha
%endif
times 4096-($-usuario_texto) db 0
