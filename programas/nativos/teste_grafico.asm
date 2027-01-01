bits 32
org 0x40000000
; Exercício de validação de argumentos da ABI gráfica em anel 3.
mov eax,8
xor ebx,ebx
mov ecx,0x00010001
xor edx,edx
int 0x80
cmp eax,-13
jne falha
mov eax,7
int 0x80
test eax,eax
jnz falha
mov eax,8
mov ebx,320
mov ecx,0x00010001
mov edx,0xFFFFFF
int 0x80
cmp eax,-22
jne falha
mov eax,11
mov ebx,0x00100000
int 0x80
cmp eax,-14
jne falha
mov eax,11
mov ebx,pedido
int 0x80
cmp eax,-14
jne falha
mov eax,8
mov ebx,(199<<16)|319
mov ecx,0x00020002
mov edx,0x49D6A4
int 0x80
test eax,eax
jnz falha
mov eax,9
int 0x80
test eax,eax
jnz falha
mov eax,1
mov ebx,mensagem
mov ecx,tamanho
int 0x80
mov eax,0
xor ebx,ebx
int 0x80
falha:
mov eax,0
mov ebx,1
int 0x80
ud2
pedido: dd 0,0xFFFFFF,0x00100000,1
mensagem: db "GRAFICO: contexto e ponteiros validados.",10
tamanho equ $-mensagem
