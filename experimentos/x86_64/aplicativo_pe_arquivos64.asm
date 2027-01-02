bits 64
default rel
global demo_arquivos
%macro abrir_args 2
    lea rcx,[rel %1]
    mov edx,%2
    mov r8d,1
    xor r9d,r9d
    mov qword [rsp+32],3
    mov qword [rsp+40],0x80
    mov qword [rsp+48],0
%endmacro
%macro abrir 2
    abrir_args %1,%2
    call [rel iat_create]
%endmacro
%macro ler_args 1
    mov rcx,r12
    lea rdx,[rel buffer]
    mov r8d,%1
    lea r9,[rel lidos]
    mov qword [rsp+32],0
    mov dword [rel lidos],0xdeadbeef
%endmacro
%macro falha_leitura 0
    call [rel iat_read]
    test eax,eax
    jnz falha
    cmp dword [rel lidos],0
    jne falha
%endmacro
%macro seek_args 2
    mov rcx,r12
    mov rdx,%1
    lea r8,[rel posicao]
    mov r9d,%2
%endmacro
%macro erro_win 1
    call [rel iat_geterr]
    cmp eax,%1
    jne falha
%endmacro
%macro console_args 2
    mov ecx,0x100
    lea rdx,[rel %1]
    mov r8d,%2
    lea r9,[rel lidos]
    mov qword [rsp+32],0
    mov dword [rel lidos],0xdeadbeef
%endmacro
section .text code align=16
demo_arquivos:
    sub rsp,64
    lea rax,[rel demo_arquivos]
    cmp [rel ponteiro],rax
    jne falha
    call [rel iat_pid]
    cmp eax,69
    jne falha
    call [rel iat_tid]
    cmp eax,69
    jne falha
    mov ecx,0x1234
    call [rel iat_seterr]
    erro_win 0x1234
    ; UTF-16 válido (acentos, grego, par surrogate) -> UTF-8 real.
    console_args wide_msg,(wide_msg_fim-wide_msg)/2
    call [rel iat_consolew]
    cmp eax,1
    jne falha
    cmp dword [rel lidos],(wide_msg_fim-wide_msg)/2
    jne falha
    erro_win 0x1234
    console_args wide_op,(wide_op_fim-wide_op)/2
    mov ecx,0x104
    xor r9d,r9d
    call [rel iat_consolew]
    cmp eax,1
    jne falha
    erro_win 0x1234
    console_args wide_invalido,(wide_invalido_fim-wide_invalido)/2
    call [rel iat_consolew]
    test eax,eax
    jnz falha
    cmp dword [rel lidos],0
    jne falha
    erro_win 1113
    console_args wide_msg,1
    mov qword [rsp+32],1
    call [rel iat_consolew]
    test eax,eax
    jnz falha
    erro_win 87
    console_args wide_msg,1
    xor ecx,ecx
    call [rel iat_consolew]
    test eax,eax
    jnz falha
    erro_win 6
    console_args wide_msg,1
    mov edx,0x100000
    call [rel iat_consolew]
    test eax,eax
    jnz falha
    erro_win 998
    console_args wide_msg,1
    mov r9d,0x100000
    call [rel iat_consolew]
    test eax,eax
    jnz falha
    erro_win 998
    console_args wide_msg,4
    lea r9,[rel wide_msg]
    call [rel iat_consolew]
    test eax,eax
    jnz falha
    cmp word [rel wide_msg],'W'
    jne falha
    erro_win 87
    console_args wide_msg,0
    xor edx,edx
    xor r9d,r9d
    call [rel iat_consolew]
    cmp eax,1
    jne falha
    erro_win 87
    xor ecx,ecx
    call [rel iat_close]
    test eax,eax
    jnz falha
    erro_win 6
    mov ecx,0x1234
    call [rel iat_seterr]
    mov ecx,0x100
    call [rel iat_filetype]
    cmp eax,2
    jne falha
    erro_win 0x1234
    mov ecx,0x104
    call [rel iat_filetype]
    cmp eax,2
    jne falha
    mov ecx,0
    call [rel iat_filetype]
    test eax,eax
    jnz falha
    erro_win 6
    mov ecx,0x1234
    call [rel iat_seterr]
    ; SYSTEM_INFO real e mesmo resultado NativeSystemInfo.
    lea rcx,[rel sysinfo]
    call [rel iat_sysinfo]
    erro_win 0x1234
    cmp dword [rel sysinfo],9
    jne falha
    cmp dword [rel sysinfo+4],4096
    jne falha
    cmp qword [rel sysinfo+8],0x400000
    jne falha
    cmp qword [rel sysinfo+16],0xffffff
    jne falha
    cmp qword [rel sysinfo+24],1
    jne falha
    cmp dword [rel sysinfo+32],1
    jne falha
    cmp dword [rel sysinfo+36],8664
    jne falha
    cmp dword [rel sysinfo+40],65536
    jne falha
    cmp word [rel sysinfo+44],0
    je falha
    lea rcx,[rel sysinfo_native]
    call [rel iat_nativeinfo]
    erro_win 0x1234
    lea rsi,[rel sysinfo]
    lea rdi,[rel sysinfo_native]
    mov ecx,48
    cld
    repe cmpsb
    jne falha
    lea rcx,[rel iat_pid]
    call [rel iat_sysinfo]
    erro_win 998
    ; Contador PIT de boot, frequência real e ponteiros inválidos.
    call [rel iat_tick]
    mov [rel tick_ini],rax
    erro_win 998
    lea rcx,[rel frequencia]
    call [rel iat_qpf]
    cmp eax,1
    jne falha
    cmp qword [rel frequencia],100
    jne falha
    mov ecx,0x100000
    call [rel iat_qpf]
    test eax,eax
    jnz falha
    erro_win 998
    lea rcx,[rel contador]
    call [rel iat_qpc]
    cmp eax,1
    jne falha
    lea rcx,[rel iat_pid] ; IAT RO, não pode ser sobrescrita
    call [rel iat_qpc]
    test eax,eax
    jnz falha
    erro_win 998
    call [rel iat_tick]
    cmp rax,[rel tick_ini]
    jb falha
    mov rbx,[rel contador]
    imul rbx,10
    cmp rbx,[rel tick_ini]
    jb falha
    cmp rbx,rax
    ja falha
    lea rcx,[rel contador2]
    call [rel iat_qpc]
    cmp eax,1
    jne falha
    mov rax,[rel contador2]
    cmp rax,[rel contador]
    jb falha
    mov ecx,0x1234
    call [rel iat_seterr]
    lea rcx,[rel filetime1]
    call [rel iat_filetime]
    erro_win 0x1234
    mov rax,116444736000000000
    cmp [rel filetime1],rax
    jb falha
    call [rel iat_tick]
    mov [rel tick_ini],rax
    mov ecx,35
    call [rel iat_sleep]
    call [rel iat_tick]
    sub rax,[rel tick_ini]
    cmp rax,35
    jb falha
    lea rcx,[rel filetime2]
    call [rel iat_filetime]
    erro_win 0x1234
    mov rax,[rel filetime2]
    sub rax,[rel filetime1]
    cmp rax,350000
    jb falha
    mov ecx,0x100000
    call [rel iat_filetime]
    erro_win 998
    mov ecx,-1
    call [rel iat_sleep]
    erro_win 87
    xor ecx,ecx
    call [rel iat_sleep]
    erro_win 87
    ; Sucessos preservam LastError; validação de tempo real e ponteiro.
    abrir caminho_ram,0x40000000
    cmp rax,-1
    jne falha
    erro_win 5
    abrir_args caminho_ram,0x80000000
    mov qword [rsp+32],2 ; CREATE_ALWAYS: recusado, nunca trunca
    call [rel iat_create]
    cmp rax,-1
    jne falha
    abrir_args caminho_ram,0x80000000
    xor r8d,r8d ; compartilhamento não implementado neste perfil
    call [rel iat_create]
    cmp rax,-1
    jne falha
    abrir caminho_escape,0x80000000
    cmp rax,-1
    jne falha
    abrir ausente,0x80000000
    cmp rax,-1
    jne falha
    erro_win 2
    abrir_args caminho_ram,0x80000000
    mov ecx,0x100000
    call [rel iat_create]
    cmp rax,-1
    jne falha
    erro_win 998
    ; GetFileAttributesW: somente consulta, sem consumir FD,
    ; preserva GetLastError em sucesso e devolve DWORD inválido em falha.
    mov ecx,0x3456
    call [rel iat_seterr]
    xor edi,edi
