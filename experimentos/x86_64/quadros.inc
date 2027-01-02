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
%ifndef MODULO_LIBC64
    test dword [rax],1<<3
    jz .sem_modulos
    cmp dword [rax+20],0
    jne .sem_mapa
.sem_modulos:
%endif
    mov ecx,[rax+44] ; tamanho mmap
    mov edx,[rax+48] ; endereço mmap
    cmp rdx,0x1000
    jb .sem_mapa
    cmp rcx,4096
    ja .sem_mapa
    lea rax,[rdx+rcx]
    cmp rax,0x200000
    ja .sem_mapa
%ifdef MODULO_LIBC64
    cmp rax,0x9f000
    ja .sem_mapa
    mov [rel modulo_entrada],rdx
    mov [rel modulo_entrada+8],rcx
    mov [rel modulo_entrada+56],rdx
%endif
    xor edi,edi
    call quadros_chamar
    test rax,rax
    jz .sem_mapa
    mov eax,[rel multiboot_ptr]
    mov ecx,[rax+44]
    mov edx,[rax+48]
    mov edi,8 ; reserva 19 páginas RAM tipo 1: temporários, trace e scratch
    call quadros_chamar
    test rax,rax
    jz .sem_mapa
    ; Os planos ELF/PE e BRFS saem da BSS para RAM dedicada.
    ; Validar mapa e PDE antes da cópia do módulo; não zerar a
    ; região até a fonte do módulo estar copiada e conferida.
    mov eax,[rel multiboot_ptr]
    mov ecx,[rax+44]
    mov edx,[rax+48]
    mov edi,16
    call quadros_chamar
    test rax,rax
    jz .sem_mapa
    ; Esta PDE originalmente é identidade supervisor antes de
    ; temporarios_iniciar; impor NX já aqui (a fonte do módulo é dados).
    mov eax,0x200083
    bts rax,63
    mov [rel pd+8],rax
    mov rax,cr3
    mov cr3,rax
%ifdef MODULO_LIBC64
    call modulo_iniciar
%else
    call planos_iniciar64
%endif
%ifdef BRFS_LOCAL64
    mov eax,[rel multiboot_ptr]
    mov ecx,[rax+44]
    mov edx,[rax+48]
%ifdef MODULO_LIBC64
    mov edi,6
%else
    mov edi,5
%endif
    call quadros_chamar
    test rax,rax
    jz .brfs_sem_ram
    call brfs_iniciar
    jmp .brfs_pronto
.brfs_sem_ram:
    lea rsi,[rel msg_brfs_ram]
    call texto64
.brfs_pronto:
%endif
%ifdef RTL64_LOCAL64
    mov eax,[rel multiboot_ptr]
    mov ecx,[rax+44]
    mov edx,[rax+48]
    mov edi,9
    call quadros_chamar
    test rax,rax
    jz .sem_mapa
%endif
    mov eax,[rel multiboot_ptr]
    mov ecx,[rax+44]
    mov edx,[rax+48]
    mov edi,10 ; duas filas socketpair e quatro páginas trace
    call quadros_chamar
    test rax,rax
    jz .sem_mapa
    mov eax,[rel multiboot_ptr]
    mov ecx,[rax+44]
    mov edx,[rax+48]
    mov edi,11 ; pipe 1p, snapshot 1p e tabela de frames 6p
    call quadros_chamar
    test rax,rax
    jz .sem_mapa
%ifdef RTL64_LOCAL64
    mov eax,[rel multiboot_ptr]
    mov ecx,[rax+44]
    mov edx,[rax+48]
    mov edi,12 ; estado e buffers rede, duas páginas supervisor
    call quadros_chamar
    test rax,rax
    jz .sem_mapa
