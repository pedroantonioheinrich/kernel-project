bits 32
org 0x40000000
%define D 0x40001000
mov eax,26
int 0x80
and eax,3
cmp eax,3
jne indisponivel
; Verifique a imagem inicial antes de modificar qualquer registrador.
fxsave [D]
cmp word [D],0x037f
jne falha
cmp byte [D+4],0
jne falha
cmp dword [D+24],0x1f80
jne falha
; Verifica os 8 registradores x87 vazios e os 8 XMM.
mov edi,D+32
mov ecx,64
xor eax,eax
repe scasd
jne falha
; PID, modos de arredondamento e padrões exclusivos da instância.
mov eax,3
int 0x80
mov esi,eax
mov [D+512],eax
and eax,1
shl eax,10
or eax,0x037f
mov [D+516],ax
fldcw [D+516]
mov eax,esi
and eax,1
shl eax,13
or eax,0x1f80
mov [D+520],eax
ldmxcsr [D+520]
mov eax,esi
mov [D+528],eax
not eax
mov [D+532],eax
xor eax,0x12345678
mov [D+536],eax
inc eax
mov [D+540],eax
movups xmm0,[D+528]
fild dword [D+512]
; Troca voluntária e espera; depois, fatias reais do PIT.
mov eax,2
int 0x80
mov eax,12
mov ebx,3
int 0x80
mov eax,4
int 0x80
mov ebp,eax
.loop:
    mov ecx,500000
.busy:
    dec ecx
    jnz .busy
    mov eax,4
    int 0x80
    sub eax,ebp
    cmp eax,40
    jb .loop
fnstcw [D+518]
mov ax,[D+516]
cmp ax,[D+518]
jne falha
stmxcsr [D+524]
mov eax,[D+520]
cmp eax,[D+524]
jne falha
movups [D+544],xmm0
mov esi,D+528
mov edi,D+544
mov ecx,4
repe cmpsd
jne falha
fistp dword [D+560]
mov eax,[D+512]
cmp eax,[D+560]
jne falha
; SSE2, quando anunciado, faz aritmética vetorial de dois doubles.
mov eax,26
int 0x80
test eax,4
jz .sem_sse2
movupd xmm2,[vetor_a]
addpd xmm2,[vetor_b]
movupd [D+576],xmm2
cmp dword [D+576],0
jne falha
cmp dword [D+580],0x40100000
jne falha
cmp dword [D+584],0
jne falha
cmp dword [D+588],0x40140000
jne falha
.sem_sse2:
; Sai com estado sujo para testar a inicialização do próximo processo.
fild dword [D+512]
mov eax,1
mov ebx,sucesso
mov ecx,sucesso_n
int 0x80
xor ebx,ebx
jmp sair
indisponivel:
mov eax,1
mov ebx,sem_fpu
mov ecx,sem_fpu_n
int 0x80
xor ebx,ebx
jmp sair
falha:
mov ebx,1
sair:
xor eax,eax
int 0x80
ud2
sucesso: db "FPU CONTEXTO: x87, XMM, CW e MXCSR preservados.",10
sucesso_n equ $-sucesso
sem_fpu: db "FPU CONTEXTO: CPU sem suporte.",10
sem_fpu_n equ $-sem_fpu

align 16
vetor_a: dq 1.5, 2.0
vetor_b: dq 2.5, 3.0
