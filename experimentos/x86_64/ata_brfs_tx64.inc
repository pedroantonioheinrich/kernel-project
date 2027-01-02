; ESCRITA ATA exclusiva do perfil BRFS_TX_TEST. Só disco QEMU sintético
; de 16 MiB com marcador exato + bancos conhecidos; nunca o volume normal.
%define TX_ATUAL 0x3000000
%define TX_NOVO 0x3500000
%define TX_STACK_TOPO 0x3b80000
%define TX_BASE 2048
%define TX_FIM (2048+8320)
%define TX_HASH_ANTIGO 0x7bdfa9ad
section .text
bits 64
; Aguarda término de comando sem BSY nem DRQ, com limite e erro de disco.
ata_tx_aguardar_fim:
    xor edi,edi
    jmp ata_aguardar64

; SysV callback int gravar(ctx,LBA,bytes). Recusa fora do banco zero de teste.
ata_tx_gravar:
    cmp byte [rel brfs_tx_habilitado],1
    jne .falha
    cmp esi,TX_BASE
    jb .falha
    cmp esi,TX_FIM
    jae .falha
    inc dword [rel brfs_tx_escritas]
    cmp byte [rel brfs_tx_interromper],1
    jne .falha_publicacao
    cmp dword [rel brfs_tx_escritas],2
    je .falha ; após invalidar e flush do inativo
    jmp .executar
.falha_publicacao:
    cmp byte [rel brfs_tx_interromper],2
    jne .executar
    cmp dword [rel brfs_tx_escritas],3
    je .falha ; após payload e flush, antes do cabeçalho definitivo
.executar:
    push r12
    push r13
    mov r12d,esi
    mov r13,rdx
    mov [rel ata_diag_lba64],esi
    mov byte [rel ata_diag_op64],0x30
    mov byte [rel ata_diag_fase64],1
    mov dx,0x1f6
    mov al,0xe0
    out dx,al
    call ata_pausa64
    call ata_tx_aguardar_fim
    test eax,eax
    jz .terminar
    mov dx,0x1f2
    mov al,1
    out dx,al
    inc dx
    mov eax,r12d
    out dx,al
    inc dx
    shr eax,8
    out dx,al
    inc dx
    shr eax,8
    out dx,al
    mov dx,0x1f7
    mov al,0x30 ; WRITE SECTORS LBA28, um setor
    out dx,al
    call ata_pausa64
    mov byte [rel ata_diag_fase64],2
    mov edi,1
    call ata_aguardar64
    test eax,eax
    jz .terminar
    mov dx,0x1f0
    mov rsi,r13
    mov ecx,256
    cld
    rep outsw
    call ata_pausa64
    mov byte [rel ata_diag_fase64],3
    call ata_tx_aguardar_fim
.terminar:
    pop r13
    pop r12
    ret
.falha:
    xor eax,eax
    ret

; SysV callback int sincronizar(ctx): FLUSH CACHE ATA real.
ata_tx_sync:
    cmp byte [rel brfs_tx_habilitado],1
    jne .falha
    mov byte [rel ata_diag_op64],0xe7
    mov byte [rel ata_diag_fase64],4
    call ata_tx_aguardar_fim
    test eax,eax
    jz .falha
    mov dx,0x1f7
    mov al,0xe7
    out dx,al
    call ata_pausa64
    mov byte [rel ata_diag_fase64],5
    jmp ata_tx_aguardar_fim
.falha:
    xor eax,eax
    ret

