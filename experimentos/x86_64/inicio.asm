%define SUP_SCRATCH64 0x20b000
%define SUP_SCRATCH_QWORDS 4096
%define FD_EVENT64 5
%define FD_EPOLL64 6
%define FD_TIMER64 7
%define FD_SOCKET64 8
%define FD_UDP64 9
%define FD_TCP64 10
%define SOCK_BASE64 0x217000
%define PIPE_BUFFER64 0x21d000
%define PIPE_CAP 4096
%define AMPLA_SNAPSHOT64 0x21e000
%define AMPLA_FRAMES64 0x21f000
%define RTL64_ESTADO 0x225000
%define RTL64_REQ 0x226000
%define RTL64_REQ_RX 0x226208
%define RTL64_UDP_CACHE 0x226410
%define RTL64_POOL_BYTES 8192
%define VFS_SCRATCH64 0x227000
%define VFS_RENAME64 0x228000
%define PIE_SCRATCH64 0x23c000
%define PIE_SCRATCH_CAP 16384
%define AMPLA_PLANO64 0x240000
%define BRFS_PLANO64 0x241000
%define PLANOS_CAP64 12288
%define AMPLA_INTERP64 0x22c000
%define AMPLA_RELOC64 0x22d000
%define MMAP_GRUPOS64 0x22e000
%define MMAP_FRAMES64 0x230000
%define MMAP_NOVOS64 0x232000
%define AUX_SCRATCH_BYTES 53248
; Prova independente de inicialização x86-64. Não substitui o kernel Furya.
bits 32
section .multiboot align=4
dd 0x1BADB002, 0x00000003, -(0x1BADB002+0x00000003)

section .text
global _start
_start:
    mov [multiboot_magia],eax
    mov [multiboot_ptr],ebx
    cli
    cld
    mov esp,pilha_topo
    call uart32
    mov esi,msg32
    call texto32
    ; PAE e long mode precisam estar realmente disponíveis.
    mov eax,1
    cpuid
    test edx,1<<6
    jz sem64
    mov eax,0x80000000
    cpuid
    cmp eax,0x80000001
    jb sem64
    mov eax,0x80000001
    cpuid
    test edx,1<<29
    jz sem64
    test edx,1<<20
    jz sem_nx

    mov eax,cr4
    or eax,1<<5
    mov cr4,eax
    mov eax,pml4
    mov cr3,eax
    mov ecx,0xc0000080
    rdmsr
    or eax,(1<<8)|(1<<11)
    wrmsr
    lgdt [gdtr]
    mov eax,cr0
    or eax,0x80010001
    mov cr0,eax
    jmp 0x08:modo64

sem_nx:
    mov esi,msg_sem_nx
    call texto32
    jmp sem64.parar
sem64:
    mov esi,msg_sem64
    call texto32
.parar:
    cli
    hlt
    jmp .parar

uart32:
    mov dx,0x3f9
    xor al,al
    out dx,al
    mov dx,0x3fb
    mov al,0x80
    out dx,al
    mov dx,0x3f8
    mov al,1
    out dx,al
    mov dx,0x3f9
    xor al,al
    out dx,al
    mov dx,0x3fb
    mov al,3
    out dx,al
    mov dx,0x3fa
    mov al,0xc7
    out dx,al
    mov dx,0x3fc
    mov al,0x0b
    out dx,al
    ret
texto32:
    lodsb
    test al,al
    jz .fim
    mov cl,al
.espera:
    mov dx,0x3fd
    in al,dx
    test al,0x20
    jz .espera
    mov al,cl
    mov dx,0x3f8
    out dx,al
    jmp texto32
.fim:
    ret

bits 64
modo64:
    mov ax,0x10
    mov ds,ax
    mov es,ax
    mov ss,ax
    lea rsp,[rel pilha_topo]
    ; LMA indica o modo longo ativo, não apenas solicitado.
    mov ecx,0xc0000080
    rdmsr
    test eax,1<<10
    jz falha64
    mov rax,cr0
    bt rax,31
    jnc falha64
    mov rax,cr4
    bt rax,5
    jnc falha64
    lea rsi,[rel msg64]
    call texto64
    mov rax,0x100000000
    add rax,42
    mov rbx,0x10000002a
    cmp rax,rbx
    jne falha64
    lea rsi,[rel msg_reg]
    call texto64

    ; ABI System V AMD64: RDI/RSI são os primeiros argumentos,
    ; RAX é o retorno, RSP alinhada a 16 bytes antes de CALL.
    and rsp,-16
    mov rdi,0x100000000
    mov rsi,0x20000002a
    call carga64
    mov rbx,0x30000002a
    cmp rax,rbx
    jne falha64
    lea rsi,[rel msg_c64]
    call texto64
    call fpu_iniciar
    call interrupcoes_iniciar
    call interrupcoes_testar
    call relogio_testar
    call quadros_testar