.attr_repetir:
    lea rcx,[rel caminho_wide]
    call [rel iat_attrw]
    cmp eax,1
    jne falha
    inc edi
    cmp edi,20
    jb .attr_repetir
    erro_win 0x3456
    lea rcx,[rel caminho_wide_raiz]
    call [rel iat_attrw]
    cmp eax,0x10
    jne falha
    lea rcx,[rel caminho_wide_diretorio]
    call [rel iat_attrw]
    cmp eax,0x10
    jne falha
    lea rcx,[rel caminho_wide_ausente]
    call [rel iat_attrw]
    cmp eax,-1
    jne falha
    erro_win 2
    lea rcx,[rel caminho_wide_invalido]
    call [rel iat_attrw]
    cmp eax,-1
    jne falha
    erro_win 1113
    lea rcx,[rel caminho_wide_escape]
    call [rel iat_attrw]
    cmp eax,-1
    jne falha
    erro_win 123
    lea rcx,[rel caminho_wide_longo]
    call [rel iat_attrw]
    cmp eax,-1
    jne falha
    erro_win 123
    mov ecx,0x100000
    call [rel iat_attrw]
    cmp eax,-1
    jne falha
    erro_win 998
    ; GetFileAttributesA: mesma consulta RO, no recorte ASCII.
    mov ecx,0x4567
    call [rel iat_seterr]
    lea rcx,[rel caminho_ram]
    call [rel iat_attra]
    cmp eax,1
    jne falha
    lea rcx,[rel caminho_ascii_raiz]
    call [rel iat_attra]
    cmp eax,0x10
    jne falha
    lea rcx,[rel caminho_ascii_dir]
    call [rel iat_attra]
    cmp eax,0x10
    jne falha
    erro_win 0x4567
    lea rcx,[rel ausente]
    call [rel iat_attra]
    cmp eax,-1
    jne falha
    erro_win 2
    lea rcx,[rel caminho_escape]
    call [rel iat_attra]
    cmp eax,-1
    jne falha
    erro_win 123
    lea rcx,[rel caminho_ascii_invalido]
    call [rel iat_attra]
    cmp eax,-1
    jne falha
    erro_win 123
    mov ecx,0x100000
    call [rel iat_attra]
    cmp eax,-1
    jne falha
    erro_win 998
    ; CreateFileW: alias UTF-8 real (acentos + surrogate), handle RO.
    abrir_args caminho_wide,0x80000000
    call [rel iat_createw]
    cmp rax,-1
    je falha
    mov r12,rax
    mov ecx,0x5678
    call [rel iat_seterr]
    mov rcx,r12
    lea rdx,[rel meta_alias]
    call [rel iat_info]
    cmp eax,1
    jne falha
    erro_win 0x5678
    cmp dword [rel meta_alias],1
    jne falha
    cmp dword [rel meta_alias+28],0x46555259
    jne falha
    cmp dword [rel meta_alias+48],0
    je falha
    ler_args 5
    call [rel iat_read]
    test eax,eax
    jz falha
    cmp dword [rel lidos],5
    jne falha
    cmp dword [rel buffer],0x79727546 ; "Fury"
    jne falha
    cmp byte [rel buffer+4],'a'
    jne falha
    mov rcx,r12
    call [rel iat_close]
    test eax,eax
    jz falha
    abrir_args caminho_wide_invalido,0x80000000
    call [rel iat_createw]
    cmp rax,-1
    jne falha
    erro_win 1113
    abrir_args caminho_wide_escape,0x80000000
    call [rel iat_createw]
    cmp rax,-1
    jne falha
    erro_win 123
    abrir_args caminho_wide,0x80000000
    mov ecx,0x100000
    call [rel iat_createw]
    cmp rax,-1
    jne falha
    erro_win 998
    abrir_args caminho_wide,0x40000000
    call [rel iat_createw]
    cmp rax,-1
    jne falha
    erro_win 5
    ; Caminho maior que 255 bytes UTF-8 é recusado antes de abrir.
    abrir_args caminho_wide_longo,0x80000000
    call [rel iat_createw]
    cmp rax,-1
    jne falha
    erro_win 123
    abrir caminho_brfs,0x80000000
    cmp rax,-1
    jne .brfs
    abrir caminho_ram,0x80000000
    cmp rax,-1
    je falha
    xor r13d,r13d
    jmp .aberto
