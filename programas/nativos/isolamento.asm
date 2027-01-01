bits 32
org 0x40000000
; Cada instância grava seu próprio PID no mesmo endereço virtual.
mov eax,3
int 0x80
mov [0x40001000],eax
mov esi,eax
mov eax,4
int 0x80
mov edi,eax
.loop:
    mov ecx,500000
.espera:
    dec ecx
    jnz .espera
    cmp [0x40001000],esi
    jne .falha
    mov eax,4
    int 0x80
    sub eax,edi
    cmp eax,200
    jb .loop
mov eax,1
mov ebx,mensagem
mov ecx,tamanho
int 0x80
mov eax,0
xor ebx,ebx
int 0x80
.falha:
mov eax,0
mov ebx,1
int 0x80
ud2
mensagem: db "ISOLAMENTO: memoria privada intacta.",10
tamanho equ $-mensagem
