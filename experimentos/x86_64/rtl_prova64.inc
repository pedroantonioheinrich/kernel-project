; PCI bus 0 / RTL8139 real em QEMU, DHCP, ARP e ICMP do gateway virtual.
section .text
bits 64
rtl64_testar:
    call relogio_iniciar
%ifdef NET64_LOCAL64
    mov edi,1
%else
    xor edi,edi
%endif
    call rtl64_chamar
    push rax
    cli
    mov al,0xff
    out 0x21,al
    pop rax
    test eax,eax
    js .falhou
    jz .ausente
    cmp dword [rel rtl64_resultado+12],6
%ifdef TCP64_LOCAL64
    jb falha64
%else
    jne falha64
%endif
    cmp dword [rel rtl64_resultado+16],5
    jb falha64
    cmp dword [rel rtl64_resultado+32],0x0f02000a
    jne falha64
    cmp dword [rel rtl64_resultado+36],0
    je falha64
    lea rsi,[rel msg_rtl64]
    call texto64
%ifdef TCP64_LOCAL64
    lea rsi,[rel msg_rtl64_tcp]
    call texto64
%endif
    ret
.ausente:
    lea rsi,[rel msg_rtl64_ausente]
    call texto64
    ret
.falhou:
    push rax
    lea rsi,[rel msg_rtl64_falha]
    call texto64
    pop rax
    neg eax
    call tempo_decimal
    jmp falha64
rtl64_chamar:
    lea rsi,[rel net_ticks64]
    mov edx,0x213000
    lea rcx,[rel rtl64_resultado]
    lea r8,[rel rtl64_req]
    cmp edi,3
    jne .req
    lea r8,[rel rtl64_req_rx]
.req:
    push rbp
    mov rbp,rsp
    and rsp,-16
    call rtl64_c
    mov rsp,rbp
    pop rbp
    ret
rtl64_final:
    ; Teste de expiração controlada: não esperar 24h da lease QEMU.
    ; A rotina operacional detecta a expiração e encerra DMA.
    cmp byte [rel rtl64_resultado+54],1
    jne .fechar
    mov edi,6
    call rtl64_chamar
    cmp eax,1
    jne falha64
    mov edi,5
    call rtl64_chamar
    cmp eax,-100
    jne falha64
    cmp byte [rel rtl64_resultado+54],0
    jne falha64
    lea rsi,[rel msg_rtl64_lease]
    call texto64
.fechar:
    mov edi,4
    call rtl64_chamar
    test eax,eax
    jnz falha64
    ret
align 16
rtl64_c: incbin ARQUIVO_RTL64
section .rodata
msg_rtl64 db "FURYA64: PCI RTL8139 DMA DHCP DORA ARP ICMP UDP TFTP GATEWAY VIRTUAL OK",10,0
msg_rtl64_ausente db "FURYA64: PCI RTL8139 AUSENTE SEM DMA OK",10,0
%ifdef TCP64_LOCAL64
msg_rtl64_tcp db "FURYA64: TCP HTTP VIRTUAL SYN ACK GET FIN REAL OK",10,0
%endif
msg_rtl64_lease db "FURYA64: DHCP LEASE EXPIRADA DMA DESLIGADO ENETDOWN OK",10,0
msg_rtl64_falha db "FURYA64: RTL8139 FALHA CODIGO ",0
section .bss align=8
%ifdef TCP64_LOCAL64
rtl64_resultado: resb 1200
%else
rtl64_resultado: resb 64
%endif
rtl64_req: resb 520
rtl64_req_rx: resb 520
