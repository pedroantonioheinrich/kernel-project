; APIs de arquivo Win64 próprias, apenas perfil PE26, VFS interna read-only.
; Syscalls privadas 0x46590002..06, sem acesso a host ou armazenamento de escrita.
%define WIN_HANDLE_BASE 0x200

section .text
bits 64
; RDI handle opaco -> RDI FD regular ativo ou CF=1.
win_file_fd:
    cmp rdi,WIN_HANDLE_BASE
    jb .erro
    sub rdi,WIN_HANDLE_BASE
    test edi,3
    jnz .erro
    shr rdi,2
    cmp rdi,3+FD_MAX
    jae .erro
    call fd_validar
    jc .erro
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],VFS_REG
    jne .erro
    clc
    ret
.erro:
    stc
    ret

; CreateFileA: caminho, GENERIC_READ, SHARE_READ, segurança NULL,
; (disposição <<32 | atributos), template NULL.
; GetFileAttributesA/W compartilham os parsers de CreateFileA/W.
; Consulta sem abrir FD, aceita raiz/diretórios. A: ASCII restrito.
win_file_attributes_a:
    cmp qword [rel modo_amplo],1
    jne win_file_nao_suportado
    cmp qword [rel amplo_passo],26
    jne win_file_nao_suportado
    mov r11d,2 ; bit1 consulta, bit0 ASCII=0
    jmp win_file_create.atributos
win_file_attributes_w:
    cmp qword [rel modo_amplo],1
    jne win_file_nao_suportado
    cmp qword [rel amplo_passo],26
    jne win_file_nao_suportado
    mov r11d,3 ; bit0 UTF-16, bit1 consulta de atributos
    jmp win_file_create.atributos
win_file_create_w:
    mov r11d,1
    jmp win_file_create.comum
win_file_create:
    xor r11d,r11d
.comum:
    cmp qword [rel modo_amplo],1
    jne win_file_nao_suportado
    cmp qword [rel amplo_passo],26
    jne win_file_nao_suportado
    mov eax,0x80000000
    cmp rsi,rax
    jne .acesso
    cmp rdx,1
    jne .param
    test r10,r10
    jnz .param
    test r9,r9
    jnz .param
    mov rax,r8
    shr rax,32
    cmp rax,3
    jne .acesso
    test r8d,r8d
    jz .atributos
    cmp r8d,0x80
    jne .param
.atributos:
    test r11d,1
    jnz .wide_prefixo
    mov esi,3
    mov edx,5
    call linux_validar_buffer
    jc .ponteiro
    cmp byte [rdi],'C'
    je .drive
    cmp byte [rdi],'c'
    jne .falha
.drive:
    cmp byte [rdi+1],':'
    jne .falha
    cmp byte [rdi+2],0x5c
    jne .falha
    lea r12,[rdi+3]
    jmp .prefixo_ok
.wide_prefixo:
    mov esi,6
    mov edx,5
    call linux_validar_buffer
    jc .ponteiro
    cmp word [rdi],'C'
    je .wide_drive
    cmp word [rdi],'c'
    jne .falha
.wide_drive:
    cmp word [rdi+2],':'
    jne .falha
    cmp word [rdi+4],0x5c
    jne .falha
    lea r12,[rdi+6]
.prefixo_ok:
    mov r13d,1
    xor r14d,r14d
    xor r15d,r15d
    mov byte [abs VFS_SCRATCH64],'/'
.capturar:
    cmp r13,256
    jae .falha
    mov rdi,r12
    mov esi,1
    test r11d,1
    jz .ler_ptr
    mov esi,2
.ler_ptr:
    mov edx,5
    call linux_validar_buffer
    jc .ponteiro
    test r11d,1
    jnz .wide_unidade
    movzx eax,byte [r12]
    inc r12
    jmp .caractere
.wide_unidade:
    movzx eax,word [r12]
    add r12,2
    cmp eax,0xd800
    jb .caractere
    cmp eax,0xdfff
    ja .caractere
    cmp eax,0xdbff
    ja .unicode_erro
    mov r10d,eax
    mov rdi,r12
    mov esi,2
    mov edx,5
    call linux_validar_buffer
    jc .ponteiro
    movzx eax,word [r12]
    cmp eax,0xdc00
    jb .unicode_erro
    cmp eax,0xdfff
    ja .unicode_erro
    add r12,2
    sub r10d,0xd800
    shl r10d,10
    lea eax,[r10+rax-0xdc00+0x10000]
