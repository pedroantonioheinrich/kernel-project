; Obtém mapa de RAM Multiboot e confirma quadros físicos reais no QEMU.
section .text
bits 64
quadros_iniciar:
    cmp dword [rel multiboot_magia],0x2badb002
    jne .sem_mapa
    mov eax,[rel multiboot_ptr]
    ; O laboratório tem identidade supervisor segura antes dos 4 MiB.
    cmp rax,0x1000
    jb .sem_mapa
    cmp rax,0x1fff00
    ja .sem_mapa
    test dword [rax],1<<6
    jz .sem_mapa
    test dword [rax],1<<3
    jz .sem_modulos
    cmp dword [rax+20],0
    jne .sem_mapa
.sem_modulos:
    mov ecx,[rax+44] ; tamanho mmap
    mov edx,[rax+48] ; endereço mmap
    cmp rdx,0x1000
    jb .sem_mapa
    cmp rcx,4096
    ja .sem_mapa
    lea rax,[rdx+rcx]
    cmp rax,0x200000
    ja .sem_mapa
    xor edi,edi
    call quadros_chamar
    test rax,rax
    jz .sem_mapa
    lea rsi,[rel msg_quadros_mapa]
    call texto64
    ret
.sem_mapa:
    lea rsi,[rel msg_quadros_sem_mapa]
    call texto64
    jmp parar64

; op RDI, a RDX, b RCX. ABI freestanding AMD64.
quadros_chamar:
    push rbp
    mov rbp,rsp
    and rsp,-16
    lea rsi,[rel quadros_estado]
    call quadros_c
    mov rsp,rbp
    pop rbp
    ret

quadros_alocar:
    mov edi,1
    xor edx,edx
    xor ecx,ecx
    call quadros_chamar
    test rax,rax
    jz .fim
    ; Quadros de RAM identitariamente mapeada, sempre zera antes de usar.
    push rax
    mov rdi,rax
    xor eax,eax
    mov ecx,512
    cld
    rep stosq
    pop rax
.fim:
    ret

quadros_liberar:
    mov edi,2
    xor ecx,ecx
    jmp quadros_chamar

quadros_testar:
    call quadros_iniciar
    call quadros_alocar
    cmp rax,0x1000000
    jne falha64
    mov r12,rax
    call quadros_alocar
    cmp rax,0x1001000
    jne falha64
    mov r13,rax
    mov qword [r12],0x12345678
    mov eax,0x87654321
    mov [r13],rax
    mov rdx,r12
    call quadros_liberar
    cmp rax,1
    jne falha64
    mov rdx,r12
    call quadros_liberar
    test rax,rax
    jnz falha64
    call quadros_alocar
    cmp rax,r12
    jne falha64
    cmp qword [rax],0
    jne falha64
    mov rdi,rax
    xor eax,eax
    mov ecx,512
    repe scasq
    jne falha64
    mov eax,0x87654321
    cmp [r13],rax
    jne falha64
    mov rdx,r12
    call quadros_liberar
    cmp rax,1
    jne falha64
    mov rdx,r13
    call quadros_liberar
    cmp rax,1
    jne falha64
    mov edi,3
    call quadros_chamar
    cmp rax,4096
    jne falha64
    lea rsi,[rel msg_quadros]
    call texto64
    ret

align 16
quadros_c:
    incbin ARQUIVO_QUADROS64

section .rodata
msg_quadros_mapa db "FURYA64: MAPA MULTIBOOT RAM TIPO 1 16 MIB OK",10,0
msg_quadros_sem_mapa db "FURYA64: MAPA RAM INSUFICIENTE, PARADA SEGURA",10,0
msg_quadros db "FURYA64: 4096 QUADROS FISICOS ALOCAR ZERAR REUSAR LIBERAR OK",10,0
section .data align=4
multiboot_magia dd 0
multiboot_ptr dd 0
section .bss align=8
quadros_estado: resq 65

section .text
bits 64
; Injeta pressão física real: deixa um quadro e solicita dois, verifica rollback.
; A reserva é apenas do laboratório, não é disponibilizada a processos.
quadros_rollback_testar:
    call linux_configurar_padrao
    mov r12,0x1000000
.reservar:
    mov edi,1
    call quadros_chamar
    cmp rax,r12
    jne falha64
    add r12,4096
    cmp r12,0x1fff000
    jb .reservar
    mov edi,3
    call quadros_chamar
    cmp rax,1
    jne falha64
    xor edi,edi
    mov esi,8192
    mov edx,3
    mov r10d,0x22
    mov r8,-1
    xor r9d,r9d
    call linux_mmap
    cmp rax,-12
    jne falha64
    call memoria_linux_final
    mov edi,3
    call quadros_chamar
    cmp rax,1
    jne falha64
    mov edi,U_BRK+8192
    call linux_brk
    cmp rax,U_BRK
    jne falha64
    call runtime_linux_final
    mov edi,3
    call quadros_chamar
    cmp rax,1
    jne falha64
    mov r12,0x1000000
.liberar:
    mov rdx,r12
    call quadros_liberar
    cmp rax,1
    jne falha64
    add r12,4096
    cmp r12,0x1fff000
    jb .liberar
    mov edi,3
    call quadros_chamar
    cmp rax,4096
    jne falha64
    lea rsi,[rel msg_rollback]
    call texto64
    ret

section .rodata
msg_rollback db "FURYA64: EXAUSTAO REAL MMAP BRK ROLLBACK E 4096 LIVRES OK",10,0