.brfs:
    mov r13d,1
.aberto:
    mov r12,rax
    lea rcx,[rel caminho_wide_brfs]
    call [rel iat_attrw]
    test r13d,r13d
    jnz .attr_brfs_presente
    cmp eax,-1
    jne falha
    erro_win 2
    jmp .attr_brfs_fim
.attr_brfs_presente:
    cmp eax,1
    jne falha
    lea rcx,[rel caminho_wide_brfs_pasta]
    call [rel iat_attrw]
    cmp eax,0x10
    jne falha
.attr_brfs_fim:
    mov rcx,r12
    call [rel iat_filetype]
    cmp eax,1
    jne falha
    mov ebx,0x11223344
    ; Reserva/commit de duas páginas, granularidade Windows de 64KiB.
    xor ecx,ecx
    mov edx,4097
    mov r8d,0x3000
    mov r9d,4
    call [rel iat_valloc]
    test rax,rax
    jz falha
    test eax,0xffff
    jnz falha
    mov r14,rax
    lea rcx,[r14+17]
    lea rdx,[rel mbi]
    mov r8d,48
    call [rel iat_vquery]
    cmp rax,48
    jne falha
    cmp [rel mbi],r14
    jne falha
    cmp [rel mbi+8],r14
    jne falha
    cmp dword [rel mbi+16],4
    jne falha
    cmp qword [rel mbi+24],8192
    jne falha
    cmp dword [rel mbi+32],0x1000
    jne falha
    cmp dword [rel mbi+36],4
    jne falha
    cmp dword [rel mbi+40],0x20000
    jne falha
    lea rcx,[r14+4100]
    lea rdx,[rel mbi]
    mov r8d,48
    call [rel iat_vquery]
    cmp rax,48
    jne falha
    lea rax,[r14+4096]
    cmp [rel mbi],rax
    jne falha
    cmp qword [rel mbi+24],4096
    jne falha
    cmp qword [r14],0
    jne falha
    cmp qword [r14+8184],0
    jne falha
    mov qword [r14],0x12345678
    mov qword [r14+8184],0x654321
    ; VirtualProtect em intervalo byte-alinhado de uma página de um grupo.
    lea rcx,[r14+4100]
    mov edx,10
    mov r8d,2
    lea r9,[rel protecao_antiga]
    mov dword [rel protecao_antiga],0xdeadbeef
    call [rel iat_vprotect]
    cmp eax,1
    jne falha
    cmp dword [rel protecao_antiga],4
    jne falha
    mov rcx,r14
    lea rdx,[rel mbi]
    mov r8d,48
    call [rel iat_vquery]
    cmp rax,48
    jne falha
    cmp qword [rel mbi+24],4096
    jne falha
    cmp dword [rel mbi+36],4
    jne falha
    lea rcx,[r14+4096]
    lea rdx,[rel mbi]
    mov r8d,48
    call [rel iat_vquery]
    cmp rax,48
    jne falha
    cmp dword [rel mbi+16],4
    jne falha
    cmp dword [rel mbi+36],2
    jne falha
    ; Saída RO e tamanho curto recusados sem alterar memória.
    mov rcx,r14
    lea rdx,[rel iat_vquery]
    mov r8d,48
    call [rel iat_vquery]
    test rax,rax
    jnz falha
    erro_win 998
    mov rcx,r14
    lea rdx,[rel mbi_negada]
    mov r8d,47
    call [rel iat_vquery]
    test rax,rax
    jnz falha
    erro_win 87
    lea rdi,[rel mbi_negada]
    mov ecx,48
    mov al,0x5a
    cld
    repe scasb
    jne falha
    ; Escrita de kernel em página recém RO recusada sem avançar FD.
    ler_args 1
    lea rdx,[r14+4100]
    falha_leitura
    erro_win 998
    ; Struct cruza página RW/RO: nenhum byte inicial pode ser gravado.
    mov qword [r14+4080],0x11223344
    mov qword [r14+4088],0x55667788
    mov rcx,r12
    lea rdx,[r14+4080]
    call [rel iat_info]
    test eax,eax
    jnz falha
    erro_win 998
    cmp qword [r14+4080],0x11223344
    jne falha
    cmp qword [r14+4088],0x55667788
    jne falha
    lea rcx,[r14+4096]
    mov edx,4096
    mov r8d,4
    lea r9,[rel protecao_antiga]
    call [rel iat_vprotect]
    cmp eax,1
    jne falha
    cmp dword [rel protecao_antiga],2
    jne falha
    cmp qword [r14+8184],0x654321
    jne falha
    mov qword [r14+4100],0x11223344
    ; Intervalo fora do grupo, proteção executável e saída inválida.
    lea rcx,[r14+4096]
    mov edx,4097
    mov r8d,2
    lea r9,[rel protecao_antiga]
    mov dword [rel protecao_antiga],0xabad1dea
    call [rel iat_vprotect]
    test eax,eax
    jnz falha
    cmp dword [rel protecao_antiga],0xabad1dea
    jne falha
    erro_win 487
    mov rcx,r14
    mov edx,4096
    mov r8d,0x40
    lea r9,[rel protecao_antiga]
    call [rel iat_vprotect]
    test eax,eax
    jnz falha
    cmp dword [rel protecao_antiga],0xabad1dea
    jne falha
    erro_win 87
    mov rcx,r14
    mov edx,4096
    mov r8d,2
    mov r9d,0x100000
    call [rel iat_vprotect]
    test eax,eax
    jnz falha
    erro_win 998
    mov rcx,r14
    mov edx,4096
    mov r8d,2
    lea r9,[r14+4]
    call [rel iat_vprotect]
    test eax,eax
    jnz falha
    cmp qword [r14],0x12345678
    jne falha
    mov qword [r14],0x12345678
    mov qword [r14+8184],0x654321
    ; Segunda reserva somente leitura, também alinhada.
    xor ecx,ecx
    mov edx,1
    mov r8d,0x3000
    mov r9d,2
    call [rel iat_valloc]
    test rax,rax
    jz falha
    test eax,0xffff
    jnz falha
    cmp rax,r14
    je falha
    mov r15,rax
    cmp qword [r15],0
    jne falha
    ler_args 1
    mov rdx,r15
    falha_leitura ; buffer RO não pode sofrer escrita por kernel
    ; Flags, endereço e tamanho fora do recorte são recusados.
    xor ecx,ecx
    mov edx,1
    mov r8d,0x1000
    mov r9d,4
    call [rel iat_valloc]
    test rax,rax
    jnz falha
    erro_win 87
    xor ecx,ecx
    mov edx,1
    mov r8d,0x3000
    mov r9d,0x40 ; RWX proibido
    call [rel iat_valloc]
    test rax,rax
    jnz falha
    xor ecx,ecx
    mov edx,65537
    mov r8d,0x3000
    mov r9d,4
    call [rel iat_valloc]
    test rax,rax
    jnz falha
    mov rcx,r14
    mov edx,1
    mov r8d,0x8000
    call [rel iat_vfree]
    test eax,eax
    jnz falha
    lea rcx,[r14+4096]
    xor edx,edx
    mov r8d,0x8000
    call [rel iat_vfree]
    test eax,eax
    jnz falha
    cmp qword [r14],0x12345678
    jne falha
    cmp qword [r14+8184],0x654321
    jne falha
    mov rcx,r14
    xor edx,edx
    mov r8d,0x8000
    call [rel iat_vfree]
    cmp eax,1
    jne falha
    mov rcx,r14
    lea rdx,[rel mbi]
    mov r8d,48
    call [rel iat_vquery]
    cmp rax,48
    jne falha
    cmp [rel mbi],r14
    jne falha
    cmp qword [rel mbi+8],0
    jne falha
    cmp qword [rel mbi+24],8192
    jb falha
    cmp dword [rel mbi+32],0x10000
    jne falha
    cmp dword [rel mbi+36],0
    jne falha
    mov ecx,0x100000
    lea rdx,[rel mbi_negada]
    mov r8d,48
    call [rel iat_vquery]
    test rax,rax
    jnz falha
    erro_win 487
    mov rcx,r14
    xor edx,edx
    mov r8d,0x8000
    call [rel iat_vfree]
    test eax,eax
    jnz falha
    xor ecx,ecx
    mov edx,4097
    mov r8d,0x3000
    mov r9d,4
    call [rel iat_valloc]
    cmp rax,r14
    jne falha
    cmp qword [r14],0
    jne falha
    cmp qword [r14+8184],0
    jne falha
    mov rcx,r14
    xor edx,edx
    mov r8d,0x8000
    call [rel iat_vfree]
    cmp eax,1
    jne falha
    ; Limite de slots e reuso: sete RW + uma RO já viva.
    xor edi,edi
