; IDT x86-64 e relógio de laboratório (PIC/PIT). Não usados pela ISO estável.
section .text
bits 64

; RDI = vetor, RSI = endereço do handler, DL = atributos do gate.
idt_gate:
    lea rax,[rel idt64]
    shl rdi,4
    add rax,rdi
    mov word [rax],si
    mov word [rax+2],0x08
    mov byte [rax+4],0
    mov byte [rax+5],dl
    shr rsi,16
    mov word [rax+6],si
    shr rsi,16
    mov dword [rax+8],esi
    mov dword [rax+12],0
    ret

interrupcoes_iniciar:
    xor ebx,ebx
.todos:
    mov edi,ebx
    lea rsi,[rel excecao_inesperada]
    mov dl,0x8e
    call idt_gate
    inc ebx
    cmp ebx,256
    jb .todos
    mov edi,3
    lea rsi,[rel excecao_bp]
    mov dl,0x8e
    call idt_gate
    mov edi,6
    lea rsi,[rel excecao_ud]
    mov dl,0x8e
    call idt_gate
    mov edi,32
    lea rsi,[rel irq_relogio]
    mov dl,0x8e
    call idt_gate
    lea rax,[rel idt64]
    mov [rel idtr64+2],rax
    lidt [rel idtr64]
    ret

interrupcoes_testar:
    int3
    cmp qword [rel cont_bp],1
    jne falha64
prova_ud:
    ud2
prova_ud_retorno:
    cmp qword [rel cont_ud],1
    jne falha64
    lea rsi,[rel msg_idt]
    call texto64
    ret

excecao_bp:
    inc qword [rel cont_bp]
    iretq

excecao_ud:
    push rax
    mov eax,[rsp+16]
    and eax,3
    cmp eax,3
    jne .prova_antiga
%ifdef PROC_PREEMPT64
    cmp byte [rel pp_ativo],1
    jne .amplo
    mov edi,6
    mov rsi,[rsp+8]
    xor edx,edx
    xor ecx,ecx
    jmp pp_falta
.amplo:
%endif
    cmp qword [rel modo_amplo],1
    jne excecao_inesperada
    mov rax,[rsp+8]
    mov [rel linux_falta_rip],rax
    mov qword [rel linux_falta_vetor],6
    jmp amplo_retorno
.prova_antiga:
    lea rax,[rel prova_ud]
    cmp [rsp+8],rax
    jne excecao_inesperada
    lea rax,[rel prova_ud_retorno]
    mov [rsp+8],rax
    inc qword [rel cont_ud]
    pop rax
    iretq

excecao_inesperada:
    cli
    lea rsi,[rel msg_excecao]
    call texto64
    jmp parar64

; Remapeia PIC para vetores 32..47 e deixa somente IRQ0 habilitada.
relogio_iniciar:
    mov al,0xff
    out 0x21,al
    out 0xa1,al
    mov al,0x11
    out 0x20,al
    out 0xa0,al
    mov al,0x20
    out 0x21,al
    mov al,0x28
    out 0xa1,al
    mov al,4
    out 0x21,al
    mov al,2
    out 0xa1,al
    mov al,1
    out 0x21,al
    out 0xa1,al
    mov al,0xfe
    out 0x21,al
    mov al,0xff
    out 0xa1,al
    ; PIT canal 0, modo 2, divisor 11932 (~100 Hz).
    mov al,0x34
    out 0x43,al
    mov ax,11932
    out 0x40,al
    mov al,ah
    out 0x40,al
    ret

irq_relogio:
    push rax
    inc qword [rel ticks64]
%ifdef RTL64_LOCAL64
    inc qword [rel net_ticks64]
%endif
    mov al,0x20
    out 0x20,al
%ifdef PROC_PREEMPT64
    test byte [rsp+16],3
    jz .pp_normal
    cmp byte [rel pp_ativo],1
    jne .pp_normal
    cmp byte [rel pp_vivos],3
    jne .pp_normal
    test byte [rel ticks64],1
    jnz .pp_normal
    pop rax
    jmp pp_irq
.pp_normal:
%endif
%ifdef PREEMPT_LOCAL64
    test byte [rsp+16],3 ; CS no quadro (RAX salvo)
    jz .normal
    cmp byte [rel thread_preemptivo],1
    jne .normal
    cmp byte [rel thread_ativo],0
    je .normal
    test byte [rel ticks64],1 ; quantum aproximado de 20 ms
    jnz .normal
    pop rax
    jmp thread_irq_preempt
.normal:
%endif
    pop rax
    iretq

relogio_testar:
    call relogio_iniciar
.esperar:
    cli
    cmp qword [rel ticks64],5
    jae .ok
    sti
    hlt
    jmp .esperar
.ok:
    mov al,0xff
    out 0x21,al
    lea rsi,[rel msg_timer]
    call texto64
    ret

section .rodata
msg_idt db "FURYA64: IDT INT3 E UD2 COM RETORNO OK",10,0
msg_timer db "FURYA64: IRQ0 PIT 5 TICKS OK",10,0
msg_excecao db "FURYA64: EXCECAO INESPERADA, PARADA SEGURA",10,0

section .data align=16
idtr64:
    dw 256*16-1
    dq 0
align 8
cont_bp dq 0
cont_ud dq 0
ticks64 dq 0
%ifdef RTL64_LOCAL64
net_ticks64 dq 0 ; monotônico de boot, não reinicia com runtime Linux
%endif

section .bss align=16
idt64: resb 256*16
