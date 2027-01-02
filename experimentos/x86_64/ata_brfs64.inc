; Perfil opt-in de laboratório, somente leitura ATA PIO primário mestre.
; Nunca emite WRITE, FLUSH ou comandos de alteração de configuração do disco.
%ifdef MODULO_LIBC64
%define BRFS_BUFFER 0x2800000
%else
%define BRFS_BUFFER 0x2000000
%endif
%define BRFS_CAP (8319*512)
%define BRFS_SETORES 32768
section .text
bits 64
ata_pausa64:
    mov dx,0x3f6
    in al,dx
    in al,dx
    in al,dx
    in al,dx
    ret
; EDI=1 requer DRQ; EDI=0 requer DRQ limpo. IRQs estão mascaradas
; neste boot, portanto o limite é polling, não ticks PIT. Não reenviar comando.
ata_aguardar64:
    mov ecx,20000000
    mov dx,0x1f7
.loop:
    in al,dx
    test al,al
    jz .nao
    cmp al,0xff
    je .nao
    test al,0x80
    jnz .proximo
    test al,0x21
    jnz .nao
    test edi,edi
    jz .sem_dados
    test al,8
    jnz .sim
    jmp .proximo
.sem_dados:
    test al,8
    jz .sim
.proximo:
    dec ecx
    jnz .loop
.nao:
    mov [rel ata_diag_status64],al
    mov eax,[rel ata_diag_lba64]
    mov [rel ata_diag_lba_falha64],eax
    mov al,[rel ata_diag_op64]
    mov [rel ata_diag_op_falha64],al
    mov al,[rel ata_diag_fase64]
    mov [rel ata_diag_fase_falha64],al
    mov byte [rel ata_diag_falha64],1
    xor eax,eax
    ret
.sim:
    mov eax,1
    ret
ata_identificar64:
    mov byte [rel ata_diag_falha64],0
    mov byte [rel ata_diag_op64],0xec
    mov dword [rel ata_diag_lba64],0
    mov byte [rel ata_diag_fase64],1
    mov dx,0x3f6
    mov al,2
    out dx,al
    mov dx,0x1f6
    mov al,0xa0
    out dx,al
    call ata_pausa64
    xor edi,edi
    call ata_aguardar64
    test eax,eax
    jz .falha
    mov dx,0x1f2
    xor eax,eax
    out dx,al
    inc dx
    out dx,al
    inc dx
    out dx,al
    inc dx
    out dx,al
    mov dx,0x1f7
    mov al,0xec
    out dx,al
    call ata_pausa64
    mov byte [rel ata_diag_fase64],2
    mov edi,1
    call ata_aguardar64
    test eax,eax
    jz .falha
    xor r9d,r9d
    xor r10d,r10d
    xor r11d,r11d
    mov dx,0x1f0
.palavra:
    in ax,dx
    cmp r9d,49
    jne .nao_lba
    movzx r11d,ax
.nao_lba:
    cmp r9d,60
    jne .nao_baixa
    movzx r10d,ax
.nao_baixa:
    cmp r9d,61
    jne .proxima
    movzx eax,ax
    shl eax,16
    or r10d,eax
.proxima:
    inc r9d
    cmp r9d,256
    jb .palavra
    call ata_pausa64
    mov byte [rel ata_diag_fase64],3
    xor edi,edi
    call ata_aguardar64
    test eax,eax
    jz .falha
    test r11d,1<<9
    jz .falha
    cmp r10d,BRFS_SETORES
    jne .falha ; somente geometria exata da imagem virtual BRFS3
    mov eax,1
    ret
.falha:
    xor eax,eax
    ret

; SysV callback int ler(void*,uint32_t LBA,byte *destino).
ata_ler64:
    test rdx,rdx
    jz .falha
    cmp esi,BRFS_SETORES
    jae .falha
    push r12
    push r13
    sub rsp,512
    mov r12d,esi
    mov r13,rdx
    mov [rel ata_diag_lba64],esi
    mov byte [rel ata_diag_op64],0x20
    mov byte [rel ata_diag_fase64],1
    mov dx,0x1f6
    mov al,0xe0
    out dx,al
    call ata_pausa64
    xor edi,edi
    call ata_aguardar64
    test eax,eax
    jz .terminou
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
    mov al,0x20
    out dx,al
    call ata_pausa64
    mov byte [rel ata_diag_fase64],2
    mov edi,1
    call ata_aguardar64
    test eax,eax
    jz .terminou
    mov dx,0x1f0
    mov rdi,rsp
    mov ecx,256
    cld
    rep insw
    call ata_pausa64
    mov byte [rel ata_diag_fase64],3
    xor edi,edi
    call ata_aguardar64
    test eax,eax
    jz .terminou
    mov rsi,rsp
    mov rdi,r13
    mov ecx,64
    rep movsq