.alocar_slots:
    xor ecx,ecx
    mov edx,1
    mov r8d,0x3000
    mov r9d,4
    call [rel iat_valloc]
    test rax,rax
    jz falha
    test eax,0xffff
    jnz falha
    cmp rax,r15
    je falha
    cmp qword [rax],0
    jne falha
    lea rsi,[rel alocacoes]
    mov [rsi+rdi*8],rax
    inc edi
    cmp edi,7
    jb .alocar_slots
    xor ecx,ecx
    mov edx,1
    mov r8d,0x3000
    mov r9d,4
    call [rel iat_valloc]
    test rax,rax
    jnz falha
    xor edi,edi
.liberar_slots:
    lea rsi,[rel alocacoes]
    mov rcx,[rsi+rdi*8]
    xor edx,edx
    mov r8d,0x8000
    call [rel iat_vfree]
    cmp eax,1
    jne falha
    inc edi
    cmp edi,7
    jb .liberar_slots
    ; RO continua viva até ExitProcess, prova recolhimento.
    mov rcx,r12
    lea rdx,[rel tamanho]
    call [rel iat_size]
    cmp eax,1
    jne falha
    cmp qword [rel tamanho],5
    jbe falha
    mov rcx,r12
    lea rdx,[rel meta]
    call [rel iat_info]
    cmp eax,1
    jne falha
    cmp dword [rel meta],1
    jne falha
    cmp qword [rel meta+4],0
    jne falha
    cmp qword [rel meta+12],0
    jne falha
    cmp qword [rel meta+20],0
    jne falha
    cmp dword [rel meta+28],0x46555259
    jne falha
    cmp dword [rel meta+32],0
    jne falha
    mov eax,[rel tamanho]
    cmp dword [rel meta+36],eax
    jne falha
    cmp dword [rel meta+40],1
    jne falha
    cmp dword [rel meta+44],0
    jne falha
    cmp dword [rel meta+48],0
    je falha
    test r13d,r13d
    jnz .meta_brfs
    mov eax,[rel meta_alias+48]
    cmp dword [rel meta+48],eax
    jne falha
