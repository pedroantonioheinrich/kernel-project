bits 64
default rel
global demo_console
section .text code align=16
%macro preparar 2
    mov rcx,r12
    lea rdx,[rel %1]
    mov r8d,%2
    lea r9,[rel escritos]
    mov qword [rsp+32],0
    mov dword [rel escritos],0xdeadbeef
%endmacro
%macro erro 0
    call [rel iat_write]
    test eax,eax
    jnz falha
    cmp dword [rel escritos],0
    jne falha
%endmacro
demo_console:
    test rsp,15
    jnz falha
    sub rsp,48
    lea rax,[rel demo_console]
    cmp [rel ponteiro],rax
    jne falha
    mov edi,0x11223344
    mov esi,0x55667788
    call [rel iat_pid]
    cmp eax,66
    jne falha
    mov ecx,-11
    call [rel iat_std]
    cmp rax,0x100
    jne falha
    mov r12,rax
    preparar mensagem,mensagem_fim-mensagem
    call [rel iat_write]
    cmp eax,1
    jne falha
    cmp dword [rel escritos],mensagem_fim-mensagem
    jne falha
    cmp edi,0x11223344
    jne falha
    cmp esi,0x55667788
    jne falha
    mov ecx,-12
    call [rel iat_std]
    cmp rax,0x104
    jne falha
    mov r12,rax
    preparar stderr,stderr_fim-stderr
    call [rel iat_write]
    cmp eax,1
    jne falha
    cmp dword [rel escritos],stderr_fim-stderr
    jne falha
    mov ecx,-10
    call [rel iat_std]
    test rax,rax
    jnz falha
    mov ecx,123
    call [rel iat_std]
    cmp rax,-1
    jne falha
    preparar proibida,0
    xor edx,edx
    call [rel iat_write]
    cmp eax,1
    jne falha
    cmp dword [rel escritos],0
    jne falha
    preparar proibida,proibida_fim-proibida
    mov ecx,123
    erro
    preparar proibida,1
    mov edx,0x100000
    erro
    preparar proibida,4097
    erro
    preparar proibida,proibida_fim-proibida
    mov qword [rsp+32],1
    erro
    preparar proibida,proibida_fim-proibida
    lea r9,[rel iat_pid] ; RO
    call [rel iat_write]
    test eax,eax
    jnz falha
    cmp dword [rel escritos],0xdeadbeef
    jne falha
    preparar proibida,proibida_fim-proibida
    xor r9d,r9d
    call [rel iat_write]
    test eax,eax
    jnz falha
    cmp dword [rel escritos],0xdeadbeef
    jne falha
    preparar proibida,4
    lea rdx,[rel escritos] ; ponteiro de resultados sobre os bytes de entrada
    call [rel iat_write]
    test eax,eax
    jnz falha
    cmp dword [rel escritos],0xdeadbeef
    jne falha
    mov ecx,42
    call [rel iat_exit]
    ud2
falha:
    mov ecx,1
    call [rel iat_exit]
    ud2
section .rdata data align=16
mensagem: db "FURYA64: WIN64 STDOUT WRITEFILE REAL",10
mensagem_fim:
stderr: db "FURYA64: WIN64 STDERR WRITEFILE REAL",10
stderr_fim:
proibida: db "FURYA64: ESCRITA WIN64 INDEVIDA",10
proibida_fim:
section .idata$2 data align=4
    dd ilt wrt ..imagebase,0,0,nome_dll wrt ..imagebase,iat_pid wrt ..imagebase
section .idata$3 data align=4
    times 5 dd 0
section .idata$4 data align=8
ilt:
    dd nome_pid wrt ..imagebase,0
    dd nome_exit wrt ..imagebase,0
    dd nome_std wrt ..imagebase,0
    dd nome_write wrt ..imagebase,0
    dq 0
section .idata$5 data align=8
iat_pid: dd nome_pid wrt ..imagebase,0
iat_exit: dd nome_exit wrt ..imagebase,0
iat_std: dd nome_std wrt ..imagebase,0
iat_write: dd nome_write wrt ..imagebase,0
    dq 0
section .idata$6 data align=2
nome_pid: dw 0
    db "GetCurrentProcessId",0
    align 2,db 0
nome_exit: dw 0
    db "ExitProcess",0
    align 2,db 0
nome_std: dw 0
    db "GetStdHandle",0
    align 2,db 0
nome_write: dw 0
    db "WriteFile",0
    align 2,db 0
nome_dll: db "KERNEL32.dll",0
section .data data align=8
ponteiro: dq demo_console
escritos: dd 0
