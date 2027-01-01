/* Modelos de código do aplicativo BRX. Copiados para RX do processo; jamais
 * chamados pelo kernel. Intel i386, independentes da posição. */
.intel_syntax noprefix
.code32
.section .rodata
.globl p_modelo_inteiro_inicio,p_modelo_inteiro_fim
p_modelo_inteiro_inicio:
    sub esp,16
    lea edi,[esp+16]
    mov esi,eax
    test eax,eax
    jns .mag
    neg eax
.mag:
    mov ebx,10
.digito:
    xor edx,edx
    div ebx
    add dl,'0'
    dec edi
    mov [edi],dl
    test eax,eax
    jnz .digito
    test esi,esi
    jns .escrever
    dec edi
    mov byte ptr [edi],'-'
.escrever:
    mov ebx,edi
    lea ecx,[esp+16]
    sub ecx,edi
    mov eax,1
    int 0x80
    add esp,16
    ret
p_modelo_inteiro_fim:
.globl p_modelo_texto_inicio,p_modelo_texto_fim
p_modelo_texto_inicio:
    /* EAX índice literal, EDX tamanho tabela, ESI base, EDI erro. */
    cmp eax,edx
    jae .erro
    lea ebx,[esi+eax]
    sub edx,eax
    xor ecx,ecx
.scan:
    cmp ecx,edx
    jae .erro
    cmp byte ptr [ebx+ecx],0
    je .texto
    inc ecx
    jmp .scan
.texto:
    test ecx,ecx
    jz .ret_texto
    mov esi,ecx
    mov edx,ebx
.texto_parte:
    mov ecx,esi
    cmp ecx,256
    jbe .texto_enviar
    mov ecx,256
.texto_enviar:
    mov ebx,edx
    mov eax,1
    int 0x80
    cmp eax,ecx
    jne .erro
    add edx,ecx
    sub esi,ecx
    jnz .texto_parte
.ret_texto:
    ret
.erro:
    jmp edi
p_modelo_texto_fim:
.section .note.GNU-stack,"",@progbits