.caractere:
    test eax,eax
    jz .fim_caminho
    cmp eax,0x5c
    je .separador
    cmp eax,0x20
    jb .falha
    cmp eax,0x7e
    jbe .ascii_validar
    test r11d,1
    jz .falha
    cmp eax,0x7f
    je .falha
    jmp .utf8
.ascii_validar:
    cmp al,'/'
    je .falha
    cmp al,':'
    je .falha
    cmp al,'*'
    je .falha
    cmp al,'?'
    je .falha
    cmp al,0x22
    je .falha
    cmp al,'<'
    je .falha
    cmp al,'>'
    je .falha
    cmp al,'|'
    je .falha
    inc r14
    mov r15d,eax
    jmp .gravar
.separador:
    test r14,r14
    jz .falha
    cmp r15d,'.'
    je .falha
    cmp r15d,' '
    je .falha
    xor r14d,r14d
    mov al,'/'
.gravar:
    mov rbx,VFS_SCRATCH64
    mov [rbx+r13],al
    inc r13
    jmp .capturar
.utf8:
    ; Reserva o comprimento UTF-8 inteiro antes de escrever no scratch.
    mov r15d,eax
    inc r14
    mov r10d,eax
    mov ecx,2
    cmp eax,0x7ff
    jbe .utf8_limite
    inc ecx
    cmp eax,0xffff
    jbe .utf8_limite
    inc ecx
.utf8_limite:
    lea edx,[r13+rcx]
    cmp edx,255
    ja .falha
    cmp ecx,2
    je .utf8_dois
    cmp ecx,3
    je .utf8_tres
    mov eax,r10d
    shr eax,18
    or al,0xf0
    call .utf8_byte
    mov eax,r10d
    shr eax,12
    and al,0x3f
    or al,0x80
    call .utf8_byte
    jmp .utf8_cauda2
.utf8_tres:
    mov eax,r10d
    shr eax,12
    or al,0xe0
    call .utf8_byte
.utf8_cauda2:
    mov eax,r10d
    shr eax,6
    and al,0x3f
    or al,0x80
    call .utf8_byte
    jmp .utf8_cauda
.utf8_dois:
    mov eax,r10d
    shr eax,6
    or al,0xc0
    call .utf8_byte
.utf8_cauda:
    mov eax,r10d
    and al,0x3f
    or al,0x80
    call .utf8_byte
    jmp .capturar
.utf8_byte:
    mov rbx,VFS_SCRATCH64
    mov [rbx+r13],al
    inc r13
    ret
.unicode_erro:
    mov dword [rel win_last_error],1113
    jmp .ret_erro
.fim_caminho:
    test r14,r14
    jnz .ultimo_componente
    test r11d,2
    jz .falha
    cmp r13,1 ; apenas "C:\" raiz, não separador final genérico
    jne .falha
    jmp .resolver_caminho
.ultimo_componente:
    cmp r15d,'.'
    je .falha
    cmp r15d,' '
    je .falha
.resolver_caminho:
    mov r15d,r11d ; preservar modo nas chamadas C
    mov rdx,VFS_SCRATCH64
    mov byte [rdx+r13],0
    xor edi,edi
    mov esi,VFS_ROOT
    mov rcx,r13
    xor r9d,r9d
    call vfs_chamar
    test rax,rax
    js .vfs_erro
    mov r14,rax
    mov rsi,rax
    mov edi,2
    call vfs_chamar
    test r15d,2
    jnz .atributo_tipo
    cmp eax,VFS_REG
    jne .falha
    call fd_abrir_objeto
    test rax,rax
    js .limite_fd
    lea rax,[WIN_HANDLE_BASE+rax*4]
    jmp linux_syscall.retorno
.atributo_tipo:
    cmp eax,VFS_DIR
    je .atributo_dir
    cmp eax,VFS_REG
    jne .falha
    mov eax,1 ; FILE_ATTRIBUTE_READONLY (visão Win64 RO)
    jmp linux_syscall.retorno
