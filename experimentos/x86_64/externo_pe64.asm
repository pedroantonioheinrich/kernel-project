bits 64
default rel
global demo
section .text code align=16
demo:
    sub rsp,48
    lea rax,[rel msg]
    cmp [rel ptr],rax
    jne .falha
    mov ecx,-11
    call [rel iat_std]
    cmp rax,0x100
    jne .falha
    mov rcx,rax
    lea rdx,[rel msg]
    mov r8d,msg_fim-msg
    lea r9,[rel escritos]
    mov qword [rsp+32],0
    call [rel iat_write]
    cmp eax,1
    jne .falha
    cmp dword [rel escritos],msg_fim-msg
    jne .falha
    xor ecx,ecx
    jmp .fim
.falha:
    mov ecx,1
.fim:
    call [rel iat_exit]
    ud2
section .rdata data align=16
msg: db "FURYA64: PE EXTERNO BRFS EXECUTADO",10
msg_fim:
section .idata$2 data align=4
    dd ilt wrt ..imagebase,0,0,nome_dll wrt ..imagebase,iat_exit wrt ..imagebase
section .idata$3 data align=4
    times 5 dd 0
section .idata$4 data align=8
ilt:
    dd nome_exit wrt ..imagebase,0
    dd nome_write wrt ..imagebase,0
    dd nome_std wrt ..imagebase,0
    dq 0
section .idata$5 data align=8
iat_exit: dd nome_exit wrt ..imagebase,0
iat_write: dd nome_write wrt ..imagebase,0
iat_std: dd nome_std wrt ..imagebase,0
    dq 0
section .idata$6 data align=2
nome_exit: dw 0
    db "ExitProcess",0
    align 2,db 0
nome_write: dw 0
    db "WriteFile",0
    align 2,db 0
nome_std: dw 0
    db "GetStdHandle",0
    align 2,db 0
nome_dll: db "KERNEL32.dll",0
section .data data align=8
ptr: dq msg
escritos: dd 0