%endif
    mov eax,[rel multiboot_ptr]
    mov ecx,[rax+44]
    mov edx,[rax+48]
    mov edi,13 ; VFS/PIE/planos e três tabelas mmap, treze páginas
    call quadros_chamar
    test rax,rax
    jz .sem_mapa
    mov eax,[rel multiboot_ptr]
    mov ecx,[rax+44]
    mov edx,[rax+48]
    mov edi,14 ; trace ampliado: 8 páginas supervisor RW/NX
    call quadros_chamar
    test rax,rax
    jz .sem_mapa
    mov eax,[rel multiboot_ptr]
    mov ecx,[rax+44]
    mov edx,[rax+48]
    mov edi,15 ; scratch PIE: 4 páginas supervisor RW/NX
    call quadros_chamar
    test rax,rax
    jz .sem_mapa
    ; Só após copiar e validar o módulo do boot, cuja fonte pode ocupar
    ; esta região temporária. Nenhum dado da fonte volta a ser usado.
    call temporarios_iniciar
    call socketpair_iniciar
    mov edi,PIPE_BUFFER64
    mov ecx,32768/8
    xor eax,eax
    cld
    rep stosq
    ; Scratch dos testes de pressão: mapa validado, módulo já copiado,
    ; supervisor RW/NX e fora do pool de quadros.
    mov rax,[rel pd+8]
    bt rax,63
    jnc falha64
    and eax,0x87
    cmp eax,0x83
    jne falha64
%ifdef RTL64_LOCAL64
    mov edi,RTL64_ESTADO
    mov ecx,RTL64_POOL_BYTES/8
    xor eax,eax
    cld
    rep stosq
    lea rsi,[rel msg_rtl64_pool]
    call texto64
%endif
    mov edi,VFS_SCRATCH64
    mov ecx,AUX_SCRATCH_BYTES/8
    xor eax,eax
    cld
    rep stosq
    lea rsi,[rel msg_aux_scratch64]
    call texto64
    mov edi,PIE_SCRATCH64
    mov ecx,PIE_SCRATCH_CAP/8
    xor eax,eax
    cld
    rep stosq
    mov edi,SUP_SCRATCH64
    xor eax,eax
    mov ecx,SUP_SCRATCH_QWORDS
    cld
    rep stosq
    lea rsi,[rel msg_quadros_mapa]
    call texto64
    ret
.sem_mapa:
    lea rsi,[rel msg_quadros_sem_mapa]
    call texto64
    jmp parar64

planos_iniciar64:
    mov rax,[rel pd+8]
    bt rax,63
    jnc falha64
    and eax,0xffe00087 ; base 2 MiB, PS/P/RW, sem U
    cmp eax,0x200083
    jne falha64
    mov edi,AMPLA_PLANO64
    mov ecx,PLANOS_CAP64/8
    xor eax,eax
    cld
    rep stosq
    ret

scratch_final64:
    ; O laboratório terminou; nenhum parser/volume usa mais os planos.
    call planos_iniciar64
    mov edi,AMPLA_PLANO64
    mov ecx,PLANOS_CAP64/8
    xor eax,eax
    cld
    repe scasq
    jne falha64
    lea rsi,[rel msg_planos_limpos64]
    call texto64
    mov edi,PIE_SCRATCH64
    mov ecx,PIE_SCRATCH_CAP/8
    xor eax,eax
    cld
    repe scasq
    jne falha64
    ; As tabelas mmap devem estar vazias ANTES de qualquer limpeza final.
    mov edi,MMAP_GRUPOS64
    mov ecx,24576/8
    xor eax,eax
    cld
    repe scasq
    jne falha64
    lea rsi,[rel msg_mmap_pool_limpo64]
    call texto64
    mov edi,VFS_SCRATCH64
    mov ecx,AUX_SCRATCH_BYTES/8
    xor eax,eax
    cld
    rep stosq
    mov edi,VFS_SCRATCH64
    mov ecx,AUX_SCRATCH_BYTES/8
    repe scasq
    jne falha64
    lea rsi,[rel msg_aux_limpo64]
    call texto64
    ret

