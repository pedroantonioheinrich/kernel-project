bits 32
org 0x40000000
; Apenas o teste de CPU sem suporte deve executar esta instrução.
fninit
xor eax,eax
mov ebx,1
int 0x80
ud2
