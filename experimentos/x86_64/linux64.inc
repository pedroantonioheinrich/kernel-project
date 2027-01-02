; Subconjunto inicial da ABI Linux AMD64 no laboratório. Sem libc/glibc.
; SYSCALL troca CS/SS mas não RSP: a primeira ação salva RSP e usa pilha kernel.
%define AUX_UID 1000
%define AUX_GID 1000
section .text
bits 64
%define TRACE_MAX64 2048
%define TRACE_BASE64 0x234000 ; oito páginas RAM supervisor verificadas por op14
%define TRACE_RET_BASE64 (TRACE_BASE64+TRACE_MAX64*8)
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
%ifdef ARQUIVO_GLIBC64
    mov qword [rel linux_trace_atual],-1
    cmp qword [rel amplo_passo],16
    je .registrar
%ifdef MODULO_LIBC64
    cmp qword [rel amplo_passo],18
    jne .despachar
%else
    jmp .despachar
%endif
.registrar:
    mov rbx,[rel linux_trace_n]
    cmp rbx,TRACE_MAX64
    jae .despachar
    mov r12d,TRACE_BASE64
    mov [r12+rbx*8],rax
    mov [rel linux_trace_atual],rbx
    mov r12d,TRACE_RET_BASE64
    mov qword [r12+rbx*8],0
    bts qword [r12+rbx*8],63
    inc qword [rel linux_trace_n]
%endif
.despachar:
    cmp rax,0x46590001
    je .win_write
    cmp rax,0x46590002
    je win_file_create
    cmp rax,0x46590003
    je win_file_read
    cmp rax,0x46590004
    je win_file_close
    cmp rax,0x46590005
    je win_file_seek
    cmp rax,0x46590006
    je win_file_size
    cmp rax,0x46590007
    je win_virtual_alloc
    cmp rax,0x46590008
    je win_virtual_free
    cmp rax,0x46590009
    je win_virtual_protect
    cmp rax,0x4659000a
    je win_tick_count
    cmp rax,0x4659000b
    je win_qpc
    cmp rax,0x4659000c
    je win_qpf
    cmp rax,0x4659000d
    je win_get_last_error
    cmp rax,0x4659000e
    je win_set_last_error
    cmp rax,0x4659000f
    je win_filetime
    cmp rax,0x46590010
    je win_sleep
    cmp rax,0x46590011
    je win_system_info
    cmp rax,0x46590012
    je win_file_type
    cmp rax,0x46590013
    je win_console_w
    cmp rax,0x46590014
    je win_file_create_w
    cmp rax,0x46590015
    je win_file_info
    cmp rax,0x46590016
    je win_virtual_query
    cmp rax,0x46590017
    je win_file_attributes_w
    cmp rax,0x46590018
    je win_file_attributes_a
    cmp rax,0
    je .read
    cmp rax,1
    je .write
    cmp rax,20
    je .writev
    cmp rax,3
    je .close
    cmp rax,4
    je .stat
    cmp rax,5
    je .fstat
    cmp rax,6
    je .lstat
    cmp rax,16
    je .ioctl
    cmp rax,72
    je .fcntl
    cmp rax,32
    je .dup
    cmp rax,33
    je .dup2
    cmp rax,292
    je .dup3
    cmp rax,221
    je .fadvise
    cmp rax,17
    je .pread64
    cmp rax,18
    je .pwrite64
    cmp rax,19
    je .readv
    cmp rax,295
    je .preadv
    cmp rax,296
    je .pwritev
    cmp rax,327
    je .preadv2
    cmp rax,328
    je .pwritev2
    cmp rax,21
    je .access
    cmp rax,269
    je .faccessat
    cmp rax,439
    je .faccessat2
    cmp rax,262
    je .newfstatat
    cmp rax,332
    je .statx
    cmp rax,74
    je .fsync
    cmp rax,75
    je .fsync
    cmp rax,306
    je .syncfs
    cmp rax,137
    je .statfs
    cmp rax,138
    je .fstatfs
    cmp rax,79
    je .getcwd
    cmp rax,80
    je .chdir
    cmp rax,81
    je .fchdir
    cmp rax,217
    je .getdents64
    cmp rax,7
    je .poll
    cmp rax,271
    je .ppoll
