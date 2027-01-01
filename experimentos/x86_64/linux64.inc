; Subconjunto inicial da ABI Linux AMD64 no laboratório. Sem libc/glibc.
; SYSCALL troca CS/SS mas não RSP: a primeira ação salva RSP e usa pilha kernel.
%define AUX_UID 1000
%define AUX_GID 1000
section .text
bits 64
linux_iniciar:
    mov ecx,0x80000001
    mov eax,ecx
    cpuid
    test edx,1<<11
    jz falha64
    mov ecx,0xc0000080 ; EFER.SCE
    rdmsr
    or eax,1
    wrmsr
    mov ecx,0xc0000081 ; STAR: kernel CS 08h, base de usuário 10h
    xor eax,eax
    mov edx,0x00100008
    wrmsr
    mov ecx,0xc0000082 ; LSTAR
    lea rax,[rel linux_syscall]
    mov rdx,rax
    shr rdx,32
    wrmsr
    mov ecx,0xc0000084 ; FMASK: TF/IF/DF/AC
    mov eax,0x00040700
    xor edx,edx
    wrmsr
    ret

linux_testar:
    call linux_iniciar
    call tempo_iniciar
    call aleatorio_iniciar
    push rbp
    mov rbp,rsp
    and rsp,-16
    lea rdi,[rel aplicativo_linux]
    mov rsi,aplicativo_linux_fim-aplicativo_linux
    lea rdx,[rel elf_codigo]
    lea rcx,[rel elf_dados]
    lea r8,[rel elf_entrada]
    call carregador_elf
    mov rsp,rbp
    pop rbp
    test eax,eax
    jnz falha64
    cmp qword [rel elf_entrada],U_CODIGO
    jb falha64
    cmp qword [rel elf_entrada],U_CODIGO+4096
    jae falha64
    cmp qword [rel elf_dados],0x1234
    jne falha64
    ; Zera a pilha reutilizada antes da entrada do novo processo.
    lea rdi,[rel elf_pilha]
    xor eax,eax
    mov ecx,512
    rep stosq
    ; Inicializa o mesmo bootstrap de pilha usado pelo perfil multipágina.
    lea rdi,[rel elf_pilha+4096]
    mov esi,U_PILHA+4096
    mov rdx,[rel elf_entrada]
    mov ecx,U_CODIGO+64
    mov r8d,2
    mov r9d,56
    call linux_pilha_inicial
    mov [rel linux_rsp_inicial],rax
    mov qword [rel linux_pid],42
    call linux_configurar_padrao
    lea rax,[rel pml4_b]
    mov cr3,rax
    mov qword [rel chamadas_linux],0
    mov [rel pilha_kernel_salva],rsp
    call fpu_limpar
    push qword U_SS
    push qword [rel linux_rsp_inicial]
    push qword 0x202
    push qword U_CS
    push qword [rel elf_entrada]
    iretq

linux_syscall:
    mov [rel linux_rsp],rsp
    lea rsp,[rel pilha_irq_topo]
    ; Todos os GPRs exceto RAX, RCX, R11 devem manter valor do chamador.
    push rcx
    push r11
    push rdi
    push rsi
    push rdx
    push r8
    push r9
    push r10
    push rbx
    push r12
    push r13
    push r14
    push r15
    inc qword [rel chamadas_linux]
.despachar:
    cmp rax,0
    je .read
    cmp rax,1
    je .write
    cmp rax,3
    je .close
    cmp rax,5
    je .fstat
    cmp rax,7
    je .poll
    cmp rax,293
    je .pipe2
    cmp rax,8
    je .lseek
    cmp rax,257
    je .openat
    cmp rax,9
    je .mmap
    cmp rax,10
    je .mprotect
    cmp rax,11
    je .munmap
    cmp rax,12
    je .brk
    cmp rax,158
    je .arch_prctl
    cmp rax,228
    je .clock
    cmp rax,35
    je .sleep
    cmp rax,318
    je .random
    cmp rax,39
    je .getpid
    cmp rax,102 ; getuid
    je .uid
    cmp rax,107 ; geteuid
    je .uid
    cmp rax,104 ; getgid
    je .gid
    cmp rax,108 ; getegid
    je .gid
    cmp rax,60
    je .exit
    cmp rax,231
    je .exit
    mov rax,-38
    jmp .retorno
.read:
    call linux_read
    jmp .retorno
.close:
    call linux_close
    jmp .retorno
.fstat:
    call linux_fstat
    jmp .retorno
.poll:
    call linux_poll
    jmp .retorno
.pipe2:
    call linux_pipe2
    jmp .retorno
.lseek:
    call linux_lseek
    jmp .retorno
.openat:
    call linux_openat
    jmp .retorno
.mmap:
    call linux_mmap
    jmp .retorno
.mprotect:
    call linux_mprotect
    jmp .retorno
.munmap:
    call linux_munmap
    jmp .retorno
.brk:
    call linux_brk
    jmp .retorno
.arch_prctl:
    call linux_arch_prctl
    jmp .retorno
