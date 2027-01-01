bits 32
org 0x40000000
; A página abaixo da pilha está ausente.
mov dword [0x40002000],1
mov eax,0
mov ebx,1
int 0x80
ud2
