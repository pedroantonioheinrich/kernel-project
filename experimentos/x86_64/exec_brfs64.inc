; Carrega bytes externos do volume BRFS somente leitura.
; Opt-in explícito e marcador sintético; nunca executa disco sem marcador.
section .text
bits 64
; Leitura via resolução VFS, id regular BRFS. RDI caminho, RSI tamanho.
; CF=1 se não existir; R10/R11 endereço/bytes supervisor.
externo_buscar:
    mov rdx,rdi
    mov rcx,rsi
    xor edi,edi
    mov esi,VFS_ROOT
    xor r9d,r9d
    call vfs_chamar
    cmp rax,32
    jb .nao
    cmp rax,96
    jae .nao
    mov r14,rax
    mov rsi,rax
    mov edi,2
    xor r9d,r9d
    call vfs_chamar
    cmp eax,VFS_REG
    jne .nao
    mov rax,r14
    call ramfs_objeto_id
    clc
    ret
.nao:
    stc
    ret

externo_testar:
    cmp byte [rel brfs_montado],1
    jne .fim
    lea rdi,[rel caminho_marcador_ext]
    mov esi,caminho_marcador_ext_fim-caminho_marcador_ext
    call externo_buscar
    jc .fim
    cmp r11,marca_ext_fim-marca_ext
    jne .fim
    mov rsi,r10
    lea rdi,[rel marca_ext]
    mov ecx,marca_ext_fim-marca_ext
    cld
    repe cmpsb
    jne .fim
    ; Após validar marcador, os dois arquivos são obrigatórios na fixture.
    lea rdi,[rel caminho_elf_ext]
    mov esi,caminho_elf_ext_fim-caminho_elf_ext
    call externo_lancar
    cmp eax,1
    jne falha64
    lea rdi,[rel caminho_pe_ext]
    mov esi,caminho_pe_ext_fim-caminho_pe_ext
    call externo_lancar
    cmp eax,1
    jne falha64
    lea rdi,[rel caminho_ruim_ext]
    mov esi,caminho_ruim_ext_fim-caminho_ruim_ext
    call externo_lancar
    test eax,eax
    jnz falha64
    lea rdi,[rel caminho_ruim_pe_ext]
    mov esi,caminho_ruim_pe_ext_fim-caminho_ruim_pe_ext
    call externo_lancar
    test eax,eax
    jnz falha64
    lea rsi,[rel msg_ext_ok]
    call texto64
%ifdef ARQUIVO_CAT64
    call externo_cat_testar
%endif
.fim:
    ret

%ifdef ARQUIVO_CAT64
; Instalação em volume sintético: autoriza exclusivamente o cat fornecido
; pelo build (mesmos bytes). O marcador não é uma assinatura digital.
; O carregador dinâmico já validado recebe o ponteiro real BRFS.
externo_cat_testar:
    lea rdi,[rel caminho_cat_ext]
    mov esi,caminho_cat_ext_fim-caminho_cat_ext
    call externo_buscar
    jc .fim
    cmp r11,amplo_cat_elf_fim-amplo_cat_elf
    jne .recusar
    mov rsi,r10
    lea rdi,[rel amplo_cat_elf]
    mov rcx,r11
    cld
    repe cmpsb
    jne .recusar
    mov [rel externo_origem],r10
    mov [rel externo_tamanho],r11
    mov byte [rel amplo_cat],1
    mov byte [rel amplo_cat_brfs],1
    mov qword [rel amplo_passo],18
    call amplo_testar
    mov byte [rel amplo_cat_brfs],0
    mov byte [rel amplo_cat],0
    mov qword [rel amplo_passo],26
    mov qword [rel externo_origem],0
    mov qword [rel externo_tamanho],0
.fim:
    ret
.recusar:
    lea rsi,[rel msg_cat_brfs_recusa]
    call texto64
    jmp .fim
%endif

externo_lancar:
    call externo_buscar
    jc .nao
    cmp r11,4
    jb .nao
    mov [rel externo_origem],r10
    mov [rel externo_tamanho],r11
    cmp dword [r10],0x464c457f
    je .elf
    cmp word [r10],0x5a4d
    jne .nao
    mov byte [rel externo_tipo],2
    mov qword [rel amplo_passo],23 ; shim console PE
    jmp amplo_testar
.elf:
    mov byte [rel externo_tipo],1
    mov qword [rel amplo_passo],0 ; ELF estático pequeno
    jmp amplo_testar
.nao:
    xor eax,eax
    ret

section .rodata
caminho_marcador_ext db "/volumes/brfs/programas/furya-exec-prova.txt"
caminho_marcador_ext_fim:
marca_ext db "FURYA-EXEC64-FIXTURE-ONLY",10
marca_ext_fim:
caminho_elf_ext db "/volumes/brfs/programas/externo64.elf"
caminho_elf_ext_fim:
caminho_pe_ext db "/volumes/brfs/programas/externo64.exe"
caminho_pe_ext_fim:
caminho_ruim_ext db "/volumes/brfs/programas/ruim64.elf"
caminho_ruim_ext_fim:
caminho_ruim_pe_ext db "/volumes/brfs/programas/ruim64.exe"
caminho_ruim_pe_ext_fim:
msg_ext_elf db "FURYA64: ELF BRFS CPL3 EXIT0 E 4096 QUADROS LIVRES OK",10,0
msg_ext_pe db "FURYA64: PE BRFS CPL3 EXIT0 IAT RO NX E 4096 QUADROS LIVRES OK",10,0
msg_ext_recusa db "FURYA64: BINARIO EXTERNO MALFORMADO RECUSADO SEM VM OK",10,0
msg_ext_ok db "FURYA64: EXECUCAO DE ARQUIVOS BRFS ELF PE E RECUSA SEGURA OK",10,0
%ifdef ARQUIVO_CAT64
caminho_cat_ext db "/volumes/brfs/programas/cat"
caminho_cat_ext_fim:
msg_cat_brfs_ini db "FURYA64: CAT BRFS ELF GENUINO ENTRADA RING3",10,0
msg_cat_brfs_fim db "FURYA64: CAT BRFS EXIT0 E 4096 QUADROS LIVRES OK",10,0
msg_cat_brfs_recusa db "FURYA64: CAT BRFS BYTES DIVERGENTES RECUSADO OK",10,0
%endif
section .bss align=8
externo_origem: resq 1
externo_tamanho: resq 1
externo_tipo: resb 1
