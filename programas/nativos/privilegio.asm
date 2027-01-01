bits 32
org 0x40000000
; CLI é privilegiada; em anel 3 deve gerar #GP.
cli
mov eax,0
mov ebx,1
int 0x80
ud2
