bits 64
default rel
global _start
%macro syscalln 1
    mov eax,%1
    syscall
%endmacro
%macro checar 1
    cmp rax,%1
    jne falha
%endmacro
%macro clone_args 0
    mov edi,0x90f00
    lea rsi,[rel pilha_filha_fim]
    xor edx,edx
    xor r10d,r10d
    lea r8,[rel tls_filha]
%endmacro
%macro futex 3
    lea rdi,[rel %1]
    mov esi,%2
    mov edx,%3
    xor r10d,r10d
    xor r8d,r8d
    xor r9d,r9d
    syscalln 202
%endmacro
section .text
_start:
    syscalln 39
    mov [rel pid],rax
    mov r14,rax
    syscalln 186
    cmp rax,r14
    jne falha
    mov edi,0x1002
    lea rsi,[rel tls_pai]
    syscalln 158
    checar 0
    clone_args
    mov edi,1
    syscalln 56
    checar -22
    clone_args
    dec rsi
    syscalln 56
    checar -22
    clone_args
    mov esi,0x100000
    syscalln 56
    checar -14
    clone_args
    mov r8d,0x100000
    syscalln 56
    checar -14
    mov rbp,0x12345678
    mov rax,0x1122334455667788
    movq xmm15,rax
    lea rdi,[rel ctid_pai]
    syscalln 218
    cmp rax,[rel pid]
    jne falha
    clone_args
    syscalln 56
    test rax,rax
    jz filho
    mov [rel tid_filho],rax
    mov rdx,[rel pid]
    add rdx,0x100
    cmp rax,rdx
    jne falha
    clone_args
    syscalln 56
    checar -11
    syscalln 24
    checar 0
    cmp qword [rel fase],1
    jne falha
    cmp rbp,0x12345678
    jne falha
    mov rdx,0x1122334455667788
    movq rax,xmm15
    cmp rax,rdx
    jne falha
    cmp qword [fs:0],0x13579bdf
    jne falha
    cmp dword [rel ctid_pai],0x11111111
    jne falha
    mov rdi,[rel fd]
    lea rsi,[rel buf_pai]
    mov edx,5
    syscalln 0
    checar 5
    cmp dword [rel buf_pai],0x79727546 ; Fury
    jne falha
    cmp byte [rel buf_pai+4],'a'
    jne falha
    futex fase,129,1
    checar 0
    futex fase,128,2
    checar -11
    futex fase,129,-1
    checar -22
    lea rdi,[rel fase+1]
    mov esi,128
    mov edx,1
    syscalln 202
    checar -22
    mov edi,0x100000
    mov esi,128
    mov edx,1
    syscalln 202
    checar -14
    futex fase,130,1
    checar -38
    lea rdi,[rel fase]
    mov esi,128
    mov edx,1
    mov r10d,1
    syscalln 202
    checar -14
    lea rdi,[rel fase]
    mov esi,128
    mov edx,1
    lea r10,[rel tempo_invalido]
    syscalln 202
    checar -22
    lea rdi,[rel fase]
    mov esi,128
    mov edx,1
    lea r10,[rel tempo_zero]
    syscalln 202
    checar -110
    lea rdi,[rel fase]
    mov esi,128
    mov edx,1
    lea r10,[rel tempo_longo]
    syscalln 202
    checar 0 ; filho acorda antes do prazo relativo de um segundo
    cmp qword [rel fase],2
    jne falha
    cmp dword [rel ctid_filha],0x22222222
    jne falha
    futex ctid_filha,0,0x22222222 ; espera compartilhada para clear_child_tid
    checar 0
    cmp dword [rel ctid_filha],0
    jne falha
    cmp dword [rel ctid_pai],0x11111111
    jne falha
    syscalln 186
    cmp rax,[rel pid]
    jne falha
    mov rdi,[rel fd]
    lea rsi,[rel buf_pai]
    mov edx,1
    syscalln 0
    checar -9
    syscalln 24
    checar 0
    futex fase,128,2 ; nenhuma thread ou prazo para acordar
    checar -35
    mov edi,1
    lea rsi,[rel tempo_inicio]
    syscalln 228
    checar 0
    lea rdi,[rel fase]
    mov esi,128
    mov edx,2
    lea r10,[rel tempo_curto]
    syscalln 202
    checar -110 ; sem outra thread, expira no PIT
    mov edi,1
    lea rsi,[rel tempo_fim]
    syscalln 228
    checar 0
    mov rax,[rel tempo_fim]
    sub rax,[rel tempo_inicio]
    imul rax,1000000000
    add rax,[rel tempo_fim+8]
    sub rax,[rel tempo_inicio+8]
    cmp rax,30000000
    jb falha
    cmp rax,1000000000
    ja falha
    mov edi,1
    lea rsi,[rel msg]
    mov edx,msg_fim-msg
    syscalln 1
    checar msg_fim-msg
    xor edi,edi
    syscalln 60
    ud2