%ifdef RTL64_LOCAL64
    call rtl64_testar
%endif
    call usuario_iniciar
    call processos_testar
%ifdef PROC_PREEMPT64
    call processos_preempt_testar
%endif
    call elf_testar
    call quadros_rollback_testar
    call linux_testar
    call amplo_testar
    mov qword [rel amplo_passo],1
.proximo_amplo:
    call amplo_testar
    inc qword [rel amplo_passo]
    cmp qword [rel amplo_passo],15
    jbe .proximo_amplo
    call amplo_reloc_negativos
%ifdef ARQUIVO_GLIBC64
    mov qword [rel amplo_passo],16
    call aleatorio_iniciar
    cmp byte [rel rng_disponivel],1
    jne .glibc_sem_rng
    call amplo_testar
    jmp .glibc_fim
.glibc_sem_rng:
    lea rsi,[rel msg_glibc_sem_rng]
    call texto64
.glibc_fim:
%endif
%ifdef MODULO_LIBC64
    mov qword [rel amplo_passo],17
    call amplo_testar
    mov qword [rel amplo_passo],18
    call aleatorio_iniciar
    cmp byte [rel rng_disponivel],1
    jne .app_sem_rng
    call amplo_testar
%ifdef ARQUIVO_CAT64
    mov byte [rel amplo_cat],1
    call amplo_testar
    mov byte [rel amplo_cat],0
%endif
%ifdef ARQUIVO_PTHREAD64
    call thread_iniciar
    mov byte [rel thread_modo],2
    mov byte [rel thread_limite],3
    mov byte [rel amplo_pthread],1
    call amplo_testar
%ifdef PREEMPT_LOCAL64
    call thread_iniciar
    mov byte [rel thread_modo],2
    mov byte [rel thread_limite],3
    mov byte [rel thread_preemptivo],1
    call amplo_testar
%endif
    mov byte [rel amplo_pthread],0
%endif
    jmp .app_fim
.app_sem_rng:
    lea rsi,[rel msg_app_sem_rng]
    call texto64
.app_fim:
%endif
%ifdef BRFS_LOCAL64
    cmp byte [rel brfs_montado],1
    jne .brfs_pf_fim
    mov qword [rel amplo_passo],20
    call amplo_testar
.brfs_pf_fim:
%endif
    mov qword [rel amplo_passo],19
    call amplo_testar
    mov qword [rel amplo_passo],21
    call amplo_testar
    mov qword [rel amplo_passo],22
    call amplo_testar
    mov qword [rel amplo_passo],23
    call amplo_testar
    mov qword [rel amplo_passo],24
    call thread_iniciar
    mov byte [rel thread_modo],1
    call amplo_testar
    mov qword [rel amplo_passo],25
    call thread_iniciar
    mov byte [rel thread_modo],2
    call amplo_testar
    mov qword [rel amplo_passo],26
    call amplo_testar
%ifdef EXEC_BRFS64
    call externo_testar
%endif
%ifdef NET64_LOCAL64
    call rtl64_final
%endif
    call scratch_final64
    lea rsi,[rel msg_final]
    call texto64
    jmp parar64
falha64:
%ifdef NET64_LOCAL64
    cmp byte [abs RTL64_ESTADO+54],1
    jne .sem_rede
    mov edi,4
    call rtl64_chamar
.sem_rede:
%endif
    lea rsi,[rel msg_falha]
    call texto64
parar64:
    cli
    hlt
    jmp parar64
texto64:
    lodsb
    test al,al
    jz .fim
    mov cl,al
.espera:
    mov dx,0x3fd
    in al,dx
    test al,0x20
    jz .espera
    mov al,cl
    mov dx,0x3f8
    out dx,al
    jmp texto64
.fim:
    ret

; Runtime SSE2 básico requerido por programas Linux AMD64.
; Nenhum código kernel usa SIMD; não habilita XSAVE/AVX.
fpu_iniciar:
    mov eax,1
    cpuid
    and edx,0x07000001 ; FPU, FXSR, SSE, SSE2
    cmp edx,0x07000001
    jne .sem
    mov rax,cr0
    and rax,~((1<<2)|(1<<3)) ; EM/TS desligados
    or rax,(1<<1)|(1<<5) ; MP/NE
    mov cr0,rax
    mov rax,cr4
    or rax,(1<<9)|(1<<10) ; OSFXSR/OSXMMEXCPT
    mov cr4,rax
    call fpu_limpar
    lea rsi,[rel msg_fpu]
    call texto64
    ret