%ifdef NET64_LOCAL64
    cmp rax,41
    je .socket_ip
%ifdef TCP64_LOCAL64
    cmp rax,42
    je .connect_tcp
%endif
%endif
    cmp rax,51
    je .getsockname
    cmp rax,52
    je .getpeername
    cmp rax,55
    je .getsockopt
    cmp rax,44
    je .sendto
    cmp rax,45
    je .recvfrom
    cmp rax,48
    je .shutdown
    cmp rax,53
    je .socketpair
    cmp rax,293
    je .pipe2
    cmp rax,290
    je .eventfd2
    cmp rax,291
    je .epoll_create1
    cmp rax,233
    je .epoll_ctl
    cmp rax,232
    je .epoll_wait
    cmp rax,281
    je .epoll_pwait
    cmp rax,441
    je .epoll_pwait2
    cmp rax,283
    je .timerfd_create
    cmp rax,286
    je .timerfd_settime
    cmp rax,287
    je .timerfd_gettime
    cmp rax,8
    je .lseek
    cmp rax,2
    je .open
    cmp rax,257
    je .openat
    cmp rax,437
    je .openat2
    cmp rax,76
    je .truncate
    cmp rax,77
    je .ftruncate
    cmp rax,87
    je .unlink
    cmp rax,263
    je .unlinkat
    cmp rax,82
    je .rename
    cmp rax,264
    je .renameat
    cmp rax,316
    je .renameat2
    cmp rax,9
    je .mmap
    cmp rax,10
    je .mprotect
    cmp rax,11
    je .munmap
    cmp rax,25
    je .mremap
    cmp rax,27
    je .mincore
    cmp rax,28
    je .madvise
    cmp rax,12
    je .brk
    cmp rax,13
    je .sigaction
    cmp rax,14
    je .sigprocmask
    cmp rax,15
    je linux_sigreturn
    cmp rax,127
    je .sigpending
    cmp rax,62
    je .kill
    cmp rax,234
    je .tgkill
    cmp rax,158
    je .arch_prctl
    cmp rax,228
    je .clock
    cmp rax,229
    je .clockres
    cmp rax,96
    je .gettimeofday
    cmp rax,201
    je .time
    cmp rax,204
    je .getaffinity
    cmp rax,309
    je .getcpu
    cmp rax,35
    je .sleep
    cmp rax,230
    je thread_clock_nanosleep
    cmp rax,318
    je .random
    cmp rax,39
    je .getpid
    cmp rax,186
    je .gettid
    cmp rax,56
    je .clone
    cmp rax,435
    je .clone3
    cmp rax,24
    je .yield
    cmp rax,202
    je .futex
    cmp rax,218
    je .set_tid
    cmp rax,302
    je .prlimit
    cmp rax,97
    je .getrlimit
    cmp rax,99
    je .sysinfo
    cmp rax,63
    je .uname
    cmp rax,102 ; getuid
    je .uid
    cmp rax,107 ; geteuid
    je .uid
    cmp rax,104 ; getgid
    je .gid
    cmp rax,108 ; getegid
    je .gid
    cmp rax,115 ; getgroups
    je .groups
    cmp rax,118 ; getresuid
    je .resuid
    cmp rax,120 ; getresgid
    je .resgid
    cmp rax,60
    je .exit_thread
    cmp rax,231
    je .exit
    mov rax,-38
    jmp .retorno
.sigaction:
    call linux_sigaction
    jmp .retorno
.sigprocmask:
    call linux_sigprocmask
    jmp .retorno
.sigpending:
    call linux_sigpending
    jmp .retorno
.kill:
    call linux_kill
    jmp .retorno
.tgkill:
    call linux_tgkill
    jmp .retorno
.read:
    call linux_read
    jmp .retorno
.close:
    call linux_close
    jmp .retorno
.fcntl:
    call linux_fcntl
    jmp .retorno
.dup:
    call linux_dup
    jmp .retorno
.dup2:
    call linux_dup2
    jmp .retorno
.dup3:
    call linux_dup3
    jmp .retorno
.fadvise:
    call linux_fadvise64
    jmp .retorno
.stat:
    xor r10d,r10d
    jmp .stat_path
