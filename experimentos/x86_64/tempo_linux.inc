; Relógio da VM: RTC CMOS UTC validado + PIT 100 Hz (~10 ms).
section .text
bits 64

rtc_ler:
    ; AL índice. NMI não é mascarada; IRQs estão desabilitadas durante leitura.
    out 0x70,al
    in al,0x71
    ret

rtc_coletar:
    ; Aguarda fim de atualização por tempo limitado.
    mov ecx,1000000
.uip:
    mov al,0x0a
    call rtc_ler
    test al,0x80
    jz .amostra
    loop .uip
    stc
    ret
.amostra:
    lea rsi,[rel rtc_indices]
    mov ecx,8
.ler:
    lodsb
    call rtc_ler
    stosb
    loop .ler
    mov al,0x0a
    call rtc_ler
    test al,0x80
    jnz .instavel
    clc
    ret
.instavel:
    stc
    ret

tempo_iniciar:
    cld
    mov ebx,8
.tentar:
    lea rdi,[rel rtc_a]
    call rtc_coletar
    jc .novamente
    lea rdi,[rel rtc_b]
    call rtc_coletar
    jc .novamente
    mov rax,[rel rtc_a]
    cmp rax,[rel rtc_b]
    je .converter
.novamente:
    dec ebx
    jnz .tentar
    jmp .sem_rtc
.converter:
    push rbp
    mov rbp,rsp
    and rsp,-16
    lea rdi,[rel rtc_a]
    call rtc_converter
    mov rsp,rbp
    pop rbp
    cmp rax,-1
    je .sem_rtc
    mov [rel rtc_epoch],rax
    mov qword [rel rtc_disponivel],1
    jmp .timer
.sem_rtc:
    mov qword [rel rtc_disponivel],0
.timer:
    mov qword [rel ticks64],0
    call relogio_iniciar
    ret

linux_clock_gettime:
    xor r12d,r12d ; realtime / realtime_coarse
    cmp rdi,0
    je .rtc
    cmp rdi,5
    je .rtc
    mov r12d,1 ; monotonic / raw / coarse do contexto
    cmp rdi,1
    je .id_ok
    cmp rdi,4
    je .id_ok
    cmp rdi,6
    je .id_ok
    cmp rdi,7 ; boottime: contador não reiniciado desde boot
    jne mem_einval
    mov r12d,7
    jmp .id_ok
.rtc:
    cmp qword [rel rtc_disponivel],1
    jne .eio
.id_ok:
    mov rdi,rsi
    mov esi,16
    mov edx,7
    call linux_validar_buffer
    jc .efault
    mov rax,[rel ticks64]
    cmp r12d,7
    jne .fonte_tempo
    mov rax,[rel boot_ticks64]
.fonte_tempo:
    xor edx,edx
    mov ecx,100
    div rcx
    imul rdx,10000000
    test r12,r12
    jnz .gravar
    add rax,[rel rtc_epoch]
.gravar:
    mov [rdi],rax
    mov [rdi+8],rdx
    xor eax,eax
    ret
.efault:
    mov rax,-14
    ret
.eio:
    mov rax,-5
    ret

; Resolução real: 100 Hz PIT. NULL consulta apenas ID.
linux_clock_getres:
    cmp rdi,0
    je .id_ok
    cmp rdi,1
    je .id_ok
    cmp rdi,4
    je .id_ok
    cmp rdi,5
    je .id_ok
    cmp rdi,6
    je .id_ok
    cmp rdi,7
    jne mem_einval
.id_ok:
    test rsi,rsi
    jz .zero
    mov rdi,rsi
    mov esi,16
    mov edx,7
    call linux_validar_buffer
    jc .efault
    mov qword [rdi],0
    mov qword [rdi+8],10000000
.zero:
    xor eax,eax
    ret
.efault:
    mov rax,-14
    ret

