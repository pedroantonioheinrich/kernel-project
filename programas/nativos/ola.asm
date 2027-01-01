bits 32
org 0x40000000
mov eax,1
mov ebx,mensagem
mov ecx,tamanho
int 0x80
mov eax,0
xor ebx,ebx
int 0x80
ud2
mensagem: db "Ola! Programa x86 nativo em anel 3.",10
tamanho equ $-mensagem