.lstat:
    mov r10d,0x100 ; AT_SYMLINK_NOFOLLOW
.stat_path:
    mov rdx,rsi
    mov rsi,rdi
    mov edi,-100 ; AT_FDCWD, reusa resolução/validação de newfstatat
    call linux_newfstatat
    jmp .retorno
.fstat:
    call linux_fstat
    jmp .retorno
.ioctl:
    call linux_ioctl
    jmp .retorno
.pread64:
    call linux_pread64
    jmp .retorno
.pwrite64:
    call linux_pwrite64
    jmp .retorno
.preadv:
    call linux_preadv
    jmp .retorno
.pwritev:
    call linux_pwritev
    jmp .retorno
.preadv2:
    call linux_preadv2
    jmp .retorno
.pwritev2:
    call linux_pwritev2
    jmp .retorno
.readv:
    call linux_readv
    jmp .retorno
.access:
    call linux_access
    jmp .retorno
.faccessat:
    call linux_faccessat
    jmp .retorno
.faccessat2:
    call linux_faccessat2
    jmp .retorno
.newfstatat:
    call linux_newfstatat
    jmp .retorno
.statx:
    call linux_statx
    jmp .retorno
.fsync:
    call linux_fsync
    jmp .retorno
.syncfs:
    call linux_syncfs
    jmp .retorno
.statfs:
    call linux_statfs
    jmp .retorno
.fstatfs:
    call linux_fstatfs
    jmp .retorno
.getcwd:
    call linux_getcwd
    jmp .retorno
.chdir:
    call linux_chdir
    jmp .retorno
.fchdir:
    call linux_fchdir
    jmp .retorno
.getdents64:
    call linux_getdents64
    jmp .retorno
.poll:
    call linux_poll
    jmp .retorno
.ppoll:
    call linux_ppoll
    jmp .retorno
%ifdef NET64_LOCAL64
.socket_ip:
    call linux_socket_ip
    jmp .retorno
%endif
%ifdef TCP64_LOCAL64
.connect_tcp:
    call tcp64_connect
    jmp .retorno
%endif
.getsockname:
    xor eax,eax
    call linux_sockname
    jmp .retorno
.getpeername:
    mov eax,1
    call linux_sockname
    jmp .retorno
.getsockopt:
    call linux_getsockopt
    jmp .retorno
.sendto:
    call linux_sendto
    jmp .retorno
.recvfrom:
    call linux_recvfrom
    jmp .retorno
.shutdown:
    call linux_shutdown
    jmp .retorno
.socketpair:
    call linux_socketpair
    jmp .retorno
.pipe2:
    call linux_pipe2
    jmp .retorno
.eventfd2:
    call linux_eventfd2
    jmp .retorno
.epoll_create1:
    call linux_epoll_create1
    jmp .retorno
.epoll_ctl:
    call linux_epoll_ctl
    jmp .retorno
.epoll_wait:
    call linux_epoll_wait
    jmp .retorno
.epoll_pwait:
    call linux_epoll_pwait
    jmp .retorno
.epoll_pwait2:
    call linux_epoll_pwait2
    jmp .retorno
.timerfd_create:
    call linux_timerfd_create
    jmp .retorno
.timerfd_settime:
    call linux_timerfd_settime
    jmp .retorno
.timerfd_gettime:
    call linux_timerfd_gettime
    jmp .retorno
.lseek:
    call linux_lseek
    jmp .retorno
.open:
    mov r10,rdx
    mov edx,esi
    mov rsi,rdi
    mov edi,-100
    jmp .openat
.openat2:
    call linux_openat2
    jmp .retorno
.openat:
    call linux_openat
    jmp .retorno
.truncate:
    call linux_truncate
    jmp .retorno
.ftruncate:
    call linux_ftruncate
    jmp .retorno
.unlink:
    mov rsi,rdi
    mov edi,-100
    xor edx,edx
.unlinkat:
    call linux_unlinkat
    jmp .retorno
.rename:
    mov r10,rsi
    mov rsi,rdi
    mov edi,-100
    mov edx,-100
.renameat:
    xor r8d,r8d
.renameat2:
    call linux_renameat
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
.mremap:
    call linux_mremap
    jmp .retorno