.clock:
    call linux_clock_gettime
    jmp .retorno
.sleep:
    call linux_nanosleep
    jmp .retorno
.random:
    call linux_getrandom
    jmp .retorno
.getpid:
    mov rax,[rel linux_pid]
    jmp .retorno
.uid:
    mov eax,AUX_UID
    jmp .retorno
.gid:
    mov eax,AUX_GID
    jmp .retorno
.write:
    cmp rdi,1
    je .fd_valido
    cmp rdi,2
    je .fd_valido
    call fd_validar
    jc .ebadf
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],3
    jne .ebadf
    call pipe_write
    jmp .retorno
.fd_valido:
    test rdx,rdx
    jz .zero
    cmp rdx,4096
    ja .einval
    ; Leitura validada em PTEs, inclusive páginas mmap/brk ativas.
    mov rdi,rsi
    mov rsi,rdx
    mov edx,5
    call linux_validar_buffer
    jc .efault
    mov r8,rsi
    mov rbx,rdi
    lea r9,[rdi+rsi]
.loop:
    mov cl,[rbx]
.espera:
    mov dx,0x3fd
    in al,dx
    test al,0x20
    jz .espera
    mov al,cl
    mov dx,0x3f8
    out dx,al
    inc rbx
    cmp rbx,r9
    jb .loop
    mov rax,r8
    jmp .retorno
.zero:
    xor eax,eax
    jmp .retorno
.ebadf:
    mov rax,-9
    jmp .retorno
.efault:
    mov rax,-14
    jmp .retorno
.einval:
    mov rax,-22
    jmp .retorno
.exit:
    test rdi,rdi
    jz .exit_ok
    cmp qword [rel modo_amplo],1
    jne falha64
    cmp qword [rel amplo_passo],9
    jb falha64
    cmp qword [rel amplo_passo],11
    ja falha64
.exit_ok:
    mov [rel linux_exit_status],rdi
    cmp qword [rel modo_amplo],1
    je amplo_retorno
    jmp linux_retorno
.retorno:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pop r10
    pop r9
    pop r8
    pop rdx
    pop rsi
    pop rdi
    pop r11
    pop rcx
    ; Evita SYSRET com endereço não canônico e restringe ao perfil.
    cmp rcx,U_CODIGO
    jb falha64
    cmp rcx,[rel linux_user_fim]
    jae falha64
    push rax
    push rbx
    push r11
    mov rax,rcx
    mov r11,[rel linux_pd_ativo]
    call linux_pte_buscar
    test rax,rax
    jz falha64
    mov rax,[rax]
    test rax,1
    jz falha64
    test rax,4
    jz falha64
    bt rax,63
    jc falha64
    pop r11
    pop rbx
    pop rax
    push rax
    mov rax,[rel linux_rsp]
    cmp rax,[rel linux_stack_inf]
    jb falha64
    cmp rax,[rel linux_stack_sup]
    ja falha64
    pop rax
    and r11,0xed5 ; flags aritméticas e DF, inclui IF, sem IOPL/TF/AC
    or r11,2
    push qword U_SS
    push qword [rel linux_rsp]
    push r11
    push qword U_CS
    push rcx
    iretq

linux_retorno:
    mov rsp,[rel pilha_kernel_salva]
    mov ax,0x10
    mov ds,ax
    mov es,ax
    mov ss,ax
    lea rax,[rel pml4]
    mov cr3,rax
    cmp qword [rel chamadas_linux],59
    jne falha64
    cmp qword [rel elf_dados],42
    jne falha64
    call memoria_linux_final
    call runtime_linux_final
    call tempo_final
    call aleatorio_final
    call arquivos_linux_final
    call ipc_final
    mov edi,3
    call quadros_chamar
    cmp rax,4096
    jne falha64
    lea rsi,[rel msg_quadros_runtime]
    call texto64
    lea rsi,[rel msg_auxv]
    call texto64
    lea rsi,[rel msg_linux]
    call texto64
    ret

align 16
aplicativo_linux:
    incbin ARQUIVO_LINUX64
aplicativo_linux_fim:

section .rodata
msg_linux db "FURYA64: ABI LINUX SYSCALL WRITE GETPID EXIT E ERROS OK",10,0
msg_quadros_runtime db "FURYA64: MMAP E BRK DEVOLVERAM TODOS OS 4096 QUADROS OK",10,0
msg_auxv db "FURYA64: PILHA ELF ARGC ARGV ENVP AUXV OK",10,"FURYA64: AUXV IDENTIDADE HWCAP EXECFN E RANDOM VERIFICADOS OK",10,0
linux_argv0 db "furya-linux-demo",0
linux_argv0_fim:

section .data align=8
linux_rsp dq 0
linux_rsp_inicial dq 0
linux_pid dq 42
linux_exit_status dq 0
chamadas_linux dq 0
linux_pd_ativo dq 0
linux_user_fim dq 0x428000
linux_stack_inf dq U_PILHA
linux_stack_sup dq U_PILHA+4096
linux_brk_base dq 0x420000
linux_mmap_base dq 0x403000