.meta_brfs:
    ; Handle inválido não publica a estrutura; IAT read-only recusada.
    mov ecx,0x123
    lea rdx,[rel meta_negada]
    call [rel iat_info]
    test eax,eax
    jnz falha
    erro_win 6
    lea rdi,[rel meta_negada]
    mov ecx,52
    mov al,0x5a
    cld
    repe scasb
    jne falha
    mov rcx,r12
    lea rdx,[rel iat_info]
    call [rel iat_info]
    test eax,eax
    jnz falha
    erro_win 998
    ; Output inválido e handle inválido nunca modificam destino.
    mov rcx,r12
    lea rdx,[rel iat_size]
    call [rel iat_size]
    test eax,eax
    jnz falha
    mov rcx,r12
    xor edx,edx
    call [rel iat_size]
    test eax,eax
    jnz falha
    mov ecx,0x123
    lea rdx,[rel tamanho2]
    call [rel iat_size]
    test eax,eax
    jnz falha
    cmp qword [rel tamanho2],-1
    jne falha
    ler_args 5
    call [rel iat_read]
    cmp eax,1
    jne falha
    cmp dword [rel lidos],5
    jne falha
    test r13d,r13d
    jz .prefixo_ram
    cmp dword [rel buffer],0x59525546 ; FURY
    jne falha
    cmp byte [rel buffer+4],'A'
    jne falha
    jmp .prefixo_ok