.mincore:
    call linux_mincore
    jmp .retorno
.madvise:
    call linux_madvise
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
.clockres:
    call linux_clock_getres
    jmp .retorno
.gettimeofday:
    call linux_gettimeofday
    jmp .retorno
.time:
    call linux_time
    jmp .retorno
.getaffinity:
    ; Perfil de execução monoprocessado: somente CPU0, consulta do próprio PID/TID.
    mov r12,rdi
    mov r13,rsi
    mov r14,rdx
    test edi,edi
    jz .aff_pid_ok
    cmp edi,[rel linux_pid]
    je .aff_pid_ok
    call thread_tid
    cmp eax,r12d
    jne .aff_esrch
.aff_pid_ok:
    cmp r13,8
    jb .einval
    test r13,7
    jnz .einval
    mov rdi,r14
    mov esi,8
    mov edx,7
    call linux_validar_buffer
    jc .efault
    mov qword [rdi],1
    mov eax,8
    jmp .retorno
.aff_esrch:
    mov rax,-3
    jmp .retorno
.getcpu:
    mov r12,rdi
    mov r13,rsi
    test rdi,rdi
    jz .cpu_node
    mov esi,4
    mov edx,7
    call linux_validar_buffer
    jc .efault
.cpu_node:
    test r13,r13
    jz .cpu_write
    mov rdi,r13
    mov esi,4
    mov edx,7
    call linux_validar_buffer
    jc .efault
.cpu_write:
    test r12,r12
    jz .cpu_write_node
    mov dword [r12],0
.cpu_write_node:
    test r13,r13
    jz .zero
    mov dword [r13],0
    jmp .zero
.sleep:
    cmp byte [rel thread_modo],0
    jne thread_nanosleep
    call linux_nanosleep
    jmp .retorno
.random:
    call linux_getrandom
    jmp .retorno
.getpid:
    mov rax,[rel linux_pid]
    jmp .retorno
.gettid:
    call thread_tid
    jmp .retorno
.clone:
    call thread_clone
    jmp .retorno
.clone3:
    call thread_clone3
    jmp .retorno
.yield:
    jmp thread_yield
.futex:
    jmp thread_futex
.exit_thread:
    cmp byte [rel thread_modo],0
    je .exit
    cmp byte [rel thread_atual],0
    je .exit
    jmp thread_sair
.set_tid:
    test rdi,rdi
    jz .tid_gravar
    mov esi,4
    mov edx,7
    call linux_validar_buffer
    jc .efault
.tid_gravar:
    mov [rel linux_child_tid],rdi
    call thread_tid
    jmp .retorno
; sysinfo(99): dados reais do pool físico de usuário, não RAM do host.
; ABI Linux AMD64 112 bytes, mem_unit=4096, carga/swap não implementados.
.sysinfo:
    mov r15,rdi
    mov esi,112
    mov edx,7
    call linux_validar_buffer
    jc .efault
    mov edi,3 ; número atual de quadros livres do alocador real
    xor edx,edx
    xor ecx,ecx
    call quadros_chamar
    cmp rax,4096
    ja falha64
    mov r14,rax
    mov rdi,r15
    xor eax,eax
    mov ecx,14
    cld
    rep stosq
    mov rax,[rel boot_ticks64]
    xor edx,edx
    mov ecx,100
    div rcx
    mov [r15],rax
    mov qword [r15+32],4096 ; capacidade alocável: 4096 páginas
    mov [r15+40],r14
    movzx eax,byte [rel thread_ativo]
    inc eax ; principal + threads vivas deste perfil, sem contar host
    mov [r15+80],ax
    mov dword [r15+104],4096
    jmp .zero
.uname:
    mov esi,390 ; new_utsname Linux: 6 campos de65 bytes
    mov edx,7
    call linux_validar_buffer
    jc .efault
    lea rsi,[rel linux_uts64]
    mov ecx,390
    cld
    rep movsb
    jmp .zero
.getrlimit:
    test rsi,rsi
    jz .efault
    mov r10,rsi
    mov esi,edi
    xor edi,edi
    xor edx,edx
