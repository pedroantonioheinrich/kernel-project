bits 32
org 0x40000000
; A página de código não é gravável pelo aplicativo.
mov byte [0x40000000],0x90
mov eax,0
mov ebx,1
int 0x80
ud2