filho:
    lea rax,[rel pilha_filha_fim]
    cmp rsp,rax
    jne falha
    cmp rbp,0x12345678
    jne falha
    mov rdx,0x1122334455667788
    movq rax,xmm15
    cmp rax,rdx
    jne falha
    cmp qword [fs:0],0x2468ace0
    jne falha
    syscalln 39
    cmp rax,[rel pid]
    jne falha
    syscalln 186
    cmp rax,[rel tid_filho]
    jne falha
    mov rbp,0x76543210
    mov rax,0xaabbccddeeff1122
    movq xmm15,rax
    push qword 0x12344321
    lea rdi,[rel ctid_filha]
    syscalln 218
    cmp rax,[rel tid_filho]
    jne falha
    mov edi,-100
    lea rsi,[rel caminho]
    xor edx,edx
    syscalln 257
    cmp rax,3
    jne falha
    mov [rel fd],rax
    mov qword [rel fase],1
    syscalln 24
    checar 0
    cmp rbp,0x76543210
    jne falha
    mov rdx,0xaabbccddeeff1122
    movq rax,xmm15
    cmp rax,rdx
    jne falha
    cmp qword [fs:0],0x2468ace0
    jne falha
    pop rax
    checar 0x12344321
    mov rdi,[rel fd]
    lea rsi,[rel buf_filha]
    mov edx,4
    syscalln 0
    checar 4
    cmp dword [rel buf_filha],0x3a534f20 ; " OS:"
    jne falha
    mov rdi,[rel fd]
    syscalln 3
    checar 0
    syscalln 24 ; não troca para pai enquanto bloqueado
    checar 0
    futex fase,1,1 ; chave não privada não acorda espera privada
    checar 0
    futex fase,129,0
    checar 0
    mov qword [rel fase],2
    futex fase,129,1
    checar 1
    futex fase,129,1
    checar 0
    syscalln 24
    checar 0
    xor edi,edi
    syscalln 60
    ud2
falha:
    mov edi,1
    syscalln 231
    ud2
section .rodata
caminho: db "/usuarios/sessao/documentos/furya-fixture.txt",0
msg: db "FURYA64: CLONE YIELD THREADS TLS SSE PILHA FD COMPARTILHADO OK",10,"FURYA64: FUTEX WAIT WAKE CLEAR_CHILD_TID REAIS OK",10,"FURYA64: FUTEX RELATIVO WAKE ANTES PRAZO E TIMEOUT PIT OK",10
msg_fim:
section .data
tls_pai: dq 0x13579bdf
tls_filha: dq 0x2468ace0
ctid_pai: dd 0x11111111
ctid_filha: dd 0x22222222
pid: dq 0
tid_filho: dq 0
fase: dq 0
fd: dq 0
buf_pai: times 8 db 0
buf_filha: times 8 db 0
tempo_invalido: dq 0,1000000000
tempo_zero: dq 0,0
tempo_longo: dq 1,0
tempo_curto: dq 0,30000000
tempo_inicio: dq 0,0
tempo_fim: dq 0,0
section .bss align=4096
pilha_filha: resb 8192
pilha_filha_fim:
section .note.GNU-stack noalloc noexec nowrite progbits