.prlimit:
    ; Limites estáticos reais do perfil, somente consulta.
    test edi,edi
    jz .prlimit_pid
    cmp edi,[rel linux_pid]
    jne .esrch
.prlimit_pid:
    test rdx,rdx
    jnz .einval
    cmp esi,3 ; RLIMIT_STACK
    je .prlimit_stack
    cmp esi,7 ; RLIMIT_NOFILE
    je .prlimit_fd
    cmp esi,4 ; RLIMIT_CORE (não há core dump)
    jne .einval
    xor r14d,r14d
    jmp .prlimit_saida
.prlimit_fd:
    mov r14d,FD_MAX+3
    jmp .prlimit_saida
.prlimit_stack:
    mov r14,[rel linux_stack_sup]
    sub r14,[rel linux_stack_inf]
.prlimit_saida:
    test r10,r10
    jz .zero
    mov rdi,r10
    mov esi,16
    mov edx,7
    call linux_validar_buffer
    jc .efault
    mov [rdi],r14
    mov [rdi+8],r14
    jmp .zero
.esrch:
    mov rax,-3
    jmp .retorno
.uid:
    mov eax,AUX_UID
    jmp .retorno
.gid:
    mov eax,AUX_GID
    jmp .retorno
 ; Identidades virtuais fixas e sem grupos suplementares; nunca consulta o host.
.groups:
    test edi,edi ; gidsetsize é int Linux, não size_t
    js .einval
    jmp .zero ; lista vazia não toca o ponteiro mesmo se size>0.
.resuid:
    mov r15d,AUX_UID
    jmp .resid
.resgid:
    mov r15d,AUX_GID
.resid:
    mov r12,rdi
    mov r13,rsi
    mov r14,rdx
    mov esi,4
    mov edx,7
    call linux_validar_buffer
    jc .efault
    mov rdi,r13
    call linux_validar_buffer
    jc .efault
    mov rdi,r14
    call linux_validar_buffer
    jc .efault
    ; Somente depois de validar as três faixas de uid_t/gid_t.
    mov [r12],r15d
    mov [r13],r15d
    mov [r14],r15d
    jmp .zero
.win_write:
    ; Operação privada Win64 apenas no perfil autorizado. Antes de qualquer
    ; saída, validar o ponteiro de contagem e toda a região de entrada.
    cmp qword [rel modo_amplo],1
    jne .win_nao_suportado
    cmp qword [rel amplo_passo],23
    je .win_console
    cmp qword [rel amplo_passo],26
    jne .win_nao_suportado
.win_console:
    mov r12,rdi ; handle
    mov r13,rsi ; dados
    mov r14d,edx ; DWORD tamanho
    mov r15,r10 ; LPDWORD
    mov r9,r8 ; overlapped
    mov rdi,r15
    mov esi,4
    mov edx,7
    call linux_validar_buffer
    jc .win_ponteiro
    test r9,r9
    jnz .win_zero
    cmp r12,0x100
    je .win_handle
    cmp r12,0x104
    je .win_handle
    mov rdi,r12
    call win_file_fd
    jc .win_zero_handle
    mov dword [rel win_last_error],5
    jmp .win_zero_preserva
.win_handle:
    cmp r14,4096
    ja .win_zero
    mov rdi,r13
    mov rsi,r14
    mov edx,5
    call linux_validar_buffer
    jc .win_zero_ptr
    ; Saída e contador não podem se sobrepor. Zero não lê a fonte.
    test r14,r14
    jz .win_sucesso
    lea rax,[r13+r14]
    cmp r15,rax
    jae .win_emitir
    lea rax,[r15+4]
    cmp r13,rax
    jb .win_falha
.win_emitir:
    mov rbx,r13
    lea r9,[r13+r14]
.win_byte:
    mov cl,[rbx]
.win_espera:
    mov dx,0x3fd
    in al,dx
    test al,0x20
    jz .win_espera
    mov al,cl
    mov dx,0x3f8
    out dx,al
    inc rbx
    cmp rbx,r9
    jb .win_byte
.win_sucesso:
    mov [r15],r14d
    mov eax,1
    jmp .retorno
.win_zero:
    mov dword [r15],0
.win_falha:
    mov dword [rel win_last_error],87
    jmp .win_ret_erro