%ifdef MODULO_LIBC64
extern kernel_fim64
modulo_iniciar:
    mov eax,[rel multiboot_ptr]
    cmp rax,0x9ef00
    ja .invalido
    mov [rel modulo_entrada+48],rax
    test dword [rax],1<<3
    jz .invalido
    cmp dword [rax+20],1
    jne .invalido
    mov edx,[rax+24]
    cmp rdx,0x1000
    jb .invalido
    cmp rdx,0x9eff0
    ja .invalido
    mov [rel modulo_entrada+40],rdx
    mov eax,[rdx]
    mov [rel modulo_entrada+16],rax
    mov eax,[rdx+4]
    mov [rel modulo_entrada+24],rax
    lea rax,[rel kernel_fim64]
    mov [rel modulo_entrada+32],rax
    mov edi,4
    lea rdx,[rel modulo_entrada]
    xor ecx,ecx
    call quadros_chamar
    test rax,rax
    jz .invalido
    lea rsi,[rel msg_modulo_validado]
    call texto64
    ; PDE 2 normalmente mapeia memória do usuário, não a identidade.
    ; Ainda não houve execução ring3; identidade temporária supervisor.
    cli
    mov r12,[rel pd+16]
    mov qword [rel pd+16],0x400083
    mov rax,cr3
    mov cr3,rax
    mov rsi,[rel modulo_entrada+16]
    mov r13,[rel modulo_entrada+24]
    sub r13,rsi
    mov rcx,r13
    mov edi,0x2000000
    cld
    rep movsb
    mov rsi,[rel modulo_entrada+16]
    mov rcx,r13
    mov edi,0x2000000
    repe cmpsb
    jne falha64
    mov [rel pd+16],r12
    mov rax,cr3
    mov cr3,rax
    ; Destino reservado 32–40 MiB: supervisor, somente leitura e NX.
    lea rbx,[rel pd+16*8]
    mov eax,0x2000081
    bts rax,63
    mov ecx,4
.proteger:
    mov [rbx],rax
    add rax,0x200000
    add rbx,8
    loop .proteger
    mov rax,cr3
    mov cr3,rax
    ; Fonte do módulo já copiada e comparada. Só agora zerar o pool.
    call planos_iniciar64
    ; Verifica ELF real antes de publicar o arquivo do ramfs.
    mov edi,0x2000000
    mov rsi,r13
    mov edx,0x800000
    lea rcx,[abs AMPLA_PLANO64]
    push rbp
    mov rbp,rsp
    and rsp,-16
    call amplo_planejar
    mov rsp,rbp
    pop rbp
    push rax
    lea rsi,[rel msg_modulo_plano]
    call texto64
    pop rax
    push rax
    call tempo_decimal
    pop rax
    test eax,eax
    jnz .invalido
    ; libc.so.6 genuína também pode ter PT_INTERP (executável de versão).
    ; Não se executa este ELF, apenas se valida o mapa e publica os bytes.
    cmp qword [abs AMPLA_PLANO64+64],0
    je .invalido
    mov [rel modulo_tamanho],r13
    ; Hash FNV-1a de todos os bytes (diagnóstico de integridade, não assinatura).
    mov esi,0x2000000
    mov rcx,r13
    mov rax,0xcbf29ce484222325
    mov rdx,0x100000001b3
.hash:
    movzx edi,byte [rsi]
    xor rax,rdi
    imul rax,rdx
    inc rsi
    dec rcx
    jnz .hash
    push rax
    lea rsi,[rel msg_modulo]
    call texto64
    pop rax
    call tempo_decimal
    ret
.invalido:
    xor r12d,r12d
.diag:
    lea rsi,[rel msg_modulo_diag]
    call texto64
    lea rbx,[rel modulo_entrada]
    mov rax,[rbx+r12*8]
    call tempo_decimal
    inc r12
    cmp r12,8
    jb .diag
    lea rsi,[rel msg_modulo_invalido]
    call texto64
    jmp parar64
%endif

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
%ifdef RTL64_LOCAL64
msg_rtl64_pool db "FURYA64: REDE POOL SUPERVISOR RAM RW NX OK",10,0
%endif
msg_aux_scratch64 db "FURYA64: VFS PIE POOL SUPERVISOR RAM RW NX OK",10,0
msg_planos_limpos64 db "FURYA64: PLANOS ELF BRFS SUPERVISOR 12 KIB LIMPOS OK",10,0
msg_aux_limpo64 db "FURYA64: VFS PIE POOL ZERADO OK",10,0
msg_mmap_pool_limpo64 db "FURYA64: MMAP METADADOS SUPERVISOR 24 KIB LIMPOS OK",10,0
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

%ifdef MODULO_LIBC64
section .rodata
msg_modulo db "FURYA64: MODULO LIBC RAMFS RO NX FNV ",0
msg_modulo_validado db "FURYA64: MODULO INTERVALOS VALIDADOS",10,0
msg_modulo_plano db "FURYA64: MODULO PLANO ELF ",0
msg_modulo_diag db "FURYA64: MODULO CAMPO ",0
msg_modulo_invalido db "FURYA64: MODULO LIBC INVALIDO, PARADA SEGURA",10,0
section .bss align=8
modulo_entrada: resq 8
modulo_tamanho: resq 1
%endif