.atributo_dir:
    mov eax,0x10 ; FILE_ATTRIBUTE_DIRECTORY
    jmp linux_syscall.retorno
.falha:
    mov dword [rel win_last_error],123
    jmp .ret_erro
.acesso:
    mov dword [rel win_last_error],5
    jmp .ret_erro
.param:
    mov dword [rel win_last_error],87
    jmp .ret_erro
.ponteiro:
    mov dword [rel win_last_error],998
    jmp .ret_erro
.vfs_erro:
    cmp rax,-2
    jne .falha
    mov dword [rel win_last_error],2
    jmp .ret_erro
.limite_fd:
    mov dword [rel win_last_error],4
.ret_erro:
    mov rax,-1
    jmp linux_syscall.retorno

; ReadFile: handle, buffer, DWORD len, DWORD* lidos, OVERLAPPED=NULL.
win_file_read:
    cmp qword [rel modo_amplo],1
    jne win_file_nao_suportado
    cmp qword [rel amplo_passo],26
    jne win_file_nao_suportado
    mov r12,rdi
    mov r13,rsi
    mov r14d,edx
    mov r15,r10
    mov r9,r8
    mov rdi,r15
    mov esi,4
    mov edx,7
    call linux_validar_buffer
    jc .ponteiro
    test r9,r9
    jnz .zero
    cmp r14,4096
    ja .zero
    mov rdi,r12
    call win_file_fd
    jc .zero_handle
    mov r12,rdi
    mov rdi,r13
    mov rsi,r14
    mov edx,7
    call linux_validar_buffer
    jc .zero_ptr
    test r14,r14
    jz .ler
    lea rax,[r13+r14]
    cmp r15,rax
    jae .ler
    lea rax,[r15+4]
    cmp r13,rax
    jb .falha
.ler:
    push r15
    mov rdi,r12
    mov rsi,r13
    mov rdx,r14
    call linux_read
    pop r15
    test rax,rax
    js .zero
    mov [r15],eax
    mov eax,1
    jmp linux_syscall.retorno
.zero:
    mov dword [r15],0
.falha:
    mov dword [rel win_last_error],87
    jmp .ret_erro
.zero_handle:
    mov dword [r15],0
    mov dword [rel win_last_error],6
    jmp .ret_erro
.zero_ptr:
    mov dword [r15],0
.ponteiro:
    mov dword [rel win_last_error],998
.ret_erro:
    xor eax,eax
    jmp linux_syscall.retorno

win_file_close:
    cmp qword [rel modo_amplo],1
    jne win_file_nao_suportado
    cmp qword [rel amplo_passo],26
    jne win_file_nao_suportado
    call win_file_fd
    jc .falha
    call linux_close
    test rax,rax
    jnz .falha
    mov eax,1
    jmp linux_syscall.retorno
.falha:
    mov dword [rel win_last_error],6
    xor eax,eax
    jmp linux_syscall.retorno

; SetFilePointerEx: handle, distância signed64, saída opcional, método DWORD.
win_file_seek:
    cmp qword [rel modo_amplo],1
    jne win_file_nao_suportado
    cmp qword [rel amplo_passo],26
    jne win_file_nao_suportado
    mov r13,rsi
    mov r14,rdx
    mov r15d,r10d
    cmp r15,2
    ja .falha
    call win_file_fd
    jc .handle
    mov r12,rdi
    test r14,r14
    jz .seek
    mov rdi,r14
    mov esi,8
    mov edx,7
    call linux_validar_buffer
    jc .ponteiro
.seek:
    push r14
    mov rdi,r12
    mov rsi,r13
    mov rdx,r15
    call linux_lseek
    pop r14
    test rax,rax
    js .falha
    test r14,r14
    jz .ok
    mov [r14],rax
.ok:
    mov eax,1
    jmp linux_syscall.retorno
.falha:
    mov dword [rel win_last_error],87
    jmp .ret_erro
.handle:
    mov dword [rel win_last_error],6
    jmp .ret_erro
.ponteiro:
    mov dword [rel win_last_error],998
.ret_erro:
    xor eax,eax
    jmp linux_syscall.retorno