.win_zero_handle:
    mov dword [rel win_last_error],6
    jmp .win_zero_preserva
.win_zero_ptr:
    mov dword [r15],0
.win_ponteiro:
    mov dword [rel win_last_error],998
    jmp .win_ret_erro
.win_zero_preserva:
    mov dword [r15],0
.win_ret_erro:
    xor eax,eax
    jmp .retorno
.win_nao_suportado:
    mov rax,-38
    jmp .retorno
.writev:
    mov edi,edi
    ; iovec AMD64: base/len de 64 bits. Console ou arquivo temporário.
    cmp rdi,1
    je .iov_fd
    cmp rdi,2
    je .iov_fd
    cmp rdi,3
    jb .ebadf
    call linux_writev_arquivo
    jmp .retorno
.iov_fd:
    bt dword [rel std_ativos],edi
    jnc .ebadf
    test rdx,rdx
    jz .zero
    cmp rdx,16
    ja .einval
    mov r12,rsi
    mov r13,rdx
    mov rdi,rsi
    mov rsi,rdx
    shl rsi,4
    mov edx,5
    call linux_validar_buffer
    jc .efault
    xor r14d,r14d ; total
    xor r15d,r15d ; offset iovec
.iov_validar:
    mov rdi,[r12+r15]
    mov rsi,[r12+r15+8]
    cmp rsi,4096
    ja .einval
    add r14,rsi
    cmp r14,4096
    ja .einval
    mov edx,5
    call linux_validar_buffer
    jc .efault
    add r15,16
    dec r13
    jnz .iov_validar
    ; Valida todos os buffers antes de emitir qualquer byte.
    xor r13d,r13d
.iov_emitir:
    cmp r13,r15
    jae .iov_fim
    mov rbx,[r12+r13]
    mov r9,[r12+r13+8]
    add r13,16
    test r9,r9
    jz .iov_emitir
    add r9,rbx
.iov_byte:
    mov cl,[rbx]
.iov_espera:
    mov dx,0x3fd
    in al,dx
    test al,0x20
    jz .iov_espera
    mov al,cl
    mov dx,0x3f8
    out dx,al
    inc rbx
    cmp rbx,r9
    jb .iov_byte
    jmp .iov_emitir
.iov_fim:
    mov rax,r14
    jmp .retorno
.write:
    mov edi,edi
    cmp rdi,1
    je .fd_valido
    cmp rdi,2
    je .fd_valido
    call fd_validar
    jc .ebadf
    lea rbx,[rel fd_tipo]
    cmp byte [rbx+r12],FD_SOCKET64
    je .socket_write
%ifdef TCP64_LOCAL64
    cmp byte [rbx+r12],FD_TCP64
    je .tcp_write
%endif
    cmp byte [rbx+r12],3
    je .pipe
    cmp byte [rbx+r12],FD_EVENT64
    je .eventfd_write
    cmp byte [rbx+r12],FD_TIMER64
    je .einval
    cmp byte [rbx+r12],1
    jne .ebadf
    call temporario_write
    jmp .retorno
%ifdef TCP64_LOCAL64
.tcp_write:
    call tcp64_write
    jmp .retorno
%endif
.socket_write:
    call socket_write
    jmp .retorno
.pipe:
    call pipe_write
    jmp .retorno
.eventfd_write:
    call eventfd_write
    jmp .retorno
.fd_valido:
    bt dword [rel std_ativos],edi
    jnc .ebadf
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
    cmp qword [rel amplo_passo],26
    je .exit_ok
    cmp qword [rel amplo_passo],25
    je .exit_ok
    cmp qword [rel amplo_passo],24
    je .exit_ok
    cmp qword [rel amplo_passo],23
    je .exit_ok
    cmp qword [rel amplo_passo],21
    je .exit_ok ; ExitProcess testa DWORD 37 no PE Win64
%ifdef ARQUIVO_GLIBC64
    cmp qword [rel amplo_passo],16
    je .exit_ok
%ifdef MODULO_LIBC64
    cmp qword [rel amplo_passo],18
    je .exit_ok
%endif
%endif
    cmp qword [rel amplo_passo],9
    jb falha64
    cmp qword [rel amplo_passo],11
    ja falha64