; tv e tz opcionais. Validar os dois antes de qualquer gravação.
; UTC, microssegundos em incrementos de 10.000 pelo PIT.
linux_gettimeofday:
    cmp qword [rel rtc_disponivel],1
    jne .eio
    mov r12,rdi
    mov r13,rsi
    test rdi,rdi
    jz .tz
    mov esi,16
    mov edx,7
    call linux_validar_buffer
    jc .efault
.tz:
    test r13,r13
    jz .gravar
    mov rdi,r13
    mov esi,8
    mov edx,7
    call linux_validar_buffer
    jc .efault
.gravar:
    test r12,r12
    jz .gravar_tz
    mov rax,[rel ticks64]
    xor edx,edx
    mov ecx,100
    div rcx
    add rax,[rel rtc_epoch]
    imul rdx,10000
    mov [r12],rax
    mov [r12+8],rdx
.gravar_tz:
    test r13,r13
    jz .zero
    mov qword [r13],0
.zero:
    xor eax,eax
    ret
.efault:
    mov rax,-14
    ret
.eio:
    mov rax,-5
    ret

linux_time:
    cmp qword [rel rtc_disponivel],1
    jne .eio
    test rdi,rdi
    jz .ler
    mov esi,8
    mov edx,7
    call linux_validar_buffer
    jc .efault
.ler:
    mov rax,[rel ticks64]
    xor edx,edx
    mov ecx,100
    div rcx
    add rax,[rel rtc_epoch]
    test rdi,rdi
    jz .fim
    mov [rdi],rax
.fim:
    ret
.efault:
    mov rax,-14
    ret
.eio:
    mov rax,-5
    ret

linux_nanosleep:
    mov r12,rsi ; rem, opcional
    mov esi,16
    mov edx,5
    call linux_validar_buffer
    jc .efault
    mov r13,[rdi]
    mov r14,[rdi+8]
    cmp r13,2 ; intervalo de laboratório limitado
    ja mem_einval
    cmp r14,1000000000
    jae mem_einval
    test r12,r12
    jz .esperar
    mov rdi,r12
    mov esi,16
    mov edx,7
    call linux_validar_buffer
    jc .efault
.esperar:
    mov rax,r14
    add rax,9999999
    xor edx,edx
    mov ecx,10000000
    div rcx
    imul r13,100
    add rax,r13
    jz .ok
    inc rax ; conservador: tick atual pode estar prestes a ocorrer
    add rax,[rel ticks64]
    mov r12,rax
.aguardar:
    cli
    cmp [rel ticks64],r12
    jae .ok
    sti
    hlt
    jmp .aguardar
.ok:
    xor eax,eax
    ret
.efault:
    mov rax,-14
    ret

tempo_final:
    cli
    mov al,0xff
    out 0x21,al
    cmp qword [rel rtc_disponivel],1
    jne falha64
    cmp qword [rel ticks64],3
    jb falha64
    lea rsi,[rel msg_tempo]
    call texto64
    lea rsi,[rel msg_epoch]
    call texto64
    mov rax,[rel rtc_epoch]
    call tempo_decimal
    ret

; Número sem sinal em RAX para diagnóstico serial.
tempo_decimal:
    sub rsp,32
    lea rsi,[rsp+30]
    mov byte [rsi+1],0
    mov byte [rsi],10
    mov ecx,10
.digito:
    xor edx,edx
    div rcx
    add dl,'0'
    dec rsi
    mov [rsi],dl
    test rax,rax
    jnz .digito
    call texto64
    add rsp,32
    ret

align 16
rtc_converter: incbin ARQUIVO_TEMPO64

section .rodata
rtc_indices db 0,2,4,7,8,9,0x32,0x0b
msg_epoch db "FURYA64: RTC EPOCH ",0
msg_tempo db "FURYA64: CLOCK_GETTIME RTC UTC PIT E NANOSLEEP REAIS OK",10,0
section .data align=8
rtc_epoch dq 0
rtc_disponivel dq 0
rtc_a dq 0
rtc_b dq 0