.prefixo_ram:
    cmp dword [rel buffer],0x79727546 ; Fury
    jne falha
    cmp byte [rel buffer+4],'a'
    jne falha
.prefixo_ok:
    mov rcx,r12
    lea rdx,[rel tamanho2]
    call [rel iat_size]
    cmp eax,1
    jne falha
    mov rax,[rel tamanho]
    cmp [rel tamanho2],rax
    jne falha
    seek_args 0,1
    call [rel iat_seek]
    cmp eax,1
    jne falha
    cmp qword [rel posicao],5
    jne falha
    seek_args -1,0
    call [rel iat_seek]
    test eax,eax
    jnz falha
    seek_args 0,0
    lea r8,[rel iat_pid] ; saída RO, não pode mudar a posição
    call [rel iat_seek]
    test eax,eax
    jnz falha
    seek_args 0,1
    call [rel iat_seek]
    cmp eax,1
    jne falha
    cmp qword [rel posicao],5
    jne falha
    seek_args 0,0
    xor r8d,r8d ; resultado opcional
    call [rel iat_seek]
    cmp eax,1
    jne falha
    ler_args 1
    mov edx,0x100000
    falha_leitura
    ler_args 1
    lea r9,[rel iat_pid]
    call [rel iat_read]
    test eax,eax
    jnz falha
    cmp dword [rel lidos],0xdeadbeef
    jne falha
    ler_args 1
    xor r9d,r9d
    call [rel iat_read]
    test eax,eax
    jnz falha
    cmp dword [rel lidos],0xdeadbeef
    jne falha
    ler_args 4097
    falha_leitura
    ler_args 1
    mov qword [rsp+32],1
    falha_leitura
    ler_args 4
    lea rdx,[rel lidos]
    call [rel iat_read]
    test eax,eax
    jnz falha
    cmp dword [rel lidos],0xdeadbeef
    jne falha
    ler_args 64
    call [rel iat_read]
    cmp eax,1
    jne falha
    mov edi,[rel lidos]
    test r13d,r13d
    jz .dados_ram
    lea rsi,[rel brfs_atual]
    cmp edi,brfs_atual_fim-brfs_atual
    je .dados_atual
    lea rsi,[rel brfs_antigo]
    cmp edi,brfs_antigo_fim-brfs_antigo
    jne falha
    mov r13d,2
    jmp .comparar
.dados_atual:
    mov r13d,1
    jmp .comparar
.dados_ram:
    lea rsi,[rel ram]
    cmp edi,ram_fim-ram
    jne falha
.comparar:
    cmp [rel tamanho],rdi
    jne falha
    mov ecx,edi
    lea rdi,[rel buffer]
    cld
    repe cmpsb
    jne falha
    ler_args 1
    call [rel iat_read]
    cmp eax,1
    jne falha
    cmp dword [rel lidos],0
    jne falha
    ler_args 4
    call [rel iat_write] ; arquivo read-only nunca recebe escrita
    test eax,eax
    jnz falha
    cmp dword [rel lidos],0
    jne falha
    erro_win 5
    mov rcx,r12
    call [rel iat_close]
    cmp eax,1
    jne falha
    mov rcx,r12
    call [rel iat_close]
    test eax,eax
    jnz falha
    mov rcx,r12
    lea rdx,[rel meta_negada]
    call [rel iat_info]
    test eax,eax
    jnz falha
    erro_win 6
    lea rdi,[rel meta_negada]
    mov ecx,52
    mov al,0x5a
    cld
    repe scasb
    jne falha
    mov qword [rel tamanho2],-1
    mov rcx,r12
    lea rdx,[rel tamanho2]
    call [rel iat_size]
    test eax,eax
    jnz falha
    cmp qword [rel tamanho2],-1
    jne falha
    ler_args 1
    falha_leitura
    cmp ebx,0x11223344
    jne falha
    mov ecx,-11
    call [rel iat_std]
    cmp rax,0x100
    jne falha
    mov rcx,rax
    lea rdx,[rel msg_ram]
    mov r8d,msg_ram_fim-msg_ram
    test r13d,r13d
    jz .mostrar
    lea rdx,[rel msg_atual]
    mov r8d,msg_atual_fim-msg_atual
    cmp r13d,1
    je .mostrar
    lea rdx,[rel msg_antigo]
    mov r8d,msg_antigo_fim-msg_antigo
.mostrar:
    lea r9,[rel lidos]
    mov qword [rsp+32],0
    call [rel iat_write]
    cmp eax,1
    jne falha
    mov ecx,43
    call [rel iat_exit]
    ud2
falha:
    mov ecx,1
    call [rel iat_exit]
    ud2
