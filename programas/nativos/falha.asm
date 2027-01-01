bits 32
org 0x40000000
; Teste benigno da proteção: página do núcleo é somente supervisor.
mov eax,[0x00100000]
mov eax,0
mov ebx,1
int 0x80
ud2