; GetFileSizeEx: handle regular vivo + LARGE_INTEGER* RW de 8 bytes.
win_file_size:
    cmp qword [rel modo_amplo],1
    jne win_file_nao_suportado
    cmp qword [rel amplo_passo],26
    jne win_file_nao_suportado
    mov r14,rsi
    call win_file_fd
    jc .handle
    mov rdi,r14
    mov esi,8
    mov edx,7
    call linux_validar_buffer
    jc .ponteiro
    call ramfs_objeto
    mov [r14],r11
    mov eax,1
    jmp linux_syscall.retorno
.falha:
    mov dword [rel win_last_error],87
    jmp .ret_erro
.handle:
    mov dword [rel win_last_error],6
    jmp .ret_erro
.ponteiro:
    mov dword [rel win_last_error],998
.ret_erro:
    xor eax,eax
    jmp linux_syscall.retorno

; GetFileInformationByHandle(handle, BY_HANDLE_FILE_INFORMATION*).
; Estrutura 52 bytes. Identidade real do objeto VFS, tamanho e READONLY;
; tempos não medidos ficam zero, serial opaco do namespace virtual.
win_file_info:
    cmp qword [rel modo_amplo],1
    jne win_file_nao_suportado
    cmp qword [rel amplo_passo],26
    jne win_file_nao_suportado
    mov r14,rsi
    call win_file_fd
    jc .handle
    mov rdi,r14
    mov esi,52
    mov edx,7
    call linux_validar_buffer
    jc .ponteiro
    lea rbx,[rel fd_objeto]
    movzx r13d,byte [rbx+r12]
    call ramfs_objeto
    mov rdi,r14
    xor eax,eax
    mov ecx,13
    cld
    rep stosd
    mov dword [r14],1 ; FILE_ATTRIBUTE_READONLY
    mov dword [r14+28],0x46555259 ; namespace Furya, não serial de disco físico
    mov [r14+36],r11d
    shr r11,32
    mov [r14+32],r11d
    mov dword [r14+40],1 ; objeto regular, sem hardlinks
    mov [r14+48],r13d ; índice baixo, alto zero
    mov eax,1
    jmp linux_syscall.retorno
.handle:
    mov dword [rel win_last_error],6
    jmp .erro
.ponteiro:
    mov dword [rel win_last_error],998
.erro:
    xor eax,eax
    jmp linux_syscall.retorno

win_file_nao_suportado:
    mov rax,-38
    jmp linux_syscall.retorno

; Relógio monotônico de boot (PIT ~100 Hz): 10 ms por tick.
; QPC reporta contador bruto e QPF sua frequência; não inventa precisão.
win_tick_count:
    cmp qword [rel modo_amplo],1
    jne win_file_nao_suportado
    cmp qword [rel amplo_passo],26
    jne win_file_nao_suportado
    imul rax,[rel boot_ticks64],10
    jmp linux_syscall.retorno
win_qpc:
    mov r14,[rel boot_ticks64]
    jmp win_qp_comum
win_qpf:
    mov r14d,100
win_qp_comum:
    cmp qword [rel modo_amplo],1
    jne win_file_nao_suportado
    cmp qword [rel amplo_passo],26
    jne win_file_nao_suportado
    mov esi,8
    mov edx,7
    call linux_validar_buffer
    jc .falha
    mov [rdi],r14
    mov eax,1
    jmp linux_syscall.retorno
.falha:
    mov dword [rel win_last_error],998
    xor eax,eax
    jmp linux_syscall.retorno

win_get_last_error:
    cmp qword [rel modo_amplo],1
    jne win_file_nao_suportado
    cmp qword [rel amplo_passo],26
    jne win_file_nao_suportado
    mov eax,[rel win_last_error]
    jmp linux_syscall.retorno
win_set_last_error:
    cmp qword [rel modo_amplo],1
    jne win_file_nao_suportado
    cmp qword [rel amplo_passo],26
    jne win_file_nao_suportado
    mov [rel win_last_error],edi
    xor eax,eax
    jmp linux_syscall.retorno
