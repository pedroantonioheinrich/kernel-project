; Plano validado, páginas físicas independentes e carregamento ELF64 multipágina.
%define AMPLA_NP 480
%define AMPLA_PERMS 776
%define AMPLA_SEG 136
%define AMPLA_NSEG 120
%define AMPLA_NPAG 128
%define AMPLA_STACK_INF 0x5fe000
%define AMPLA_STACK_SUP 0x600000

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
    call quadros_alocar
    test rax,rax
    jz falha64
    mov [rel amplo_pt],rax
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
    mov rax,[rel amplo_pt]
    mov [rel linux_pt_ativo],rax
    or rax,7
    mov [rel pd_b+16],rax
    mov qword [rel linux_user_fim],AMPLA_STACK_SUP
    mov qword [rel linux_stack_inf],AMPLA_STACK_INF
    mov qword [rel linux_stack_sup],AMPLA_STACK_SUP
    mov qword [rel modo_amplo],1
    mov qword [rel chamadas_linux],0
    lea rax,[rel pml4_b]
    mov cr3,rax
    mov [rel pilha_kernel_salva],rsp
    push qword U_SS
    push qword AMPLA_STACK_SUP
    push qword 2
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
    cmp qword [rel chamadas_linux],6
    jne falha64
    mov qword [rel modo_amplo],0
    lea rax,[rel pt_b]
    mov [rel linux_pt_ativo],rax
    or rax,7
    mov [rel pd_b+16],rax
    mov qword [rel linux_user_fim],U_BRK+BRK_BYTES
    mov qword [rel linux_stack_inf],U_PILHA
    mov qword [rel linux_stack_sup],U_PILHA+4096
    call amplo_liberar
    mov edi,3
    call quadros_chamar
    cmp rax,4096
    jne falha64
    lea rsi,[rel msg_amplo]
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
    mov rdx,[rel amplo_pt]
    test rdx,rdx
    jz .fim
    mov qword [rel amplo_pt],0
    call quadros_liberar
    cmp rax,1
    jne falha64
.fim:
    ret

align 16
amplo_planejar: incbin ARQUIVO_PLANO64
align 16
amplo_elf: incbin ARQUIVO_AMPLO64
amplo_elf_fim:

section .rodata
msg_amplo db "FURYA64: ELF64 TRES PT_LOAD MULTIPAGINA E RECURSOS LIBERADOS OK",10,0
section .data align=8
modo_amplo dq 0
amplo_pt dq 0
section .bss align=8
amplo_plano: resb 1256
amplo_frames: resq 512
