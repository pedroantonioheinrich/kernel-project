bits 32
org 0x40000000
mov eax,26
int 0x80
test eax,2
jz sem
ldmxcsr [mx]
movss xmm0,[um]
xorps xmm1,xmm1
divss xmm0,xmm1
; Em TCG a exceção SIMD desmascarada pode não ser entregue.
; Confirme o resultado IEEE 754 antes de indicar essa limitação.
movss [0x40001000],xmm0
cmp dword [0x40001000],0x7f800000
jne erro
mov eax,1
mov ebx,mensagem
mov ecx,tamanho
int 0x80
xor ebx,ebx
jmp sair
erro:
mov ebx,1
jmp sair
sem:
xor ebx,ebx
sair:
xor eax,eax
int 0x80
ud2
mx: dd 0x1d80
um: dd 0x3f800000
mensagem: db "FPU SSE: #XM nao entregue; resultado infinito.",10
tamanho equ $-mensagem