; UTC FILETIME: 100 ns desde 1601, resolução efetiva PIT 10 ms.
; RTC validado 1970..2099 e contador monotônico desde a amostra.
win_filetime:
    cmp qword [rel modo_amplo],1
    jne win_file_nao_suportado
    cmp qword [rel amplo_passo],26
    jne win_file_nao_suportado
    mov esi,8
    mov edx,7
    call linux_validar_buffer
    jc .ponteiro
    cmp qword [rel rtc_disponivel],1
    jne .rtc
    imul rax,[rel rtc_epoch],10000000
    mov rdx,116444736000000000
    add rax,rdx
    imul rdx,[rel ticks64],100000
    add rax,rdx
    mov [rdi],rax
    jmp .fim
.ponteiro:
    mov dword [rel win_last_error],998
    jmp .fim
.rtc:
    mov dword [rel win_last_error],1117
.fim:
    xor eax,eax
    jmp linux_syscall.retorno

; Sleep(0..2000 ms) bloqueante no perfil PE de laboratório.
; Não implementar INFINITE sem threads Win64/escalonador compatível.
win_sleep:
    cmp qword [rel modo_amplo],1
    jne win_file_nao_suportado
    cmp qword [rel amplo_passo],26
    jne win_file_nao_suportado
    cmp edi,2000
    ja .invalido
    test edi,edi
    jz .fim
    lea eax,[rdi+9]
    xor edx,edx
    mov ecx,10
    div ecx
    inc eax
    add rax,[rel boot_ticks64]
    mov r12,rax
.espera:
    cli
    cmp [rel boot_ticks64],r12
    jae .fim
    sti
    hlt
    jmp .espera
.invalido:
    mov dword [rel win_last_error],87
.fim:
    xor eax,eax
    jmp linux_syscall.retorno

; SYSTEM_INFO x64: 48 bytes, CPU0 do runtime, faixa virtual do perfil,
; granulação dos slots VirtualAlloc (64 KiB), nível/revisão CPUID realmente lidos.
win_system_info:
    cmp qword [rel modo_amplo],1
    jne win_file_nao_suportado
    cmp qword [rel amplo_passo],26
    jne win_file_nao_suportado
    mov esi,48
    mov edx,7
    call linux_validar_buffer
    jc .ponteiro
    mov dword [rdi],9 ; PROCESSOR_ARCHITECTURE_AMD64 + reservado zero
    mov dword [rdi+4],4096
    mov qword [rdi+8],U_CODIGO
    mov rax,[rel linux_user_fim]
    dec rax
    mov [rdi+16],rax
    mov qword [rdi+24],1
    mov dword [rdi+32],1
    mov dword [rdi+36],8664
    mov dword [rdi+40],65536
    mov eax,1
    cpuid
    mov edx,eax
    mov ecx,eax
    shr ecx,8
    and ecx,15
    mov r8d,ecx
    cmp ecx,15
    jne .familia
    mov eax,edx
    shr eax,20
    and eax,255
    add r8d,eax
.familia:
    mov [rdi+44],r8w
    mov eax,edx
    shr eax,4
    and eax,15
    cmp ecx,6
    je .modelo_ext
    cmp ecx,15
    jne .revisao
.modelo_ext:
    mov ebx,edx
    shr ebx,12
    and ebx,0xf0
    or eax,ebx
.revisao:
    shl eax,8
    and edx,15
    or eax,edx
    mov [rdi+46],ax
    xor eax,eax
    jmp linux_syscall.retorno
.ponteiro:
    mov dword [rel win_last_error],998
    xor eax,eax
    jmp linux_syscall.retorno

; HANDLE de std output/error é dispositivo de caracteres; objeto
; regular VFS é FILE_TYPE_DISK (sem afirmar disco físico). Inválido=0, erro6.
win_file_type:
    cmp qword [rel modo_amplo],1
    jne win_file_nao_suportado
    cmp qword [rel amplo_passo],26
    jne win_file_nao_suportado
    cmp rdi,0x100
    je .char
    cmp rdi,0x104
    je .char
    call win_file_fd
    jc .invalido
    mov eax,1
    jmp linux_syscall.retorno
.char:
    mov eax,2
    jmp linux_syscall.retorno
.invalido:
    mov dword [rel win_last_error],6
    xor eax,eax
    jmp linux_syscall.retorno

