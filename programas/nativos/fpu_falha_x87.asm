bits 32
org 0x40000000
mov eax,26
int 0x80
test eax,1
jz sem
fninit
fldcw [cw]
fld1
fldz
fdivp st1,st0
fwait
mov ebx,1
jmp sair
sem:
xor ebx,ebx
sair:
xor eax,eax
int 0x80
ud2
cw: dw 0x037b
