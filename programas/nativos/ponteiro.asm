bits 32
org 0x40000000
; A chamada deve rejeitar endereços fora da área do usuário.
mov eax,1
mov ebx,0x00100000
mov ecx,16
int 0x80
cmp eax,-14
jne .falha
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
mensagem: db "PONTEIRO: endereco invalido rejeitado.",10
tamanho equ $-mensagem
