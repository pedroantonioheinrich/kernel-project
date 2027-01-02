; PCI configurado / RTL8139 real em QEMU, DHCP, ARP e ICMP do gateway virtual.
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
    cmp dword [abs RTL64_ESTADO+12],6
%ifdef TCP64_LOCAL64
    jb falha64
%else
    jne falha64
%endif
    cmp dword [abs RTL64_ESTADO+16],5
    jb falha64
    cmp dword [abs RTL64_ESTADO+32],0x0f02000a
    jne falha64
    cmp dword [abs RTL64_ESTADO+36],0
    je falha64
    lea rsi,[rel msg_rtl64_bus]
    call texto64
    mov eax,[abs RTL64_ESTADO+40]
    shr eax,16
    and eax,255
    call tempo_decimal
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
    lea rsi,[rel boot_ticks64]
    mov edx,0x213000
    lea rcx,[abs RTL64_ESTADO]
    lea r8,[abs RTL64_REQ]
    cmp edi,3
    jne .req
    lea r8,[abs RTL64_REQ_RX]
.req:
    push rbp
    mov rbp,rsp
    and rsp,-16
    call rtl64_c
    mov rsp,rbp
    pop rbp
    ret
%ifdef NET64_LOCAL64
rtl64_renovar_idle:
    cmp byte [rel udp64_aberto],0
    jne .ret
%ifdef TCP64_LOCAL64
    cmp byte [rel tcp64_aberto],0
    jne .ret
%endif
    push rsi
    mov edi,18
    call rtl64_chamar
    pop rsi
.ret:
    ret
%endif
rtl64_final:
    ; Teste de expiração controlada: não esperar 24h da lease QEMU.
    ; A rotina operacional detecta a expiração e encerra DMA.
    cmp byte [abs RTL64_ESTADO+54],1
    jne .fechar
%ifdef TCP64_RETRY_LOCAL64
    mov edi,17
    call rtl64_chamar
    cmp eax,1
    jne falha64
    lea rsi,[rel msg_rtl64_retry]
    call texto64
%endif
%ifdef NET64_LOCAL64
    cmp byte [rel udp64_aberto],0
    jne falha64
%ifdef TCP64_LOCAL64
    cmp byte [rel tcp64_aberto],0
    jne falha64
%endif
    mov edi,19
    call rtl64_chamar
    cmp eax,1
    jne falha64
    mov edi,18
    call rtl64_chamar
    cmp eax,1
    jne falha64
    lea rsi,[rel msg_rtl64_renovada]
    call texto64
%endif
    mov edi,6
    call rtl64_chamar
    cmp eax,1
    jne falha64
    mov edi,5
    call rtl64_chamar
    cmp eax,-100
    jne falha64
    cmp byte [abs RTL64_ESTADO+54],0
    jne falha64
    lea rsi,[rel msg_rtl64_lease]
    call texto64
.fechar:
    mov edi,4
    call rtl64_chamar
    test eax,eax
    jnz falha64
    mov edi,RTL64_ESTADO
    mov ecx,RTL64_POOL_BYTES/8
    xor eax,eax
    cld
    rep stosq
    mov edi,RTL64_ESTADO
    mov ecx,RTL64_POOL_BYTES/8
    repe scasq
    jne falha64
    lea rsi,[rel msg_rtl64_limpo]
    call texto64
    ret
align 16
rtl64_c: incbin ARQUIVO_RTL64
section .rodata
msg_rtl64_bus db "FURYA64: RTL PCI BUS ",0
msg_rtl64 db "FURYA64: PCI RTL8139 DMA DHCP DORA ARP ICMP UDP TFTP GATEWAY VIRTUAL OK",10,0
msg_rtl64_ausente db "FURYA64: PCI RTL8139 AUSENTE SEM DMA OK",10,0
%ifdef TCP64_LOCAL64
msg_rtl64_tcp db "FURYA64: TCP HTTP VIRTUAL SYN ACK GET FIN REAL OK",10,0
%endif
%ifdef TCP64_RETRY_LOCAL64
msg_rtl64_retry db "FURYA64: TCP SYN DESCARTE INJETADO RETRANSMISSAO REAL OK",10,0
%endif
%ifdef NET64_LOCAL64
msg_rtl64_renovada db "FURYA64: DHCP RENOVACAO OCIOSA REQUEST ACK MESMO IP OK",10,0
%endif
msg_rtl64_lease db "FURYA64: DHCP LEASE EXPIRADA DMA DESLIGADO ENETDOWN OK",10,0
msg_rtl64_limpo db "FURYA64: REDE POOL SUPERVISOR LIMPO OK",10,0
msg_rtl64_falha db "FURYA64: RTL8139 FALHA CODIGO ",0
%if RTL64_ESTADO+4000 > RTL64_REQ || RTL64_REQ+520 > RTL64_REQ_RX || RTL64_REQ_RX+520 > RTL64_UDP_CACHE || RTL64_UDP_CACHE+4*520 > RTL64_ESTADO+RTL64_POOL_BYTES
%error "Sobreposição no pool de rede"
%endif