.terminou:
    add rsp,512
    pop r13
    pop r12
    ret
.falha:
    xor eax,eax
    ret

brfs_iniciar:
    call ata_identificar64
    test eax,eax
    jz .ausente
    lea rdi,[rel ata_ler64]
    xor esi,esi
    mov edx,BRFS_BUFFER
    mov ecx,BRFS_CAP
    lea r8,[rel brfs_plano]
    push rbp
    mov rbp,rsp
    and rsp,-16
    call brfs_c
    mov rsp,rbp
    pop rbp
    test eax,eax
    jz .ausente
%ifdef BRFS_TX64
    call brfs_tx_teste
    test eax,eax
    jz .ausente
%endif
    ; Payload validado permanece supervisor, somente leitura e NX.
    ; O pool de 4096 quadros termina em 32 MiB, antes do volume.
    lea rbx,[rel pd+(BRFS_BUFFER/0x200000)*8]
    mov eax,BRFS_BUFFER+0x81
    bts rax,63
    mov ecx,4
.proteger:
    mov [rbx],rax
    add rax,0x200000
    add rbx,8
    loop .proteger
    mov rax,cr3
    mov cr3,rax
    mov byte [rel brfs_montado],1
    lea rsi,[rel msg_brfs]
    call texto64
    mov eax,[rel brfs_plano]
    call tempo_decimal
    lea rsi,[rel msg_brfs_banco]
    call texto64
    mov eax,[rel brfs_plano+4]
    call tempo_decimal
    ret
.ausente:
    call ata_diagnostico64
    lea rsi,[rel msg_brfs_ausente]
    call texto64
    ret
; Registro da última falha física; falhas injetadas no modelo não o ativam.
ata_diagnostico64:
    cmp byte [rel ata_diag_falha64],0
    je .fim
    lea rsi,[rel msg_ata_op]
    call texto64
    movzx eax,byte [rel ata_diag_op_falha64]
    call tempo_decimal
    lea rsi,[rel msg_ata_lba]
    call texto64
    mov eax,[rel ata_diag_lba_falha64]
    call tempo_decimal
    lea rsi,[rel msg_ata_fase]
    call texto64
    movzx eax,byte [rel ata_diag_fase_falha64]
    call tempo_decimal
    lea rsi,[rel msg_ata_status]
    call texto64
    movzx eax,byte [rel ata_diag_status64]
    call tempo_decimal
.fim:
    ret
align 16
brfs_c: incbin ARQUIVO_BRFS64
section .rodata
msg_ata_op db "FURYA64: ATA FALHA FISICA OP ",0
msg_ata_lba db "FURYA64: ATA FALHA FISICA LBA ",0
msg_ata_fase db "FURYA64: ATA FALHA FISICA FASE ",0
msg_ata_status db "FURYA64: ATA FALHA FISICA STATUS ",0
msg_brfs db "FURYA64: BRFS3 ATA LEITURA VALIDADO GERACAO ",0
msg_brfs_banco db "FURYA64: BRFS3 BANCO ",0
msg_brfs_ausente db "FURYA64: BRFS3 AUSENTE OU INVALIDO, NAO MONTADO",10,0
msg_brfs_ram db "FURYA64: BRFS3 RAM SUPERVISOR INSUFICIENTE, NAO MONTADO",10,0
section .bss align=8
brfs_plano: resb 5144
brfs_montado: resb 1
ata_diag_falha64: resb 1
ata_diag_status64: resb 1
ata_diag_fase64: resb 1
ata_diag_op64: resb 1
ata_diag_op_falha64: resb 1
ata_diag_fase_falha64: resb 1
alignb 4
ata_diag_lba64: resd 1
ata_diag_lba_falha64: resd 1
