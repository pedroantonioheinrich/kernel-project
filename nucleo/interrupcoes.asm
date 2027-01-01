section .text
extern tratar_relogio
extern tratar_entrada
extern falha_processador
extern nativo_relogio
extern nativo_chamada
extern nativo_excecao
global irq_relogio,irq_teclado,irq_mouse,irq_espurio,excecao_padrao
global trocar_contexto,entrar_usuario,chamada_usuario

%macro segmentos_nucleo 0
    mov ax,0x10
    mov ds,ax
    mov es,ax
    mov fs,ax
    mov gs,ax
%endmacro
%macro segmentos_usuario 0
    mov ax,0x23
    mov ds,ax
    mov es,ax
    mov fs,ax
    mov gs,ax
%endmacro

; Quadro de interrupção: PUSHAD seguido do EIP, CS, EFLAGS,
; e, quando veio do anel 3, ESP e SS de usuário.
irq_relogio:
    pushad
    cld
    test byte [esp+36],3
    jnz .usuario
    call tratar_relogio
    popad
    iretd
.usuario:
    segmentos_nucleo
    call tratar_relogio
    push esp
    call nativo_relogio
    add esp,4
    jmp voltar_nucleo

%macro entrada_irq 2
%1:
    pushad
    cld
    test byte [esp+36],3
    jz %%nucleo
    segmentos_nucleo
%%nucleo:
    push dword %2
    call tratar_entrada
    add esp,4
    test byte [esp+36],3
    jz %%retorno
    segmentos_usuario
%%retorno:
    popad
    iretd
%endmacro
entrada_irq irq_teclado,1
entrada_irq irq_mouse,12

irq_espurio:
    pushad
    mov al,0x20
    out 0xa0,al
    out 0x20,al
    popad
    iretd

chamada_usuario:
    pushad
    cld
    test byte [esp+36],3
    jz excecao_padrao
    segmentos_nucleo
    push esp
    call nativo_chamada
    add esp,4
    test eax,eax
    jnz voltar_nucleo
    segmentos_usuario
    popad
    iretd

; Normaliza as exceções com código de erro e as sem código.
%macro excecao 2
excecao_%1:
%if %2=0
    push dword 0
%endif
    push dword %1
    jmp excecao_comum
%endmacro
%assign n 0
%rep 32
    %if n=8 || n=10 || n=11 || n=12 || n=13 || n=14 || n=17 || n=21 || n=29 || n=30
        excecao n,1
    %else
        excecao n,0
    %endif
    %assign n n+1
%endrep

excecao_comum:
    pushad
    cld
    segmentos_nucleo
    test byte [esp+44],3
    jz excecao_padrao
    mov eax,[esp+32] ; vetor
    mov ebx,[esp+36] ; código
    mov ecx,[esp+40] ; EIP
    push ecx
    push ebx
    push eax
    call nativo_excecao
    add esp,12
    jmp voltar_nucleo

excecao_padrao:
    cli
    cld
    segmentos_nucleo
    call falha_processador
.loop:
    hlt
    jmp .loop

; entra em CPL3 usando o contexto salvo e o diretório privado.
; O TSS fornece automaticamente a pilha de anel zero nas IRQs.
entrar_usuario:
    pushfd
    cli
    push ebp
    push ebx
    push esi
    push edi
    mov [retorno_esp],esp
    mov eax,cr3
    mov [retorno_cr3],eax
    mov edx,[esp+28] ; segundo argumento: CR3
    mov ecx,[esp+24] ; primeiro argumento: contexto
    mov cr3,edx
    segmentos_usuario
    mov esp,ecx
    popad
    iretd

voltar_nucleo:
    cli
    cld
    segmentos_nucleo
    mov eax,[retorno_cr3]
    mov cr3,eax
    mov esp,[retorno_esp]
    pop edi
    pop esi
    pop ebx
    pop ebp
    popfd
    ret

; Troca de pilhas cooperativa que continua atendendo tarefas do núcleo.
trocar_contexto:
    push ebp
    push ebx
    push esi
    push edi
    mov eax,[esp+20]
    mov edx,[esp+24]
    mov [eax],esp
    mov esp,edx
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

section .rodata
align 4
global excecoes_tabela
excecoes_tabela:
%assign n 0
%rep 32
    dd excecao_%+n
    %assign n n+1
%endrep
section .bss
align 4
retorno_esp: resd 1
retorno_cr3: resd 1
section .note.GNU-stack noalloc noexec nowrite progbits