section .rdata data align=16
caminho_ascii_raiz: db 67,58,92,0
caminho_ascii_dir: db "C:",92,"sistema",0
caminho_ascii_invalido: db 67,58,92,0xe7,0
caminho_ram: db "C:\usuarios\sessao\documentos\furya-fixture.txt",0
caminho_brfs: db "C:\volumes\brfs\usuarios\sessao\documentos\relatorio-de-testes-do-kernel.txt",0
caminho_escape: db "C:\usuarios\..\usuarios\sessao\documentos\furya-fixture.txt",0
ausente: db "C:\inexistente.txt",0
ram: db "Furya OS: arquivo de teste.",10
ram_fim:
brfs_atual: db "FURYA-BRFS3-ATUAL",10
brfs_atual_fim:
brfs_antigo: db "FURYA-BRFS3-ANTIGO",10
brfs_antigo_fim:
msg_ram: db "FURYA64: WIN64 VFS RAMFS LEITURA REAL OK",10
msg_ram_fim:
msg_atual: db "FURYA64: WIN64 VFS BRFS ATUAL LEITURA REAL OK",10
msg_atual_fim:
msg_antigo: db "FURYA64: WIN64 VFS BRFS ANTIGO LEITURA REAL OK",10
msg_antigo_fim:
section .idata$2 data align=4
    dd ilt wrt ..imagebase,0,0,nome_dll wrt ..imagebase,iat_pid wrt ..imagebase
section .idata$3 data align=4
    times 5 dd 0
section .idata$4 data align=8
ilt:
    dd nome_pid wrt ..imagebase,0
    dd nome_exit wrt ..imagebase,0
    dd nome_std wrt ..imagebase,0
    dd nome_write wrt ..imagebase,0
    dd nome_create wrt ..imagebase,0
    dd nome_read wrt ..imagebase,0
    dd nome_close wrt ..imagebase,0
    dd nome_seek wrt ..imagebase,0
    dd nome_size wrt ..imagebase,0
    dd nome_valloc wrt ..imagebase,0
    dd nome_vfree wrt ..imagebase,0
    dd nome_vprotect wrt ..imagebase,0
    dd nome_tick wrt ..imagebase,0
    dd nome_qpc wrt ..imagebase,0
    dd nome_qpf wrt ..imagebase,0
    dd nome_geterr wrt ..imagebase,0
    dd nome_seterr wrt ..imagebase,0
    dd nome_filetime wrt ..imagebase,0
    dd nome_sleep wrt ..imagebase,0
    dd nome_sysinfo wrt ..imagebase,0
    dd nome_nativeinfo wrt ..imagebase,0
    dd nome_filetype wrt ..imagebase,0
    dd nome_tid wrt ..imagebase,0
    dd nome_consolew wrt ..imagebase,0
    dd nome_createw wrt ..imagebase,0
    dd nome_info wrt ..imagebase,0
    dd nome_vquery wrt ..imagebase,0
    dd nome_attrw wrt ..imagebase,0
    dd nome_attra wrt ..imagebase,0
    dq 0
section .idata$5 data align=8
iat_pid: dd nome_pid wrt ..imagebase,0
iat_exit: dd nome_exit wrt ..imagebase,0
iat_std: dd nome_std wrt ..imagebase,0
iat_write: dd nome_write wrt ..imagebase,0
iat_create: dd nome_create wrt ..imagebase,0
iat_read: dd nome_read wrt ..imagebase,0
iat_close: dd nome_close wrt ..imagebase,0
iat_seek: dd nome_seek wrt ..imagebase,0
iat_size: dd nome_size wrt ..imagebase,0
iat_valloc: dd nome_valloc wrt ..imagebase,0
iat_vfree: dd nome_vfree wrt ..imagebase,0
iat_vprotect: dd nome_vprotect wrt ..imagebase,0
iat_tick: dd nome_tick wrt ..imagebase,0
iat_qpc: dd nome_qpc wrt ..imagebase,0
iat_qpf: dd nome_qpf wrt ..imagebase,0
iat_geterr: dd nome_geterr wrt ..imagebase,0
iat_seterr: dd nome_seterr wrt ..imagebase,0
iat_filetime: dd nome_filetime wrt ..imagebase,0
iat_sleep: dd nome_sleep wrt ..imagebase,0
iat_sysinfo: dd nome_sysinfo wrt ..imagebase,0
iat_nativeinfo: dd nome_nativeinfo wrt ..imagebase,0
iat_filetype: dd nome_filetype wrt ..imagebase,0
iat_tid: dd nome_tid wrt ..imagebase,0
iat_consolew: dd nome_consolew wrt ..imagebase,0
iat_createw: dd nome_createw wrt ..imagebase,0
iat_info: dd nome_info wrt ..imagebase,0
iat_vquery: dd nome_vquery wrt ..imagebase,0
iat_attrw: dd nome_attrw wrt ..imagebase,0
iat_attra: dd nome_attra wrt ..imagebase,0
    dq 0
section .idata$6 data align=2
nome_pid: dw 0
    db "GetCurrentProcessId",0
    align 2,db 0
nome_exit: dw 0
    db "ExitProcess",0
    align 2,db 0