.exit_ok:
    mov [rel linux_exit_status],rdi
    call linux_tid_limpar
    cmp qword [rel modo_amplo],1
    je amplo_retorno
    jmp linux_retorno
.retorno:
    call sinais_entregar
%ifdef ARQUIVO_GLIBC64
    mov rbx,[rel linux_trace_atual]
    cmp rbx,TRACE_MAX64
    jae .sem_trace_ret
    mov r12d,TRACE_RET_BASE64
    mov [r12+rbx*8],rax
.sem_trace_ret:
%endif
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

; CLONE_CHILD_CLEARTID de uma única thread, sem inventar futex/scheduler.
linux_tid_limpar:
    mov rdi,[rel linux_child_tid]
    mov qword [rel linux_child_tid],0
    test rdi,rdi
    jz .fim
    mov esi,4
    mov edx,7
    call linux_validar_buffer
    jc .fim
    mov dword [rdi],0
.fim:
    ret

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

%ifdef ARQUIVO_GLIBC64
linux_trace_exibir:
    xor r12d,r12d
.loop:
    cmp r12,[rel linux_trace_n]
    jae .fim
    lea rsi,[rel msg_syscall_trace]
%ifdef MODULO_LIBC64
    cmp qword [rel amplo_passo],18
    jne .trace_nome
    lea rsi,[rel msg_app_syscall_trace]
.trace_nome:
%endif
    call texto64
    mov ebx,TRACE_BASE64
    mov rax,[rbx+r12*8]
    call tempo_decimal
%ifdef MODULO_LIBC64
    cmp qword [rel amplo_passo],18
    jne .proximo
    lea rsi,[rel msg_app_ret_trace]
    call texto64
    mov ebx,TRACE_RET_BASE64
    mov rax,[rbx+r12*8]
    mov rdx,0x8000000000000000
    cmp rax,rdx
    jne .ret_num
    lea rsi,[rel msg_app_sem_retorno]
    call texto64
    jmp .proximo
.ret_num:
    call tempo_decimal
.proximo:
%endif
    inc r12
    jmp .loop
.fim:
    ret
%endif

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
linux_uts64:
    db "FuryaOS",0
    times 65-($-linux_uts64) db 0
    db "furya-lab",0
    times 130-($-linux_uts64) db 0
    db "x64-lab",0
    times 195-($-linux_uts64) db 0
    db "Furya OS AMD64 ABI experimental",0
    times 260-($-linux_uts64) db 0
    db "x86_64",0
    times 325-($-linux_uts64) db 0
    db "(none)",0
    times 390-($-linux_uts64) db 0
%ifdef ARQUIVO_GLIBC64
linux_argv_glibc db "ld-linux-x86-64.so.2",0
linux_argv_glibc_fim:
msg_syscall_trace db "FURYA64: LD.SO SYSCALL ",0
%ifdef MODULO_LIBC64
linux_argv_app db "aplicativo_glibc64.elf",0
linux_argv_app_fim:
%ifdef ARQUIVO_CAT64
linux_argv_cat db "cat",0
linux_argv_cat_fim:
linux_cat_ramfs db "/usuarios/sessao/documentos/furya-fixture.txt",0
linux_cat_ramfs_fim:
linux_cat_brfs db "/volumes/brfs/usuarios/sessao/documentos/relatorio-de-testes-do-kernel.txt",0
linux_cat_brfs_fim:
%endif
msg_app_syscall_trace db "FURYA64: APP SYSCALL ",0
msg_app_ret_trace db "FURYA64: APP RET ",0
msg_app_sem_retorno db "SEM RETORNO",10,0
%endif
%endif

section .data align=8
linux_rsp dq 0
linux_rsp_inicial dq 0
linux_pid dq 42
linux_child_tid dq 0
linux_exit_status dq 0
chamadas_linux dq 0
linux_pd_ativo dq 0
linux_user_fim dq 0x428000
linux_stack_inf dq U_PILHA
linux_stack_sup dq U_PILHA+4096
linux_brk_base dq 0x420000
linux_mmap_base dq 0x403000

%ifdef ARQUIVO_GLIBC64
section .bss align=8
linux_trace_n: resq 1
linux_trace_atual: resq 1
%endif
