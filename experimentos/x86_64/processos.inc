; Dois espaços de endereçamento de laboratório, com código compartilhado RX
; e pilhas/dados físicos distintos. Troca explícita de CR3, sem escalonador.
section .text
bits 64

processos_iniciar:
    cld
    lea rsi,[rel pml4]
    lea rdi,[rel pml4_b]
    mov ecx,512
    rep movsq
    lea rsi,[rel pdpt]
    lea rdi,[rel pdpt_b]
    mov ecx,512
    rep movsq
    lea rsi,[rel pd]
    lea rdi,[rel pd_b]
    mov ecx,512
    rep movsq
    lea rsi,[rel pt_usuario]
    lea rdi,[rel pt_b]
    mov ecx,512
    rep movsq

    lea rax,[rel pdpt_b]
    or rax,7
    mov [rel pml4_b],rax
    lea rax,[rel pd_b]
    or rax,7
    mov [rel pdpt_b],rax
    lea rax,[rel pt_b]
    or rax,7
    mov [rel pd_b+16],rax
    lea rax,[rel usuario_pilha_b]
    or rax,7
    bts rax,63
    mov [rel pt_b+8],rax
    lea rax,[rel usuario_dados_b]
    or rax,7
    bts rax,63
    mov [rel pt_b+16],rax
    ret

processos_testar:
    call processos_iniciar
    ; A e B veem a mesma VA com valores diferentes desde o começo.
    mov qword [rel usuario_dados],0xa1
    mov qword [rel usuario_dados_b],0xb2
    lea rax,[rel usuario_dados]
    mov [rel dados_ativos],rax
    mov qword [rel semente_ativa],0xa1
    mov qword [rel resultado_ativo],0xa2
    call usuario_testar
    cmp qword [rel usuario_dados_b],0xb2
    jne falha64
    lea rax,[rel pml4_b]
    mov cr3,rax
    mov rdx,cr3
    cmp rdx,rax
    jne falha64
    lea rax,[rel usuario_dados_b]
    mov [rel dados_ativos],rax
    mov qword [rel semente_ativa],0xb2
    mov qword [rel resultado_ativo],0xb3
    call usuario_testar
    ; Enquanto B executa, o valor privado de A não muda.
    cmp qword [rel usuario_dados],0xa2
    jne falha64
    cmp qword [rel usuario_dados_b],0xb3
    jne falha64
    lea rax,[rel pml4]
    mov cr3,rax
    mov rdx,cr3
    cmp rdx,rax
    jne falha64
    ; Revisita A: valida que o TLB não manteve o mapeamento de B.
    lea rax,[rel usuario_dados]
    mov [rel dados_ativos],rax
    mov qword [rel semente_ativa],0xa2
    mov qword [rel resultado_ativo],0xa3
    call usuario_testar
    cmp qword [rel usuario_dados_b],0xb3
    jne falha64
    lea rsi,[rel msg_processos]
    call texto64
    ret

section .rodata
msg_processos db "FURYA64: 2 ESPACOS CR3 A-B-A DADOS PRIVADOS OK",10,0

section .data align=8
dados_ativos dq 0
semente_ativa dq 0
resultado_ativo dq 0

section .bss align=4096
align 4096
pml4_b: resq 512
pdpt_b: resq 512
pd_b: resq 512
pt_b: resq 512
usuario_pilha_b: resb 4096
usuario_dados_b: resb 4096