section .bss align=4
win_last_error: resd 1


section .text
bits 64
; WriteConsoleW: UTF-16LE validado integralmente antes de emitir UTF-8
; no console serial do perfil PE26. lpNumberOfCharsWritten opcional.
win_console_w:
    cmp qword [rel modo_amplo],1
    jne win_file_nao_suportado
    cmp qword [rel amplo_passo],26
    jne win_file_nao_suportado
    mov r12,rdi
    mov r13,rsi
    mov r14d,edx
    mov r15,r10
    mov r9,r8 ; reservado
    test r15,r15
    jz .param
    mov rdi,r15
    mov esi,4
    mov edx,7
    call linux_validar_buffer
    jc .destino
.param:
    test r9,r9
    jnz .invalido
    cmp r12,0x100
    je .console
    cmp r12,0x104
    jne .handle
.console:
    cmp r14d,2048
    ja .invalido
    test r14d,r14d
    jz .sucesso
    mov rdi,r13
    lea rsi,[r14*2]
    mov edx,5
    call linux_validar_buffer
    jc .fonte
    lea r9,[r13+r14*2] ; fim validado, não pode transbordar
    test r15,r15
    jz .validar
    cmp r15,r9
    jae .validar
    lea rax,[r15+4]
    cmp r13,rax
    jb .sobrepoe
.validar:
    mov rbx,r13
.validar_unidade:
    movzx eax,word [rbx]
    add rbx,2
    cmp eax,0xd800
    jb .validar_proxima
    cmp eax,0xdfff
    ja .validar_proxima
    cmp eax,0xdbff
    ja .unicode
    cmp rbx,r9
    jae .unicode
    movzx eax,word [rbx]
    cmp eax,0xdc00
    jb .unicode
    cmp eax,0xdfff
    ja .unicode
    add rbx,2
.validar_proxima:
    cmp rbx,r9
    jb .validar_unidade
    mov rbx,r13
.uma:
    movzx r11d,word [rbx]
    add rbx,2
    cmp r11d,0xd800
    jb .codificar
    cmp r11d,0xdbff
    ja .codificar
    sub r11d,0xd800
    shl r11d,10
    movzx eax,word [rbx]
    sub eax,0xdc00
    add r11d,eax
    add r11d,0x10000
    add rbx,2
.codificar:
    cmp r11d,0x7f
    jbe .ascii
    cmp r11d,0x7ff
    jbe .dois
    cmp r11d,0xffff
    jbe .tres
    mov eax,r11d
    shr eax,18
    or al,0xf0
    call .byte
    mov eax,r11d
    shr eax,12
    and al,0x3f
    or al,0x80
    call .byte
    jmp .cauda2
.tres:
    mov eax,r11d
    shr eax,12
    or al,0xe0
    call .byte
.cauda2:
    mov eax,r11d
    shr eax,6
    and al,0x3f
    or al,0x80
    call .byte
    jmp .cauda
.dois:
    mov eax,r11d
    shr eax,6
    or al,0xc0
    call .byte
.cauda:
    mov eax,r11d
    and al,0x3f
    or al,0x80
    call .byte
    jmp .proxima
.ascii:
    mov eax,r11d
    call .byte
.proxima:
    cmp rbx,r9
    jb .uma
.sucesso:
    test r15,r15
    jz .sim
    mov [r15],r14d ; unidades UTF-16 de entrada, não bytes UTF-8
.sim:
    mov eax,1
    jmp linux_syscall.retorno
.byte:
    mov cl,al
    mov dx,0x3fd
.espera:
    in al,dx
    test al,0x20
    jz .espera
    mov al,cl
    mov dx,0x3f8
    out dx,al
    ret
.invalido:
    mov eax,87
    jmp .falhar
.handle:
    mov eax,6
    jmp .falhar
.fonte:
    mov eax,998
    jmp .falhar
.unicode:
    mov eax,1113
.falhar:
    test r15,r15
    jz .erro
    mov dword [r15],0
    jmp .erro
.sobrepoe:
    mov eax,87
    jmp .erro
.destino:
    mov eax,998
.erro:
    mov [rel win_last_error],eax
    xor eax,eax
    jmp linux_syscall.retorno
