; Carrega um arquivo ELF64 real (embutido para esta prova, não de disco).
; O parser C valida todos os PT_LOAD antes de copiar e zerar a BSS.
section .text
bits 64
elf_testar:
    ; ABI System V: RDI arquivo, RSI tamanho, RDX codigo, RCX dados, R8 entrada.
    ; Stack no CALL alinhada a 16 bytes.
    push rbp
    mov rbp,rsp
    and rsp,-16
    lea rdi,[rel aplicativo_elf]
    mov rsi,aplicativo_elf_fim-aplicativo_elf
    lea rdx,[rel elf_codigo]
    lea rcx,[rel elf_dados]
    lea r8,[rel elf_entrada]
    call carregador_elf
    mov rsp,rbp
    pop rbp
    test eax,eax
    jnz falha64
    cmp qword [rel elf_entrada],U_CODIGO
    jne falha64
    cmp qword [rel elf_dados],0x1234
    jne falha64
    ; Reutiliza o segundo espaço já testado; páginas privadas dedicadas.
    lea rax,[rel elf_codigo]
    or rax,5
    mov [rel pt_b],rax
    lea rax,[rel elf_pilha]
    or rax,7
    bts rax,63
    mov [rel pt_b+8],rax
    lea rax,[rel elf_dados]
    or rax,7
    bts rax,63
    mov [rel pt_b+16],rax
    lea rax,[rel pml4_b]
    mov cr3,rax
    mov qword [rel modo_elf],1
    mov qword [rel chamadas_usuario],0
    mov [rel pilha_kernel_salva],rsp
    call fpu_limpar
    push qword U_SS
    push qword U_PILHA+4096
    push qword 2
    push qword U_CS
    push qword [rel elf_entrada]
    iretq

elf_retorno:
    mov rsp,[rel pilha_kernel_salva]
    mov ax,0x10
    mov ds,ax
    mov es,ax
    mov ss,ax
    lea rax,[rel pml4]
    mov cr3,rax
    mov qword [rel modo_elf],0
    cmp qword [rel chamadas_usuario],3
    jne falha64
    mov rax,0x10000002a
    cmp [rel elf_dados],rax
    jne falha64
    inc rax
    cmp [rel elf_dados+8],rax
    jne falha64
    lea rsi,[rel msg_elf]
    call texto64
    ret

align 16
carregador_elf:
    incbin ARQUIVO_CARREGADOR64
align 16
aplicativo_elf:
    incbin ARQUIVO_APLICATIVO64
aplicativo_elf_fim:

section .rodata
msg_elf db "FURYA64: ELF64 REAL PT_LOAD BSS E EXECUCAO C RING3 OK",10,0

section .data align=8
modo_elf dq 0
elf_entrada dq 0

section .bss align=4096
align 4096
elf_codigo: resb 4096
elf_pilha: resb 4096
elf_dados: resb 4096