brfs_tx_teste:
    ; Acesso de gravação só se assinatura inteira no setor 0, fixture exata,
    ; geração/banco/bytes/hash e cabeçalho anterior também correspondem.
    xor edi,edi
    xor esi,esi
    lea rdx,[rel brfs_tx_setor]
    call ata_ler64
    test eax,eax
    jz .recusar
    lea rsi,[rel brfs_tx_marca]
    lea rdi,[rel brfs_tx_setor]
    mov ecx,64
    cld
    repe cmpsb
    jne .recusar
    mov al,[rdi]
    cmp al,2
    ja .recusar
    mov [rel brfs_tx_interromper],al
    inc rdi
    xor eax,eax
    mov ecx,447
    repe scasb
    jne .recusar
    cmp dword [abs BRFS_PLANO64],8
    jne .recusar
    cmp dword [abs BRFS_PLANO64+4],1
    jne .recusar
    cmp dword [abs BRFS_PLANO64+8],461
    jne .recusar
    cmp dword [abs BRFS_PLANO64+12],6
    jne .recusar
    cmp dword [abs BRFS_PLANO64+16],TX_HASH_ANTIGO
    jne .recusar
    xor edi,edi
    mov esi,TX_BASE
    lea rdx,[rel brfs_tx_setor]
    call ata_ler64
    test eax,eax
    jz .recusar
    cmp dword [rel brfs_tx_setor],0x33465342
    jne .recusar
    cmp dword [rel brfs_tx_setor+4],7
    jne .recusar
    cmp dword [rel brfs_tx_setor+8],TX_HASH_ANTIGO
    jne .recusar
    cmp dword [rel brfs_tx_setor+12],461
    jne .recusar
    cmp dword [rel brfs_tx_setor+16],6
    jne .recusar
    ; Scratchs e pilha kernel dedicada em RAM tipo 1, fora das regiões
    ; 16-32 pool, 32-40 libc e 40-48 BRFS. Nada é escrito antes da validação.
    mov eax,[rel multiboot_ptr]
    mov ecx,[rax+44]
    mov edx,[rax+48]
    mov edi,7
    call quadros_chamar
    test rax,rax
    jz .sem_ram
    mov byte [rel brfs_tx_habilitado],1
    mov dword [rel brfs_tx_escritas],0
    lea rax,[rel brfs_tx_dados]
    mov [rel brfs_tx_pedido+144],rax
    mov qword [rel brfs_tx_pedido+152],TX_ATUAL
    mov qword [rel brfs_tx_pedido+160],TX_NOVO
    mov qword [rel brfs_tx_pedido+168],BRFS_CAP
    lea rdi,[rel ata_ler64]
    lea rsi,[rel ata_tx_gravar]
    lea rdx,[rel ata_tx_sync]
    xor ecx,ecx
    lea r8,[rel brfs_tx_pedido]
    lea r9,[rel brfs_tx_resultado]
    push rbp
    mov rbp,rsp
    mov rsp,TX_STACK_TOPO
    and rsp,-16
    call brfs_tx_c
    mov rsp,rbp
    pop rbp
    mov byte [rel brfs_tx_habilitado],0
    mov [rel brfs_tx_estado],eax
    cmp byte [rel brfs_tx_interromper],1
    je .espera_falha
    cmp byte [rel brfs_tx_interromper],2
    je .espera_incerto
    cmp eax,1
    jne .erro
    cmp dword [rel brfs_tx_resultado],8
    jne .erro
    cmp dword [rel brfs_tx_resultado+4],9
    jne .erro
    cmp dword [rel brfs_tx_resultado+8],0
    jne .erro
    jmp .remontar
.espera_falha:
    cmp eax,-1
    jne .erro
    cmp dword [rel brfs_tx_escritas],2
    jne .erro
    jmp .remontar
.espera_incerto:
    cmp eax,-2
    jne .erro
    cmp dword [rel brfs_tx_escritas],3
    jne .erro