nome_std: dw 0
    db "GetStdHandle",0
    align 2,db 0
nome_write: dw 0
    db "WriteFile",0
    align 2,db 0
nome_create: dw 0
    db "CreateFileA",0
    align 2,db 0
nome_read: dw 0
    db "ReadFile",0
    align 2,db 0
nome_close: dw 0
    db "CloseHandle",0
    align 2,db 0
nome_seek: dw 0
    db "SetFilePointerEx",0
    align 2,db 0
nome_size: dw 0
    db "GetFileSizeEx",0
    align 2,db 0
nome_valloc: dw 0
    db "VirtualAlloc",0
    align 2,db 0
nome_vfree: dw 0
    db "VirtualFree",0
    align 2,db 0
nome_vprotect: dw 0
    db "VirtualProtect",0
    align 2,db 0
nome_tick: dw 0
    db "GetTickCount64",0
    align 2,db 0
nome_qpc: dw 0
    db "QueryPerformanceCounter",0
    align 2,db 0
nome_qpf: dw 0
    db "QueryPerformanceFrequency",0
    align 2,db 0
nome_geterr: dw 0
    db "GetLastError",0
    align 2,db 0
nome_seterr: dw 0
    db "SetLastError",0
    align 2,db 0
nome_filetime: dw 0
    db "GetSystemTimeAsFileTime",0
    align 2,db 0
nome_sleep: dw 0
    db "Sleep",0
    align 2,db 0
nome_sysinfo: dw 0
    db "GetSystemInfo",0
    align 2,db 0
nome_nativeinfo: dw 0
    db "GetNativeSystemInfo",0
    align 2,db 0
nome_filetype: dw 0
    db "GetFileType",0
    align 2,db 0
nome_tid: dw 0
    db "GetCurrentThreadId",0
    align 2,db 0
nome_consolew: dw 0
    db "WriteConsoleW",0
    align 2,db 0
nome_createw: dw 0
    db "CreateFileW",0
    align 2,db 0
    align 2,db 0
nome_info: dw 0
    db "GetFileInformationByHandle",0
    align 2,db 0
nome_vquery: dw 0
    db "VirtualQuery",0
    align 2,db 0
nome_attrw: dw 0
    db "GetFileAttributesW",0
    align 2,db 0
nome_attra: dw 0
    db "GetFileAttributesA",0
    align 2,db 0
nome_dll: db "KERNEL32.dll",0
section .data data align=8
caminho_wide: dw 'C',':',0x5c,'a',0xe7,0xe3,'o','-',0xd83d,0xde00,'.','t','x','t',0
caminho_wide_raiz: dw 'C',':',0x5c,0
caminho_wide_diretorio: dw 'C',':',0x5c,'s','i','s','t','e','m','a',0
caminho_wide_brfs: dw 67,58,92,118,111,108,117,109,101,115,92,98,114,102,115,92,117,115,117,97,114,105,111,115,92,115,101,115,115,97,111,92,100,111,99,117,109,101,110,116,111,115,92,114,101,108,97,116,111,114,105,111,45,100,101,45,116,101,115,116,101,115,45,100,111,45,107,101,114,110,101,108,46,116,120,116,0
caminho_wide_brfs_pasta: dw 67,58,92,118,111,108,117,109,101,115,92,98,114,102,115,92,117,115,117,97,114,105,111,115,92,115,101,115,115,97,111,92,100,111,99,117,109,101,110,116,111,115,0
caminho_wide_ausente: dw 'C',':',0x5c,'x','y','z',0
caminho_wide_invalido: dw 'C',':',0x5c,0xd800,'x',0
caminho_wide_escape: dw 'C',':',0x5c,'.','.',0x5c,'a',0
caminho_wide_longo: dw 'C',':',0x5c
    times 128 dw 0xe7
    dw 0
wide_msg: dw 'W','I','N','6','4',' ','U','T','F','1','6',':',' ','a',0xe7,0xe3,'o',' ',0x3a9,' ',0xd83d,0xde00,10
wide_msg_fim:
wide_op: dw 'W','I','N','6','4',' ','U','T','F','1','6',' ','o','p','c','i','o','n','a','l',10
wide_op_fim:
wide_invalido: dw 'W','I','N','6','4',' ','N','A','O',' ','E','M','I','T','I','R',0xd800,'x'
wide_invalido_fim:
    align 8,db 0
ponteiro: dq demo_arquivos
sysinfo: times 48 db 0x5a
sysinfo_native: times 48 db 0x5a
filetime1: dq 0
filetime2: dq 0
tick_ini: dq 0
frequencia: dq 0
contador: dq 0
contador2: dq 0
posicao: dq 0
tamanho: dq 0
tamanho2: dq -1
alocacoes: times 7 dq 0
lidos: dd 0
protecao_antiga: dd 0
buffer: times 64 db 0

meta_alias: times 52 db 0x5a
meta: times 52 db 0x5a
meta_negada: times 52 db 0x5a

mbi: times 48 db 0x5a
mbi_negada: times 48 db 0x5a
