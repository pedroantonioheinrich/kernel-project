; PCI bus 0 / RTL8139 real em QEMU, DHCP, ARP e ICMP do gateway virtual.
section .text
bits 64
rtl64_testar:
    call relogio_iniciar
    lea rdi,[rel ticks64]
    mov esi,0x213000
    lea rdx,[rel rtl64_resultado]
    push rbp
    mov rbp,rsp
    and rsp,-16
    call rtl64_c
    mov rsp,rbp
    pop rbp
    push rax
    cli
    mov al,0xff
    out 0x21,al
    pop rax
    test eax,eax
    js .falhou
    jz .ausente
    cmp dword [rel rtl64_resultado+12],6
    jne falha64
    cmp dword [rel rtl64_resultado+16],5
    jb falha64
    cmp dword [rel rtl64_resultado+32],0x0f02000a
    jne falha64
    cmp dword [rel rtl64_resultado+36],0
    je falha64
    lea rsi,[rel msg_rtl64]
    call texto64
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
align 16
rtl64_c: incbin ARQUIVO_RTL64
section .rodata
msg_rtl64 db "FURYA64: PCI RTL8139 DMA DHCP DORA ARP ICMP UDP TFTP GATEWAY VIRTUAL OK",10,0
msg_rtl64_ausente db "FURYA64: PCI RTL8139 AUSENTE SEM DMA OK",10,0
msg_rtl64_falha db "FURYA64: RTL8139 FALHA CODIGO ",0
section .bss align=8
rtl64_resultado: resb 40
