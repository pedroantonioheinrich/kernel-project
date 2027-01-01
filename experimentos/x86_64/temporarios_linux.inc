; RAM temporária privada por processo. As constantes espelham asserções
; de tamanho/offset de vfs_temporarios64.h. Nunca chama driver ATA/BRFS.
%define TMP_ID 96
%define TMP_MAX 8
%define TMP_CAP 4096
%define TMP_ITEM 4176
%define TMP_DADOS 80
%define TMP_DIR 25
%define TMP_END (TMP_ID+TMP_MAX)
%define TMP_BYTES (TMP_ITEM*TMP_MAX)
%define TMP_BASE 0x200000 ; RAM tipo 1 validada, após copiar módulo Multiboot
section .text
bits 64
temporarios_iniciar:
    ; Página grande identidade supervisor RW/NX, disjunta de código,
    ; espaço de usuário (>=4 MiB) e pool físico (>=16 MiB).
    mov eax,TMP_BASE|0x83
    bts rax,63
    mov [rel pd+8],rax
    mov rax,cr3
    mov cr3,rax
    mov byte [rel temporarios_pronto],1
    call temporarios_reset
    lea rsi,[rel msg_temp_ram]
    call texto64
    ret

temporarios_reset:
    cmp byte [rel temporarios_pronto],1
    jne falha64
    push rax
    push rcx
    push rdi
    mov edi,TMP_BASE
    xor eax,eax
    mov ecx,TMP_BYTES/8
    cld
    rep stosq
    call iov_reset
%ifdef ARQUIVO_GLIBC64
    mov edi,TRACE_BASE64
    mov ecx,TRACE_MAX64*2
    xor eax,eax
    cld
    rep stosq
%endif
    pop rdi
    pop rcx
    pop rax
    ret

; RAX id validado, R10 bytes, R11 tamanho.
temporario_objeto_id:
    cmp eax,TMP_ID
    jb falha64
    cmp eax,TMP_END
    jae falha64
    sub eax,TMP_ID
    imul rax,TMP_ITEM
    mov ebx,TMP_BASE
    add rbx,rax
    cmp byte [rbx+8],1
    je .vivo
    cmp byte [rbx+8],2
    jne falha64
.vivo:
    mov r11,[rbx]
    cmp r11,TMP_CAP
    ja falha64
    lea r10,[rbx+TMP_DADOS]
    ret

; write(fd,buf,count), R12 índice já validado, RDI fd/RSI buf/RDX count.
; Arquivos regulares persistentes permanecem somente leitura.
temporario_write:
    lea rbx,[rel fd_objeto]
    movzx eax,byte [rbx+r12]
    cmp eax,TMP_ID
    jb .ebadf
    cmp eax,TMP_END
    jae .ebadf
    lea rbx,[rel fd_flags]
    mov r13d,[rbx+r12*4]
    test r13d,3
    jz .ebadf
    mov r14,rdx
    test r14,r14
    jz .zero
    sub eax,TMP_ID
    imul rax,TMP_ITEM
    mov r15d,TMP_BASE
    add r15,rax
    cmp byte [r15+8],1
    je .vivo
    cmp byte [r15+8],2
    jne falha64
.vivo:
    cmp qword [r15],TMP_CAP
    ja falha64
    lea rbx,[rel fd_pos]
    mov r10,[rbx+r12*8]
    test r13d,0x400 ; append atômico no escalonador uniprocessador CPL0
    jz .pos
    mov r10,[r15]
.pos:
    cmp r10,TMP_CAP
    jae .enospc
    mov eax,TMP_CAP
    sub rax,r10
    cmp r14,rax
    cmova r14,rax ; escrita parcial no limite da capacidade
    mov rdi,rsi
    mov rsi,r14
    mov edx,5
    call linux_validar_buffer
    jc .efault
    mov rsi,rdi
    lea rdi,[r15+r10+TMP_DADOS]
    mov rcx,r14
    cld
    rep movsb
    add r10,r14
    lea rbx,[rel fd_pos]
    mov [rbx+r12*8],r10
    cmp r10,[r15]
    jbe .ret
    mov [r15],r10
.ret:
    mov rax,r14
    ret
.zero:
    xor eax,eax
    ret
.ebadf:
    mov rax,-9
    ret
.enospc:
    mov rax,-28
    ret
.efault:
    mov rax,-14
    ret

section .rodata
msg_temp_ram db "FURYA64: TEMPORARIOS RAM SUPERVISOR RW NX OK",10,0
section .bss
temporarios_pronto: resb 1