.remontar:
    lea rdi,[rel ata_ler64]
    xor esi,esi
    mov edx,BRFS_BUFFER
    mov ecx,BRFS_CAP
    lea r8,[abs BRFS_PLANO64]
    push rbp
    mov rbp,rsp
    and rsp,-16
    call brfs_c
    mov rsp,rbp
    pop rbp
    test eax,eax
    jz .erro
    cmp byte [rel brfs_tx_interromper],0
    jne .remontou_antigo
    cmp dword [abs BRFS_PLANO64],9
    jne .erro
    cmp dword [abs BRFS_PLANO64+4],0
    jne .erro
    mov eax,[rel brfs_tx_resultado+12]
    cmp [abs BRFS_PLANO64+8],eax
    jne .erro
    mov eax,[rel brfs_tx_resultado+16]
    cmp [abs BRFS_PLANO64+12],eax
    jne .erro
    mov eax,[rel brfs_tx_resultado+20]
    cmp [abs BRFS_PLANO64+16],eax
    jne .erro
    lea rsi,[rel msg_tx_ok]
    jmp .proteger
.remontou_antigo:
    cmp dword [abs BRFS_PLANO64],8
    jne .erro
    cmp dword [abs BRFS_PLANO64+4],1
    jne .erro
    cmp dword [abs BRFS_PLANO64+16],TX_HASH_ANTIGO
    jne .erro
    lea rsi,[rel msg_tx_recuperado]
    cmp byte [rel brfs_tx_interromper],2
    jne .proteger
    lea rsi,[rel msg_tx_incerto]
.proteger:
    ; Scratchs supervisor RO/NX depois do uso. A pilha ativa já voltou ao kernel.
    lea rbx,[rel pd+(TX_ATUAL/0x200000)*8]
    mov eax,TX_ATUAL+0x81
    bts rax,63
    mov ecx,6
.pde:
    mov [rbx],rax
    add rax,0x200000
    add rbx,8
    loop .pde
    mov rax,cr3
    mov cr3,rax
    call texto64
    mov eax,1
    ret
.recusar:
    lea rsi,[rel msg_tx_recusado]
    call texto64
    mov eax,1
    ret
.sem_ram:
    lea rsi,[rel msg_tx_ram]
    call texto64
    mov eax,1
    ret
.erro:
    mov byte [rel brfs_tx_habilitado],0
    lea rsi,[rel msg_tx_erro]
    call texto64
    mov eax,[rel brfs_tx_estado]
    call tempo_decimal
    xor eax,eax ; não publica montagem não verificada
    ret

align 16
brfs_tx_c: incbin ARQUIVO_BRFS_TX64
section .rodata
brfs_tx_marca: db "BRFS1",0
    times 10 db 0
    db "FURYA-TX-QEMU-ONLY-2027"
    times 64-($-brfs_tx_marca) db 0
brfs_tx_dados: db "FURYA-BRFS3-ATUAL",10
msg_tx_ok db "FURYA64: BRFS TX ATA COMMIT FLUSH RELEITURA OK",10,0
msg_tx_incerto db "FURYA64: BRFS TX ATA PUBLICACAO INCERTA REMONTAGEM ANTIGA OK",10,0
msg_tx_recuperado db "FURYA64: BRFS TX ATA FALHA INJETADA BANCO ATIVO RECUPERADO OK",10,0
msg_tx_recusado db "FURYA64: BRFS TX TESTE RECUSADO POR MARCADOR OU FIXTURE",10,0
msg_tx_ram db "FURYA64: BRFS TX TESTE RECUSADO RAM INSUFICIENTE",10,0
msg_tx_erro db "FURYA64: BRFS TX TESTE ERRO NAO MONTADO STATUS ",0
section .data align=8
brfs_tx_pedido:
    dd 1,8,1,18
.caminho: db "/usuarios/sessao/documentos/relatorio-de-testes-do-kernel.txt",0
    times 64-($-.caminho) db 0
    times 64 db 0
    dq 0,0,0,0 ; dados, atual, novo, cap
section .bss align=8
brfs_tx_setor: resb 512
brfs_tx_resultado: resb 24
brfs_tx_estado: resd 1
brfs_tx_escritas: resd 1
brfs_tx_habilitado: resb 1
brfs_tx_interromper: resb 1