.sem:
    lea rsi,[rel msg_sem_fpu]
    call texto64
    jmp parar64
; Cada execução ring3 é um processo novo (sem preempção nesta prova).
; O template FXRSTOR é imutável e limpa também XMM e dados x87.
fpu_limpar:
    fxrstor64 [rel fpu_limpo]
    ret

align 16
carga64:
    incbin ARQUIVO_CARGA64

section .rodata align=8
msg32 db "FURYA64: entrada protegida 32 bits",10,0
msg_sem_nx db "FURYA64: CPU sem NX; parada segura",10,0
msg_sem64 db "FURYA64: CPU sem PAE/long mode; parada segura",10,0
msg64 db "FURYA64: LONG MODE ATIVO (LMA/PG/PAE)",10,0
msg_reg db "FURYA64: registradores 64 bits OK",10,0
msg_c64 db "FURYA64: C FREESTANDING AMD64 ABI OK",10,0
msg_final db "FURYA64: LABORATORIO CONCLUIDO OK",10,0
msg_fpu db "FURYA64: FPU FXSR SSE2 HABILITADOS, ESTADO LIMPO OK",10,0
msg_sem_fpu db "FURYA64: CPU sem FPU/FXSR/SSE2; parada segura",10,0
align 16
fpu_limpo:
    dw 0x037f ; x87 control word inicial
    times 22 db 0
    dd 0x1f80 ; MXCSR inicial
    times 512-($-fpu_limpo) db 0
msg_falha db "FURYA64: falha na validacao",10,0
section .data align=8
align 8
gdt:
    dq 0
    dq 0x00209a0000000000
    dq 0x0000920000000000
    dq 0x0000f20000000000 ; dados DPL3
    dq 0x0020fa0000000000 ; codigo DPL3
gdt_tss: dq 0,0
gdt_fim:
gdtr:
    dw gdt_fim-gdt-1
    dd gdt

; Identidade supervisor do primeiro GiB, apenas para o experimento.
section .data align=4096
align 4096
pml4:
    dd pdpt+7,0
    times 511 dq 0
align 4096
pdpt:
    dd pd+7,0
    times 511 dq 0
align 4096
pd:
%assign i 0
%rep 512
%if i=2
    dd pt_usuario+7,0
%else
    dq (i*0x200000)|0x83
%endif
%assign i i+1
%endrep
align 4096
pt_usuario:
    dd usuario_texto+5,0
    dd usuario_pilha+7,0x80000000
    dd usuario_dados+7,0x80000000
    times 509 dq 0

section .bss align=16
resb 16384
pilha_topo:
%include "interrupcoes.inc"
%include "usuario.inc"
%include "processos.inc"
%ifdef PROC_PREEMPT64
%include "processos_preempt64.inc"
%endif
%include "elf64.inc"
%define FD_MAX 8 ; descritores privados, além de stdin/stdout/stderr
%include "linux64.inc"
%include "threads_linux.inc"
%include "sinais_linux.inc"
%include "sinais_entrega.inc"
%include "memoria_linux.inc"
%include "runtime_linux.inc"
%include "vm_linux.inc"
%include "quadros.inc"
%ifdef RTL64_LOCAL64
%include "rtl_prova64.inc"
%endif
%ifdef BRFS_LOCAL64
%include "ata_brfs64.inc"
%ifdef BRFS_TX64
%include "ata_brfs_tx64.inc"
%endif
%endif
%include "tempo_linux.inc"
%include "aleatorio_linux.inc"
%include "temporarios_linux.inc"
%include "arquivos_linux.inc"
%include "temporarios_ops_linux.inc"
%include "io_vetores64.inc"
%include "descritores_dup64.inc"
%include "arquivos_win64.inc"
%include "memoria_win64.inc"
%include "ipc_linux.inc"
%include "socketpair_linux.inc"
%include "udp_linux64.inc"
%include "tcp_linux64.inc"
%include "eventfd_linux.inc"
%include "epoll_linux.inc"
%include "timerfd_linux.inc"
%include "elf_amplo.inc"
%ifdef EXEC_BRFS64
%include "exec_brfs64.inc"
%endif
section .note.GNU-stack noalloc noexec nowrite progbits
