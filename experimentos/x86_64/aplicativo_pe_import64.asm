bits 64
default rel
global demo, demo_iat_pf
section .text code align=16
demo:
    ; Entrada de prova alinhada em 16 bytes; shadow space do chamador.
    test rsp,15
    jnz .falha
    sub rsp,32
    lea rax,[rel demo]
    cmp [rel ponteiro],rax
    jne .falha
    mov ebx,0x11223344
    mov edi,0x55667788
    call [rel iat_pid]
    cmp eax,64 ; PID virtual do processo de referência
    jne .falha
    cmp ebx,0x11223344
    jne .falha
    cmp edi,0x55667788
    jne .falha
    mov r12d,eax
    call [rel iat_pid]
    cmp eax,r12d
    jne .falha
    mov ecx,37 ; código não zero intencional para verificar ABI Win64
    call [rel iat_exit]
    ud2
.falha:
    mov ecx,1
    call [rel iat_exit]
    ud2
demo_iat_pf:
    sub rsp,32
    call [rel iat_pid]
    cmp eax,65
    jne .falha_pf
    mov [rel iat_pid],rax ; deve causar #PF real por escrita em IAT RO
.falha_pf:
    mov ecx,1
    call [rel iat_exit]
    ud2
section .idata$2 data align=4
    dd ilt wrt ..imagebase,0,0,nome_dll wrt ..imagebase,iat_pid wrt ..imagebase
section .idata$3 data align=4
    times 5 dd 0
section .idata$4 data align=8
ilt:
    dd nome_pid wrt ..imagebase,0
    dd nome_exit wrt ..imagebase,0
    dq 0
section .idata$5 data align=8
iat_pid:
    dd nome_pid wrt ..imagebase,0
iat_exit:
    dd nome_exit wrt ..imagebase,0
    dq 0
section .idata$6 data align=2
nome_pid: dw 0
    db "GetCurrentProcessId",0
    align 2,db 0
nome_exit: dw 0
    db "ExitProcess",0
    align 2,db 0
nome_dll: db "KERNEL32.dll",0
section .data data align=8
ponteiro: dq demo
