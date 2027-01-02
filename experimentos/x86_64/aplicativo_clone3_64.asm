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
%macro clone3 0
    lea rdi,[rel argumentos]
    mov esi,88
    syscalln 435
%endmacro
section .text
_start:
    syscalln 39
    mov [rel pid],rax
    ; Um guard e duas páginas de stack, inicialmente PROT_NONE.
    xor edi,edi
    mov esi,12288
    xor edx,edx
    mov r10d,0x22
    mov r8,-1
    xor r9d,r9d
    syscalln 9
    test rax,rax
    js falha
    mov [rel guarda],rax
    add rax,4096
    mov [rel argumentos+40],rax
    mov rdi,rax
    mov esi,8192
    mov edx,3
    syscalln 10
    checar 0
    ; Alocação imediatamente adjacente, mas de outro grupo.
    xor edi,edi
    mov esi,4096
    mov edx,3
    mov r10d,0x22
    mov r8,-1
    xor r9d,r9d
    syscalln 9
    mov rdx,[rel guarda]
    add rdx,12288
    cmp rax,rdx
    jne falha
    mov [rel adjacente],rax
    mov edi,0x1002
    lea rsi,[rel tls_pai]
    syscalln 158
    checar 0
    lea rax,[rel tid]
    mov [rel argumentos+16],rax
    mov [rel argumentos+24],rax
    lea rax,[rel tls_filho]
    mov [rel argumentos+56],rax
    lea rdi,[rel argumentos]
    mov esi,87
    syscalln 435
    checar -22
    mov edi,0x100000
    mov esi,88
    syscalln 435
    checar -14
    mov qword [rel argumentos+24],0x100000
    clone3
    checar -14
    cmp dword [rel tid],0x11223344
    jne falha
    lea rax,[rel tid]
    mov [rel argumentos+24],rax
    mov rdi,[rel guarda]
    mov esi,4096
    mov edx,3
    syscalln 10
    checar 0
    clone3
    checar -14 ; guard não protegido
    mov rdi,[rel guarda]
    mov esi,4096
    xor edx,edx
    syscalln 10
    checar 0
    mov rax,[rel argumentos+40]
    mov [rel topo],rax
    add qword [rel topo],8192
    mov rbp,0x13371337
    mov rax,0x123456789abcdef0
    movq xmm15,rax
    clone3
    test rax,rax
    jz filho
    cmp eax,[rel tid]
    jne falha
    mov [rel tid_esperado],eax
    mov rdi,[rel guarda]
    mov esi,12288
    syscalln 11
    checar -16 ; stack/guard de thread viva não pode ser removida
    mov rdi,[rel guarda]
    mov esi,12288
    mov edx,16384
    mov r10d,1
    syscalln 25
    checar -16 ; mremap também preserva stack/guard viva
    mov rdi,[rel guarda]
    mov esi,4096
    mov edx,3
    syscalln 10
    checar -16
    mov rdi,[rel argumentos+40]
    mov esi,8192
    xor edx,edx
    syscalln 10
    checar -16
    mov rdi,[rel guarda]
    mov esi,4096
    mov edx,3
    mov r10d,0x32
    mov r8,-1
    xor r9d,r9d
    syscalln 9
    checar -16
    mov rdi,[rel adjacente]
    mov esi,4096
    mov edx,1
    syscalln 10
    checar 0
    mov rdi,[rel adjacente]
    mov esi,4096
    syscalln 11
    checar 0 ; o grupo vizinho não é bloqueado
    lea rdi,[rel tid]
    xor esi,esi
    mov edx,[rel tid_esperado]
    xor r10d,r10d
    syscalln 202
    checar 0
    cmp dword [rel tid],0
    jne falha
    cmp qword [rel fase],1
    jne falha
    cmp rbp,0x13371337
    jne falha
    movq rax,xmm15
    mov rdx,0x123456789abcdef0
    cmp rax,rdx
    jne falha
    cmp qword [fs:0],0x12345678
    jne falha
    mov edi,0x1003
    mov rsi,[rel guarda]
    syscalln 158
    checar -14 ; guard ainda não acessível
    mov rdi,[rel guarda]
    mov esi,12288
    syscalln 11
    checar 0
    mov edi,1
    lea rsi,[rel msg]
    mov edx,msg_fim-msg
    syscalln 1
    checar msg_fim-msg
    xor edi,edi
    syscalln 60
    ud2
filho:
    cmp rsp,[rel topo]
    jne falha
    cmp rbp,0x13371337
    jne falha
    cmp qword [fs:0],0x17654321
    jne falha
    movq rax,xmm15
    mov rdx,0x123456789abcdef0
    cmp rax,rdx
    jne falha
    mov rbp,0x99887766
    movq xmm15,rbp
    syscalln 39
    cmp rax,[rel pid]
    jne falha
    syscalln 186
    cmp eax,[rel tid_esperado]
    jne falha
    push qword 0x12344321
    pop rax
    checar 0x12344321
    mov qword [rel fase],1
    xor edi,edi
    syscalln 60 ; kernel deve zerar ctid configurado pelo clone3
    ud2
falha:
    mov edi,1
    syscalln 231
    ud2
section .rodata
msg: db "FURYA64: CLONE3 STACK MMAP GUARDA TID FUTEX E BLOQUEIOS OK",10
msg_fim:
section .data align=8
argumentos:
    dq 0x3d0f00,0,0,0,0,0,8192,0,0,0,0
tls_pai: dq 0x12345678
tls_filho: dq 0x17654321
pid: dq 0
guarda: dq 0
adjacente: dq 0
topo: dq 0
fase: dq 0
tid: dd 0x11223344
tid_esperado: dd 0
section .note.GNU-stack noalloc noexec nowrite progbits
